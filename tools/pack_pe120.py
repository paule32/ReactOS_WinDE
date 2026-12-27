"""ReactOS DE PE32 section compression. Original RVAs and normal import binding stay intact."""
from __future__ import annotations
import argparse
import struct
import zlib
from pathlib import Path
try:
    from .pack_kernel import pack_kernel_image, unpack_kernel_image, checksum
except ImportError:
    from pack_kernel import pack_kernel_image, unpack_kernel_image, checksum
MAGIC=0x30325043
HEADER=48
MAX_CODE=393216
MAX_DATA=320*1024
DATA_HEADER=16
DATA_NAMES=(b".data", b".rdata", b".idata")
MAX_IMAGE=32*1024*1024
FULL299=0x39393250  # P299 in reserved PE Win32VersionValue
PACKET299=b"KCD3"
FULL361=0x31363350  # P361, one KCD3 packet for the initialized image
RX=0x60000020
RO=0x40000040
RW_BSS=0xc0000080

def align(n,a):return (n+a-1)&~(a-1)
def u16(d,o):return struct.unpack_from('<H',d,o)[0]
def u32(d,o):return struct.unpack_from('<I',d,o)[0]
def p16(d,o,n):struct.pack_into('<H',d,o,n)
def p32(d,o,n):struct.pack_into('<I',d,o,n)

