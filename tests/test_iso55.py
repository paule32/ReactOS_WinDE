"""ISO9660 host tests with actual shell PE files and an ATAPI port mock."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib
import shutil
import struct
import subprocess
import tempfile
import unittest
from tools.iso_manifest55 import build_manifest, verify_manifest
from tools.shell_bundle54 import NAMES
ROOT = pathlib.Path(__file__).resolve().parents[1]
K = ROOT / 'src/kernel/userland'
BLOCK = 2048


def both(n, size=4):
    return n.to_bytes(size, 'little') + n.to_bytes(size, 'big')


def record(name, lba, size, flags=0):
    n = 33 + len(name) + (len(name) % 2 == 0)
    r = bytearray(n)
    r[0] = n
    r[2:10] = both(lba)
    r[10:18] = both(size)
    r[18:25] = bytes([126, 12, 1, 0, 0, 0, 0])
    r[25] = flags
    r[28:32] = both(1, 2)
    r[32] = len(name)
    r[33:33+len(name)] = name
    return bytes(r)


def directory(records):
    result = bytearray()
    for r in records:
        if len(result) % BLOCK + len(r) > BLOCK:
            result += b'\0' * (-len(result) % BLOCK)
        result += r
    result += b'\0' * (-len(result) % BLOCK)
    return result


def fixture():
    """Single-volume primary ISO with real PE files, two-block DBASE directory."""
    root, dbase, first = 21, 22, 24
    payloads = {n: (ROOT/'dist/shell54'/n).read_bytes() for n in NAMES}
    payloads['README.TXT'] = bytes((i*13+7)&255 for i in range(4100))
    extents = {}
    for n, data in payloads.items():
        extents[n] = first
        first += (len(data)+BLOCK-1)//BLOCK
    image = bytearray(first*BLOCK)
    def put(lba, data):
        image[lba*BLOCK:lba*BLOCK+len(data)] = data
    def descriptor(kind):
        v = bytearray(BLOCK);v[:7] = bytes([kind])+b'CD001\1';return v
    put(16, descriptor(0))
    p = descriptor(1);p[80:88] = both(first);p[120:124] = both(1,2)
    p[124:128] = both(1,2);p[128:132] = both(BLOCK,2)
    # The driver walks directory records rather than these path tables, but
    # include both endian tables in the synthetic primary volume fixture.
    def path_table(endian):
        def entry(name,lba,parent):
            return bytes([len(name),0])+lba.to_bytes(4,endian)+parent.to_bytes(2,endian)+name+(b'\0' if len(name)%2 else b'')
        return entry(b'\0',root,1)+entry(b'DBASE',dbase,1)
    pt=path_table('little');p[132:140]=both(len(pt))
    p[140:144]=(19).to_bytes(4,'little');p[148:152]=(20).to_bytes(4,'big')
    put(19,pt);put(20,path_table('big'))
    p[156:190] = record(b'\0',root,BLOCK,2);p[881]=1
    put(17,p);put(18,descriptor(255))
    put(root,directory([record(b'\0',root,BLOCK,2),record(b'\1',root,BLOCK,2),
                        record(b'DBASE',dbase,2*BLOCK,2),record(b'README.TXT;1',extents['README.TXT'],4100)]))
    rs = [record(b'\0',dbase,2*BLOCK,2),record(b'\1',root,BLOCK,2)]
    rs += [record(f'FILL{i:04}.TXT;1'.encode(),0,0) for i in range(41)]
    rs += [record((n+';1').encode(),extents[n],len(payloads[n])) for n in NAMES]
    d = directory(rs);assert len(d)==2*BLOCK;put(dbase,d)
    for n,data in payloads.items():put(extents[n],data)
    return image


class Iso55(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.t = pathlib.Path(cls.tmp.name)
        cls.exe = cls.t/'iso-test'
        subprocess.run(['cc','-DREDE_DOS_HOST','-Wall','-Wextra','-Werror','-I',str(K),
                        str(ROOT/'tests/iso55_host.c'),*(str(p) for p in sorted(K.glob('*.c'))),
                        str(ROOT/'src/native/fat32.c'),'-o',str(cls.exe)],check=True)
    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()
    def run_image(self,data,mode='good'):
        path=self.t/'image.iso';path.write_bytes(data)
        subprocess.run([str(self.exe),str(path),mode],check=True)
    def test_primary_volume_and_actual_pe_loader(self):
        self.run_image(fixture())
    def test_invalid_volume_descriptors(self):
        p=17*BLOCK
        for off,value in [(16*BLOCK+1,0),(p+84,0xff),(p+128,1),(p+120,2),(p+189,1),(18*BLOCK,1)]:
            with self.subTest(offset=off):
                b=fixture();b[off]=value;self.run_image(b,'badmount')
        b=fixture();b[p+80:p+88]=both(len(b)//BLOCK+1);self.run_image(b,'badmount')
    def test_corrupt_directory(self):
        p=23*BLOCK # first actual file record is in the second DBASE block
        for off,value in [(p,10),(p+25,0x80),(p+6,0xff),(p+26,1),(p+32,255)]:
            with self.subTest(offset=off):
                b=fixture();b[off]=value;self.run_image(b,'badlookup')
    def test_atapi_port_state_machine(self):
        exe=self.t/'atapi-test'
        subprocess.run(['cc','-DREDE_ATAPI55_HOST','-Wall','-Wextra','-Werror','-I',str(K),
                        str(ROOT/'tests/atapi55_host.c'),str(K/'atapi.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
    def test_iso_only_manifest(self):
        d=self.t/'PE';d.mkdir()
        for n in NAMES:shutil.copyfile(ROOT/'dist/shell54'/n,d/n)
        m=build_manifest(d);self.assertEqual(len(m),156)
        self.assertEqual(set(verify_manifest(m,d)),set(NAMES))
        self.assertNotIn((d/'SHELL32.EXE').read_bytes(),m)
        with self.assertRaises(ValueError):verify_manifest(m[:-1],d)
        p=d/'TVISION.DLL';v=bytearray(p.read_bytes());v[-1]^=1;p.write_bytes(v)
        with self.assertRaises(ValueError):verify_manifest(m,d)
    @unittest.skipUnless(shutil.which('xorriso'),'xorriso unavailable')
    def test_xorriso_generated_iso(self):
        tree=self.t/'tree';(tree/'DBASE').mkdir(parents=True)
        for n in NAMES:shutil.copyfile(ROOT/'dist/shell54'/n,tree/'DBASE'/n)
        (tree/'README.TXT').write_bytes(bytes((i*13+7)&255 for i in range(4100)))
        path=self.t/'actual.iso'
        subprocess.run(['xorriso','-as','mkisofs','-o',str(path),str(tree)],check=True)
        subprocess.run([str(self.exe),str(path),'good'],check=True)
