"""The PE boot-media files are distinct from the compressed kernel image."""
import struct
from pathlib import Path
NAMES=('SHELL32.EXE','KERNEL32.DLL','TVISION.DLL')
PACKED_NAMES=NAMES+('CABINET.DLL',)
MAGIC=b'SH54'; HEADER=84; LIMIT=128*1024

def packed_name(name):
    a,b=name.split('.')
    return (a.ljust(8)+b.ljust(3)).encode('ascii')+b'\0'
def fnv(data):
    h=2166136261
    for b in data:h=((h^b)*16777619)&0xffffffff
    return h

# Only the expanded copy in kernel memory may exceed the BIOS window.
RECOVERY235=PACKED_NAMES+('DNSSET.EXE','NICSET.EXE','FTPSET.EXE','PRINTSET.EXE','WINSPOOL.DRV')
EXPANDED235=256*1024

def build_bundle(directory, recovery=False):
    try:
        from .pack_pe120 import is_packed, PE
    except ImportError:
        from pack_pe120 import is_packed, PE
    directory=Path(directory)
    names=PACKED_NAMES if any(is_packed((directory/n).read_bytes()) for n in NAMES) else NAMES
    if recovery: names=RECOVERY235
    pieces=[(directory/n).read_bytes() for n in names]
    if len(names)>=4 and is_packed(pieces[3]) and not (PE(pieces[3]).full299 or PE(pieces[3]).full361):raise ValueError('CABINET.DLL cannot depend on its own legacy wrapper')
    header=12+24*len(names);total=header+sum(map(len,pieces))
    if total>(EXPANDED235 if recovery else LIMIT) or any(not p.startswith(b'MZ') for p in pieces):raise ValueError('invalid shell PE bundle or expanded size')
    out=bytearray(struct.pack('<4sII',MAGIC,total,len(names)));offset=header
    for n,p in zip(names,pieces):
        out+=struct.pack('<12sIII',packed_name(n),offset,len(p),fnv(p));offset+=len(p)
    data=bytes(out)+b''.join(pieces)
    if recovery:
        from tools.pack_kernel import pack_kernel_image
        data=pack_kernel_image(data,'lzss')
        if len(data)>=LIMIT: raise ValueError('compressed recovery bundle exceeds 128 KiB')
    return data

def parse_bundle(data):
    recovery=data[:4]==b'KCP2'
    if recovery:
        from tools.pack_kernel import packed_info,unpack_kernel_image
        info=packed_info(data)
        if info.unpacked_size>EXPANDED235 or info.packed_size>=LIMIT:
            raise ValueError('recovery bundle too large')
        data=unpack_kernel_image(data)
    if len(data)<HEADER:raise ValueError('truncated shell bundle')
    magic,total,count=struct.unpack_from('<4sII',data)
    header=12+24*count
    if recovery:
        names=RECOVERY235
        if total!=len(data): raise ValueError('invalid recovery bundle length')
    else:
        names=NAMES if count==3 else PACKED_NAMES
        if total>LIMIT: raise ValueError('oversized shell bundle')
    if magic!=MAGIC or count!=len(names) or not header<=total<=len(data):
        raise ValueError('invalid shell bundle header')
    result={};end=header
    for i,n in enumerate(names):
        name,off,size,h=struct.unpack_from('<12sIII',data,12+i*24)
        if name!=packed_name(n) or off!=end or not size or size>total-off:raise ValueError('invalid shell bundle entry')
        p=data[off:off+size]
        if fnv(p)!=h or not p.startswith(b'MZ'):raise ValueError('shell bundle checksum mismatch')
        result[n]=p;end+=size
    if end!=total:raise ValueError('invalid shell bundle length')
    return result