class PE:
    def __init__(self,data):
        self.data=data
        if len(data)<64 or data[:2]!=b'MZ':raise ValueError('not MZ')
        self.pe=u32(data,60);self.opt=self.pe+24
        if self.pe<64 or self.opt+224>len(data) or data[self.pe:self.pe+6]!=b'PE\0\0L\1' or u16(data,self.opt)!=0x10b:raise ValueError('not i386 PE32')
        marker=u32(data,self.opt+52)
        self.full299=marker==FULL299
        self.full361=marker==FULL361
        self.count=u16(data,self.pe+6);self.os=u16(data,self.pe+20);self.flags=u16(data,self.pe+22)
        self.st=self.opt+self.os;self.fa=u32(data,self.opt+36);self.sa=u32(data,self.opt+32)
        self.size=u32(data,self.opt+56);self.headers=u32(data,self.opt+60);self.base=u32(data,self.opt+28);self.entry=u32(data,self.opt+16)
        if self.sa!=4096 or self.fa not in (512,1024,2048,4096) or self.os<224 or not 1<=self.count<=96 or not 0<self.size<=MAX_IMAGE or self.size%4096 or self.base%65536 or self.base+self.size>0xffffffff or not 0<self.headers<=min(len(data),4096) or self.headers%self.fa or self.st+40*self.count>self.headers or u32(data,self.opt+92)!=16:raise ValueError('unsupported PE layout')
        self.dirs=[struct.unpack_from('<II',data,self.opt+96+i*8) for i in range(16)]
        self.sections=[]
        for i in range(self.count):
            h=self.st+40*i;name=data[h:h+8].rstrip(b'\0');vs,va,rs,rp=struct.unpack_from('<4I',data,h+8);fl=u32(data,h+36)
            raw_limit=MAX_IMAGE+4096 if self.full361 else len(data)
            if rs and (rp<self.headers or rp%self.fa or rs%self.fa or rp+rs>raw_limit):raise ValueError('invalid raw section')
            raw=b'' if self.full361 else data[rp:rp+rs]
            logical=packet_size299(raw,self.fa) if self.full299 and rs else rs
            if fl&0xa0000000==0xa0000000 or va%4096 or va<4096 or not max(vs,logical) or va+max(vs,logical)>self.size:raise ValueError('invalid section')
            self.sections.append(dict(name=name,vs=vs,va=va,rs=rs,rp=rp,logical=logical,flags=fl,raw=raw,header=data[h:h+40]))
        for i,a in enumerate(self.sections):
            for b in self.sections[i+1:]:
                if a['va']<b['va']+max(b['vs'],b['logical']) and b['va']<a['va']+max(a['vs'],a['logical']):raise ValueError('section overlap')
                if a['rs'] and b['rs'] and a['rp']<b['rp']+b['rs'] and b['rp']<a['rp']+a['rs']:raise ValueError('raw overlap')
        self.image361=None
        if self.full361:
            raw_end=max((s['va']+s['rs'] for s in self.sections if s['rs']), default=4096)
            packet=data[self.headers:]
            if not raw_end>4096 or packet_size299(packet,self.fa)!=raw_end-4096:
                raise ValueError('invalid packed image extent')
            self.image361=unpack_packet299(packet,self.fa)
    def byname(self,name):
        s=[s for s in self.sections if s['name']==name]
        if len(s)!=1:raise ValueError('missing or duplicate section '+repr(name))
        return s[0]
    def at(self,rva,size):
        for s in self.sections:
            if s['va']<=rva and rva+size<=s['va']+s['logical']:
                off=rva-s['va'];return self.decoded299(s)[off:off+size]
        raise ValueError('RVA not backed by raw data')
    def decoded299(self,section):
        if self.full361:
            off=section['va']-4096
            return self.image361[off:off+section['rs']]
        return unpack_packet299(section['raw'],self.fa) if self.full299 and section['rs'] else section['raw']
    def mapped(self,base=None):
        base=self.base if base is None else base
        image=bytearray(self.size);image[:self.headers]=self.data[:self.headers]
        raw_off=self.headers
        for i,s in enumerate(self.sections):
            raw=self.decoded299(s)
            image[s['va']:s['va']+len(raw)]=raw
            if self.full299:
                p32(image,self.st+40*i+16,len(raw));p32(image,self.st+40*i+20,raw_off if raw else 0)
                raw_off+=len(raw)
        if self.full299 or self.full361:p32(image,self.opt+52,0)
        # Decode the stored data just as the ReactOS DE loader does before
        # binding. This keeps PE.mapped() usable by offline import inspectors.
        for name, raw in ({} if self.full299 or self.full361 else self.stored_data()).items():
            va = self.byname(name)['va']
            image[va:va + len(raw)] = raw
        if base!=self.base:
            if not self.dirs[5][0]:raise ValueError('image is not relocatable')
            for r in self.relocs():p32(image,r,(u32(image,r)+base-self.base)&0xffffffff)
        return image
    def stored_data(self):
        """Return verified original data sections without running the image."""
        if self.full299 or self.full361:
            return {s['name']:self.decoded299(s) for s in self.sections if s['rs']}
        if not any(s['name'] == b'.packed' for s in self.sections):
            return {}
        section = self.byname(b'.packed')
        raw = section['raw'][:section['vs']]
        if len(raw) < HEADER or u32(raw, 0) != MAGIC or u32(raw, 8) != HEADER:
            raise ValueError('invalid section archive')
        version = u32(raw, 4)
        pos = HEADER + u32(raw, 32)
        if version not in (1, 2, 3) or pos > len(raw):
            raise ValueError('invalid section archive version or length')
        mask = int(version == 2)
        if version == 3:
            if pos + 4 > len(raw):
                raise ValueError('truncated section mask')
            mask = u32(raw, pos)
            pos += 4
            if mask & ~7 or not mask & 6:
                raise ValueError('invalid section mask')
        result = {}
        for bit, name in enumerate(DATA_NAMES):
            if not mask & (1 << bit):
                continue
            dst = self.byname(name)
            if pos + DATA_HEADER > len(raw):
                raise ValueError('truncated data descriptor')
            va, size, stored, count = struct.unpack_from('<4I', raw, pos)
            pos += DATA_HEADER
            if (va != dst['va'] or dst['rs'] or dst['rp'] or
                    not 0 < size <= min(MAX_DATA, dst['vs']) or count > size // 4 or
                    stored < 17 or pos + stored > len(raw)):
                raise ValueError('invalid data descriptor')
            packet = raw[pos:pos + stored]
            if (packet[:4] != (b'KCD3' if version == 3 else b'KCP2') or
                    u32(packet, 4) != size or u32(packet, 8) != stored):
                raise ValueError('invalid packet header')
            result[name] = unpack_kernel_image(packet)
            pos += stored
        if pos != len(raw):
            raise ValueError('unexpected trailing data')
        return result

    def relocs(self):
        r,n=self.dirs[5];result=[]
        if not r and not n:return result
        if not r or not n:raise ValueError('invalid reloc directory')
        raw=self.at(r,n);i=0
        while i<n:
            if n-i<8:raise ValueError('truncated relocation block')
            page,z=struct.unpack_from('<II',raw,i)
            if page&4095 or z<8 or z%4 or z>n-i:raise ValueError('invalid relocation block')
            for off in range(i+8,i+z,2):
                v=u16(raw,off);kind=v>>12
                if not kind:continue
                if kind!=3:raise ValueError('non-HIGHLOW relocation')
                target=page+(v&4095)
                if target+4>self.size:raise ValueError('relocation outside image')
                result.append(target)
            i+=z
        return result

