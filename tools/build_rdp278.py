"""Build-only material for the native PE32 endpoint. No host code at runtime."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import base64
import re
import shutil
import tempfile
import datetime
import hashlib
import ipaddress
import secrets
import subprocess
import tarfile
import os

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT/'src/userland/rdp278'
ARCHIVE = ROOT/'third_party/bearssl-0.6.tar.gz'
SHA = '6705bba1714961b41a728dfc5debbe348d2966c117649392f8c8139efc83ff14'


def extract(out):
    if hashlib.sha256(ARCHIVE.read_bytes()).hexdigest() != SHA:
        raise ValueError('BearSSL 0.6 archive checksum mismatch')
    with tarfile.open(ARCHIVE) as tar:
        for entry in tar:
            if entry.isfile() and entry.name.startswith(('bearssl-0.6/inc/', 'bearssl-0.6/src/')):
                dest = out/entry.name
                dest.parent.mkdir(parents=True, exist_ok=True)
                dest.write_bytes(tar.extractfile(entry).read())
    return out/'bearssl-0.6'


def array(name, data, const=True):
    return 'static '+('const ' if const else '')+'unsigned char '+name+'[]={' + ','.join(map(str,data))+'};\n'


_FIELDS = ('p','q','dmp1','dmq1','iqmp')


def _python_identity():
    from cryptography import x509
    from cryptography.hazmat.primitives import serialization as enc, hashes
    from cryptography.hazmat.primitives.asymmetric import rsa
    from cryptography.x509.oid import NameOID, ExtendedKeyUsageOID
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, 'ReactOS DE')])
    key = rsa.generate_private_key(public_exponent=65537,key_size=2048)
    now = datetime.datetime.now(datetime.timezone.utc)
    cert = (x509.CertificateBuilder().subject_name(name).issuer_name(name)
            .serial_number(x509.random_serial_number()).public_key(key.public_key())
            .not_valid_before(now-datetime.timedelta(days=1)).not_valid_after(now+datetime.timedelta(days=365))
            .add_extension(x509.SubjectAlternativeName([x509.IPAddress(ipaddress.ip_address('127.0.0.1')),
                                                      x509.DNSName('localhost')]), False)
            .add_extension(x509.ExtendedKeyUsage([ExtendedKeyUsageOID.SERVER_AUTH]), False)
            .sign(key,hashes.SHA256()).public_bytes(enc.Encoding.DER))
    numbers = key.private_numbers()
    return cert, tuple(getattr(numbers, n).to_bytes(128,'big') for n in _FIELDS)


def _der_item(data, tag):
    """Read one bounded DER field from locally generated OpenSSL output."""
    if len(data) < 2 or data[0] != tag:
        raise ValueError('Unexpected OpenSSL key format')
    size, pos = data[1], 2
    if size >= 128:
        count = size - 128
        if count not in (1, 2) or len(data) < 2 + count:
            raise ValueError('Invalid DER length')
        pos += count
        size = int.from_bytes(data[2:pos], 'big')
    if size > len(data)-pos:
        raise ValueError('Truncated DER field')
    return data[pos:pos+size], data[pos+size:]


def _rsa_parts(pem):
    # OpenSSL req emits either PKCS#8 or traditional PKCS#1. Only accept
    # a two-prime RSA-2048 key of the size expected by server.c.
    lines = pem.strip().splitlines()
    if len(lines)<3 or lines[0] not in (b'-----BEGIN PRIVATE KEY-----',b'-----BEGIN RSA PRIVATE KEY-----') or \
            lines[-1] != lines[0].replace(b'BEGIN',b'END'):
        raise ValueError('Missing RSA private key in OpenSSL output')
    blob = base64.b64decode(b''.join(lines[1:-1]),validate=True)
    data, tail = _der_item(blob,0x30)
    if lines[0] == b'-----BEGIN PRIVATE KEY-----':
        version, data = _der_item(data,2)
        algorithm, data = _der_item(data,0x30)
        inner, extra = _der_item(data,4)
        if tail or extra or version != bytes(1) or algorithm != bytes.fromhex('06092a864886f70d0101010500'):
            raise ValueError('Expected PKCS#8 rsaEncryption')
        data,tail = _der_item(inner,0x30)
    fields = []
    for _ in range(9):
        value,data = _der_item(data,2)
        if not value or value[0] & 128:
            raise ValueError('Invalid RSA integer')
        fields.append(int.from_bytes(value,'big'))
    version,n,e,d,p,q,dp,dq,iq = fields
    if (tail or data or version or n.bit_length()!=2048 or e!=65537 or
            p.bit_length()!=1024 or q.bit_length()!=1024 or p*q!=n or
            dp!=d%(p-1) or dq!=d%(q-1) or not 0<iq<p or q*iq%p!=1):
        raise ValueError('Invalid RSA-2048 parameters from OpenSSL')
    return tuple(value.to_bytes(128,'big') for value in fields[4:])


def _openssl_identity(executable):
    # Avoid MSYS /CN=... path conversion. The private key is piped directly
    # into Python. Only configuration and the public certificate touch temp.
    with tempfile.TemporaryDirectory(prefix='rede-rdp-') as tmp:
        folder = Path(tmp)
        (folder/'rdp.cnf').write_text("""[req]