def is_packed(data):
    p=PE(data)
    return p.full299 or p.full361 or any(s['name']==b'.packed' for s in p.sections)

def wrapper(va,meta,iat,entry,dll):
    # pushfd/pushad, PIC base via call/pop, call cabinet cdecl, restore args.
    b=bytearray(b'\x9c\x60\xe8\x00\x00\x00\x00\x5b\x81\xeb'+struct.pack('<I',va+7))
    b+=b'\x68'+struct.pack('<I',meta)+b'\x53\xff\x93'+struct.pack('<I',iat)+b'\x83\xc4\x08\x85\xc0\x74\x00'
    jz=len(b)-1;b+=b'\x61\x9d'
    if entry:b+=b'\xe9'+struct.pack('<i',entry-(va+len(b)+5))
    elif dll:b+=b'\xb8\x01\x00\x00\x00\xc2\x0c\x00'
    else:raise ValueError('EXE without entry')
    b[jz]=len(b)-(jz+1)
    b+=b'\x61\x9d'+(b'\x31\xc0\xc2\x0c\x00' if dll else b'\xb8\xff\xff\xff\xff\xc3')
    return bytes(b)

def _data_packets(p, extended):
    """Version 3 reuses the bounded boot DEFLATE codec for initialized data."""
    inputs = {}
    mask = 0
    for bit, name in enumerate(DATA_NAMES if extended else DATA_NAMES[:1]):
        candidates = [s for s in p.sections if s['name'] == name]
        if len(candidates) > 1:
            raise ValueError(f'duplicate section {name!r}')
        if not candidates:
            continue
        if not candidates[0]['rs']:
            if bit:
                raise ValueError(f'empty read-only or import section {name!r}')
            continue
        section = candidates[0]
        va, size = section['va'], section['rs']
        end = va + max(section['vs'], size)
        flags = section['flags'] & 0xe0000000
        allowed = ((0xc0000000,), (0x40000000,), (0x40000000, 0xc0000000))[bit]
        if flags not in allowed or size > MAX_DATA:
            raise ValueError(f'unsupported data section {name!r}')
        for i, (addr, length) in enumerate(p.dirs):
            if addr and addr < end and va < addr + length:
                if not bit or i not in (0, 1, 12) or addr < va or addr + length > va + size:
                    raise ValueError(f'unsupported directory in {name!r}')
        inputs[name] = section
        mask |= 1 << bit
    version = 3 if mask & 6 else 2 if mask else 1
    extra = bytearray(struct.pack('<I', mask) if version == 3 else b'')
    relocations = p.relocs()
    for name, section in inputs.items():
        va, size = section['va'], section['rs']
        refs = [r for r in relocations if r < va + size and va < r + 4]
        if any(not va <= r <= va + size - 4 for r in refs):
            raise ValueError('cross-boundary data relocation')
        if any(b < a + 4 for a, b in zip(refs, refs[1:])):
            raise ValueError('overlapping data relocations')
        blob = pack_kernel_image(section['raw'], 'deflate' if version == 3 else 'lzss')
        extra.extend(struct.pack('<4I', va, size, len(blob), len(refs)))
        extra.extend(blob)
    return version, bytes(extra), inputs


def pack(data, *, extended=True):
    p=PE(data)
    if p.full299 or p.full361 or any(s['name'] in (b'.loader',b'.packed',b'.scratch') for s in p.sections):raise ValueError('already packed or reserved section')
    if any((r or n) for i,(r,n) in enumerate(p.dirs) if i not in (0,1,5,12)):raise ValueError('unsupported directory (e.g. TLS/signature)')
    if not p.flags&2 or p.count>93:raise ValueError('not executable image or too many sections')
    if u32(data,p.pe+12) or u32(data,p.pe+16):raise ValueError('COFF symbols unsupported')
    if any(u32(s['header'],24) or u32(s['header'],28) or u16(s['header'],32) or u16(s['header'],34) for s in p.sections):raise ValueError('COFF section relocation/line pointers unsupported')
    text=p.byname(b'.text');rv=text['va'];n=text['rs'];span=max(text['vs'],n);dll=bool(p.flags&0x2000)
    if not 0<n<=MAX_CODE or text['flags']&0xe0000000!=0x60000000 or (p.entry and not rv<=p.entry<rv+n) or (not dll and not p.entry):raise ValueError('unsupported code/entry')
    for r,z in p.dirs:
        if r and r<rv+span and rv<r+z:raise ValueError('directory inside code section')
    offsets=[]
    for r in p.relocs():
        if r<rv+span and rv<r+4:
            if not rv<=r<=rv+n-4:raise ValueError('cross-boundary code relocation')
            offsets.append(r-rv)
    if any(b<a+4 for a,b in zip(offsets,offsets[1:])):raise ValueError('overlapping code relocations')
    blob=pack_kernel_image(text['raw']);assert unpack_kernel_image(blob)==text['raw']
    version, extra, stored = _data_packets(p, extended)
    # Preserve old descriptors and IAT RVAs. Append CABINET descriptor with its
    # own thunk in the read-only loader section (kernel binds before mapping).
    descriptors=b'';r,z=p.dirs[1]
    if r or z:
        if not r or z<20:raise ValueError('invalid imports')
        old=p.at(r,z);found=False
        for i in range(0,len(old)-19,20):
            desc=old[i:i+20]
            if desc==b'\0'*20:found=True;break
            if u32(desc,4) or u32(desc,8):raise ValueError('bound imports unsupported')
            descriptors+=desc
        if not found:raise ValueError('unterminated imports')
    loader_va=p.size;imp_off=64;ilt_off=imp_off+len(descriptors)+40;iat_off=ilt_off+8;hint_off=iat_off+8
    symbol=b'\0\0RedeCabinetUnpackImage\0';name_off=hint_off+len(symbol)
    lsize=name_off+len(b'CABINET.DLL\0');packed_va=align(loader_va+lsize,4096)
    metadata_size=HEADER+len(blob)+len(extra);scratch_va=align(packed_va+metadata_size,4096);new_size=align(scratch_va+n,4096)
    if new_size>MAX_IMAGE:raise ValueError('packed image too large')
    code=wrapper(loader_va,packed_va,loader_va+iat_off,p.entry,dll)
    if len(code)>imp_off:raise ValueError('wrapper too large')
    loader=bytearray(code.ljust(imp_off,b'\0'))+descriptors
    loader+=struct.pack('<5I',loader_va+ilt_off,0,0,loader_va+name_off,loader_va+iat_off)+b'\0'*20
    loader+=struct.pack('<4I',loader_va+hint_off,0,loader_va+hint_off,0)+symbol+b'CABINET.DLL\0'
    assert len(loader)==lsize
    payload=struct.pack('<12I',MAGIC,version,HEADER,rv,n,scratch_va,p.entry,p.base,len(blob),len(offsets),loader_va,int(dll))+blob+extra
    sections=[dict(s) for s in p.sections]
    for s in sections:
        if s['name']==b'.text' or s['name'] in stored:
            s.update(vs=max(s['vs'],s['rs']),rs=0,rp=0,raw=b'')
    for name,va,vs,raw,flags in [(b'.loader',loader_va,len(loader),bytes(loader),RX),(b'.packed',packed_va,len(payload),payload,RO),(b'.scratch',scratch_va,n,b'',RW_BSS)]:
        sections.append(dict(name=name,va=va,vs=vs,raw=raw,flags=flags,header=b'\0'*40))
    headers=align(p.st+len(sections)*40,p.fa)
    if headers>4096:raise ValueError('section table too large')
    out=bytearray(data[:p.st]);out.extend(b'\0'*(headers-len(out)))
    p16(out,p.pe+6,len(sections));p32(out,p.opt+16,loader_va);p32(out,p.opt+56,new_size);p32(out,p.opt+60,headers);p32(out,p.opt+64,0)
    p32(out,p.opt+96+8,loader_va+imp_off);p32(out,p.opt+100+8,len(descriptors)+40)
    # IAT arrays are now noncontiguous. The loader uses FirstThunk per descriptor.
    p32(out,p.opt+96+12*8,0);p32(out,p.opt+100+12*8,0)
    code_size=init_size=uninit_size=0
    for i,s in enumerate(sections):
        raw=s['raw'];rs=align(len(raw),p.fa) if raw else 0;rp=len(out) if rs else 0
        h=bytearray(s['header']);h[:8]=s['name'].ljust(8,b'\0');struct.pack_into('<4I',h,8,s['vs'],s['va'],rs,rp);p32(h,36,s['flags'])
        pos=p.st+40*i;out[pos:pos+40]=h
        if rs:out.extend(raw.ljust(rs,b'\0'))
        if s['flags']&0x20:code_size+=rs
        if s['flags']&0x40:init_size+=rs
        if s['flags']&0x80:uninit_size+=s['vs']
    p32(out,p.opt+4,code_size);p32(out,p.opt+8,init_size);p32(out,p.opt+12,uninit_size)
    result=bytes(out);q=PE(result);assert q.entry==loader_va and q.byname(b'.text')['rs']==0
    if q.stored_data() != {name: sec['raw'] for name, sec in stored.items()}:
        raise ValueError('data round trip failed')
    return result