prompt = no
encrypt_key = no
distinguished_name = dn
x509_extensions = server
[dn]
CN = ReactOS DE
[server]
basicConstraints = critical,CA:false
extendedKeyUsage = serverAuth
subjectAltName = IP:127.0.0.1,DNS:localhost
""",encoding='ascii')
        cmd = [str(Path(executable).resolve()), 'req','-new','-x509','-newkey','rsa:2048',
               '-config','rdp.cnf','-sha256','-days','365','-out','cert.der','-outform','DER']
        try:
            proc = subprocess.run(cmd,cwd=folder,stdin=subprocess.DEVNULL,
                                  capture_output=True,timeout=60)
            if proc.returncode:
                raise ValueError('OpenSSL req exited with code '+str(proc.returncode))
            cert = (folder/'cert.der').read_bytes()
            if not cert or cert[0] != 0x30:
                raise ValueError('Missing DER certificate')
            return cert,_rsa_parts(proc.stdout)
        except (OSError,ValueError,subprocess.TimeoutExpired) as exc:
            raise SystemExit(f'RDP281: TLS generation failed with {executable} ({exc}). '
                             'Check openssl version or install cryptography in the active Python environment.') from exc


def identity281():
    try:
        result = _python_identity()
    except (ImportError, OSError):
        exe = shutil.which('openssl')
        if not exe:
            raise SystemExit('RDP281: cryptography unavailable and openssl not found in PATH. '
                             'MSYS2: pacman -S --needed openssl  |  Python: python -m pip install cryptography') from None
        print(f'RDP281: TLS via OpenSSL ({exe})',flush=True)
        return _openssl_identity(exe)
    print('RDP281: TLS via Python cryptography',flush=True)
    return result


def _save_private(path, text):
    # Same directory so that a failed write cannot truncate the last good copy.
    fd, temp = tempfile.mkstemp(dir=path.parent, prefix='.rdp-')
    try:
        with os.fdopen(fd, 'w', encoding='ascii', newline='\n') as f:
            f.write(text)
            f.flush()
            os.fsync(f.fileno())
        os.replace(temp, path)
    finally:
        Path(temp).unlink(missing_ok=True)


def _read_codes(path, legacy=False):
    error = f'RDP282: Invalid account file {path}. Restore the private backup before rebuilding.'
    try:
        lines = path.read_text(encoding='ascii').splitlines()
    except UnicodeError:
        raise ValueError(error) from None
    if legacy:
        if not lines or not re.fullmatch(r'TLS SHA256 [a-fA-F0-9]{64}',lines.pop(0)):
            raise ValueError(error)
    if not 1 <= len(lines) <= 16:
        raise ValueError(error)
    result = []
    for i, line in enumerate(lines,1):
        m = re.fullmatch(r'User ([0-9]{2})[ \t]+([0-9]{18})',line)
        if not m or m[1]!=f'{i:02}' or not m[2].startswith(m[1]):
            raise ValueError(error)
        result.append(m[2])
    return result


def _user_lines(codes):
    return [f'User {i:02}   {code}' for i,code in enumerate(codes,1)]


def _accounts(out, users, store):
    previous = out/'access278.txt'
    if store is not None and store.exists():
        codes = _read_codes(store)
        action = 'reused'
    elif previous.exists():
        codes = _read_codes(previous, legacy=True)
        action = 'imported'
    else:
        codes = []
        action = 'reused'
    old = len(codes)
    for i in range(old+1,users+1):
        codes.append(f'{i:02}'+''.join(str(secrets.randbelow(10)) for _ in range(16)))
    if store is not None:
        if old!=len(codes) or not store.exists():
            store.parent.mkdir(mode=0o700,parents=True,exist_ok=True)
            _save_private(store,'\n'.join(_user_lines(codes))+'\n')
        print(f'RDP282: {action} {old}, created {len(codes)-old}, active {users}. '
              f'Keep {store} private.',flush=True)
    # Disabled accounts stay in the local store only, never in the guest.
    return codes[:users]


def config(out, users, identity=None, *, store=None):
    from tools.rdp277 import protocol as p
    if not 1 <= users <= 16:
        raise ValueError('Expected 1..16 RDP accounts')
    out.mkdir(parents=True, exist_ok=True)
    cert,parts = identity if identity is not None else identity281()
    header = array('cert278',cert,False)
    for name,value in zip(_FIELDS,parts,strict=True):
        header += array('rsa_'+name,value,False)
    credentials = ['TLS SHA256 '+hashlib.sha256(cert).hexdigest().upper()]
    salt = secrets.token_bytes(32)
    verifiers = bytearray()
    active = _accounts(out,users,store)
    for code in active:
        verifiers.extend(hashlib.sha256(salt+code.encode('ascii')).digest())
    credentials.extend(_user_lines(active))
    header += array('salt278',salt)+array('codes278',verifiers)
    # Share the wire definitions of Project 277 at compile time. The PE
    # sends the packets itself and parses the client's replies in C.
    demand = bytearray(p.demand())
    general = demand.index(bytes.fromhex('01001800010003000002'))
    demand[general+15] |= 4  # NO_BITMAP_COMPRESSION_HDR
    # Only the native server implements the three primary orders.
    order = demand.index(bytes.fromhex('03005800')+bytes(20))
    for index in (2,3,27):  # ScrBlt, MemBlt, GlyphIndex
        demand[order+36+index] = 1
    header += array('demand278',demand)
    header += array('license278',p.indication(bytes.fromhex('80000000ff031000070000000200000004000000')))
    header += array('sync278',p.data_pdu(31,p.le(1,p.CLIENT))+p.data_pdu(20,p.le(4,0,0,0)))
    header += array('control278',p.data_pdu(20,p.le(2,p.CLIENT,p.SERVER,0)))
    header += array('fonts278',p.data_pdu(40,p.le(0,0,3,4)))
    offsets, responses = [], bytearray()
    for n in range(32):
        offsets.append(len(responses))
        responses.extend(p.tpkt(p.X224+p.connect_response(0x1234abcd,n)))
    offsets.append(len(responses))
    header += array('responses278',responses)
    header += 'static const unsigned short offsets278[]={'+','.join(map(str,offsets))+'};\n'
    (out/'config278.h').write_text(header,encoding='ascii')
    _save_private(out/'access278.txt','\n'.join(credentials)+'\n')
    (out/'ReactOS-DE.rdp').write_bytes(('full address:s:127.0.0.1:13389\r\n'
        'screen mode id:i:1\r\ndesktopwidth:i:800\r\ndesktopheight:i:600\r\nsession bpp:i:16\r\n'
        'enablecredsspsupport:i:0\r\nnegotiate security layer:i:1\r\nauthentication level:i:2\r\n'
        'redirectclipboard:i:0\r\nredirectprinters:i:0\r\nredirectsmartcards:i:0\r\n'
        'audiomode:i:2\r\ncompression:i:0\r\nautoreconnection enabled:i:0\r\n'
        'bitmapcachepersistenable:i:0\r\n').encode('utf-16'))


def build(out,cc,link,users,identity=None):
    work = out/'rdp278'
    # Keep the normal build's source of truth outside all generated output.
    # Isolated builds with a custom output tree get their own account store.
    home = ROOT if out.resolve()==(ROOT/'dist/shell54').resolve() else out
    config(work, users, identity, store=home/'.rdp-local/codes.txt')
    bear = extract(work)
    flags = ['--target=i686-pc-windows-msvc','-march=i386','-Oz','-ffreestanding','-fno-builtin',
             '-fno-stack-protector','-mno-stack-arg-probe','-ffunction-sections','-fdata-sections',
             '-I'+str(SRC/'libc'),'-I'+str(work),'-I'+str(bear/'inc'),'-I'+str(bear/'src'),
             '-DREDE_FREESTANDING=1', '-DBR_USE_WIN32_RAND=0','-DBR_USE_WIN32_TIME=0',
             '-DBR_USE_URANDOM=0','-DBR_RDRAND=0','-DBR_INT128=0','-DBR_UMUL128=0',
             '-DBR_AES_X86NI=0','-DBR_SSE2=0','-DBR_64=0']
    def obj(src):
        dst = work/(src.stem+'.obj')
        extra = ['-Wall','-Wextra','-Werror'] if src.parent==SRC else ['-w','-U_MSC_VER']
        subprocess.run([*cc,*flags,*extra,'-c',str(src),'-o',str(dst)],check=True)
        return dst
    with ThreadPoolExecutor(4) as pool:
        objs = list(pool.map(obj, sorted((bear/'src').rglob('*.c'))))
    objs += [obj(SRC/'server.c'),obj(SRC/'crt.c')]
    # Feed objects via a response file to stay within the Windows command line limit.
    response = work/'rdp.rsp'
    response.write_text('\n'.join('"'+str(o)+'"' for o in objs))
    subprocess.run([*link,'/entry:app_entry','/subsystem:console','/machine:x86','/nodefaultlib',
        '/safeseh:no','/dynamicbase:no','/opt:ref','/base:0x66000000','/stack:65536,65536',
        '/out:'+str(out/'RDPSRV.EXE'),'@'+str(response),
        *(str(out/n) for n in ('graph_app160_17.obj','netapp_runtime.obj','share122_hash.obj',
                               'TVISION.lib','WDM.lib','WS2_32.lib','KERNEL32.lib'))],check=True)
    print(f'RDP278: {users} accounts. Keep {work} and the image private.')