def section_report(p):
    """Report the original linker's layout, including merged imports."""
    labels = []
    for name in (b'.text', *DATA_NAMES):
        for sec in p.sections:
            if sec['name'] != name or not sec['rs']:
                continue
            label = name.decode('ascii')
            roles = []
            for index, role in ((1, 'imports'), (12, 'IAT')):
                r, n = p.dirs[index]
                if n and sec['va'] <= r and r+n <= sec['va'] + sec['rs']:
                    roles.append(role)
            if roles:
                label += ' [' + ', '.join(roles) + ']'
            labels.append(label)
    return ' / '.join(labels)


def packet_size299(raw,fa):
    if len(raw)<17 or raw[:4]!=PACKET299:
        raise ValueError('invalid P299 section packet')
    n,stored,_=struct.unpack_from('<III',raw,4)
    if not 0<n<=MAX_IMAGE or n%fa or not 16<stored<=len(raw) or align(stored,fa)!=len(raw) or any(raw[stored:]):
        raise ValueError('invalid P299 section lengths or padding')
    return n


def unpack_packet299(raw,fa):
    n=packet_size299(raw,fa);stored=u32(raw,8)
    try:
        d=zlib.decompressobj(-15);out=d.decompress(raw[16:stored],n+1)
    except zlib.error as exc:
        raise ValueError('invalid P299 DEFLATE stream') from exc
    if not d.eof or d.unused_data or d.unconsumed_tail or len(out)!=n or checksum(out)!=u32(raw,12):
        raise ValueError('P299 length/checksum mismatch')
    return out


def full_pack_input(data):
    p=PE(data)
    if p.full299 or p.full361 or any(s['name'] in (b'.loader',b'.packed',b'.scratch') for s in p.sections):
        raise ValueError('already packed or reserved section')
    if u32(data,p.opt+52) or not p.flags&2 or any((r or n) for i,(r,n) in enumerate(p.dirs) if i not in (0,1,5,12)):
        raise ValueError('unsupported PE directory or reserved header')
    if u32(data,p.pe+12) or u32(data,p.pe+16) or any(u32(s['header'],24) or u32(s['header'],28) or u16(s['header'],32) or u16(s['header'],34) for s in p.sections):
        raise ValueError('COFF symbols/section relocation/line pointers unsupported')
    if not any(s['flags']&0x20000000 and s['va']<=p.entry<s['va']+s['rs'] for s in p.sections) and (p.entry or not p.flags&0x2000):
        raise ValueError('invalid entry point')
    # Reject data outside sections instead of silently discarding an overlay.
    end=p.headers
    for s in sorted((s for s in p.sections if s['rs']),key=lambda s:s['rp']):
        if any(data[end:s['rp']]):raise ValueError('unsupported nonzero inter-section data')
        end=s['rp']+s['rs']
    if end!=len(data):raise ValueError('unsupported PE overlay')
    for r,n in p.dirs:
        if bool(r)!=bool(n):raise ValueError('invalid PE directory')
        if r:p.at(r,n)
    p.relocs()
    return p


def pack_full299(data):
    """Write the older per-section PE transport."""
    p=full_pack_input(data)
    out=bytearray(data[:p.headers]);p32(out,p.opt+52,FULL299);p32(out,p.opt+64,0)
    for i,s in enumerate(p.sections):
        if not s['rs']:
            p32(out,p.st+i*40+20,0)
            continue
        raw=s['raw'];c=zlib.compressobj(9,zlib.DEFLATED,-15);body=c.compress(raw)+c.flush()
        packet=PACKET299+struct.pack('<III',len(raw),16+len(body),checksum(raw))+body
        pos=p.st+i*40;size=align(len(packet),p.fa)
        p32(out,pos+16,size);p32(out,pos+20,len(out));out.extend(packet.ljust(size,b'\0'))
    result=bytes(out);q=PE(result)
    if q.entry!=p.entry or q.dirs!=p.dirs or q.size!=p.size or any(q.decoded299(b)!=a['raw'] for a,b in zip(p.sections,q.sections)):
        raise ValueError('P299 round trip failed')
    return result


def pack_full361(data):
    """One DEFLATE stream per PE, with the original RVA layout intact."""
    p=full_pack_input(data)
    initialized=[s for s in p.sections if s['rs']]
    if not initialized:
        raise ValueError('no initialized PE sections')
    end=max(s['va']+s['rs'] for s in initialized)
    image=bytearray(end-4096)
    for s in initialized:
        offset=s['va']-4096
        image[offset:offset+s['rs']]=s['raw']
    c=zlib.compressobj(9,zlib.DEFLATED,-15)
    body=c.compress(image)+c.flush()
    packet=PACKET299+struct.pack('<III',len(image),16+len(body),checksum(image))+body
    header=bytearray(data[:p.headers])
    p32(header,p.opt+52,FULL361)
    p32(header,p.opt+64,0)
    result=bytes(header)+packet.ljust(align(len(packet),p.fa),b'\0')
    q=PE(result)
    if any(q.decoded299(after)!=before['raw'] for before,after in zip(p.sections,q.sections)):
        raise ValueError('packed PE image round trip failed')
    return result


def pack_directory(directory,names,*,full=True):
    directory=Path(directory);results=[];reports=[]
    for name in dict.fromkeys(names):
        if not full and name.upper()=='CABINET.DLL':continue
        path=directory/name;raw=path.read_bytes();p=PE(raw)
        reports.append(' / '.join(s['name'].decode('ascii','replace') for s in p.sections if s['rs']) if full else section_report(p))
        results.append((path,pack_full361(raw) if full else pack(raw),len(raw)))
    # All inputs validated before any file is replaced.
    tag='PE361' if full else 'PE244'
    for (path,packed,n),report in zip(results,reports):
        path.write_bytes(packed);print(f'{tag} {path.name}: {n} -> {len(packed)} bytes ({report})')
    print(f'{tag} total: {len(results)} images, {sum(n for _,_,n in results)} -> {sum(len(p) for _,p,_ in results)} bytes')
    return results

if __name__=='__main__':
    a=argparse.ArgumentParser(description=__doc__);a.add_argument('source',type=Path);a.add_argument('target',type=Path);a.add_argument('--legacy',action='store_true',help='Use old CABINET wrapper (no .reloc compression)');args=a.parse_args()
    if args.source.resolve()==args.target.resolve():a.error('distinct output path required')
    if args.legacy and args.source.name.upper()=='CABINET.DLL':a.error('legacy bootstrap CABINET.DLL must remain uncompressed')
    args.target.write_bytes(pack(args.source.read_bytes()) if args.legacy else pack_full361(args.source.read_bytes()))
