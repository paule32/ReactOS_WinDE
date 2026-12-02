"""The PE boot-media files are distinct from the compressed kernel image."""
import struct
from pathlib import Path
NAMES=('SHELL32.EXE','KERNEL32.DLL','TVISION.DLL')
MAGIC=b'SH54'; HEADER=84; LIMIT=128*1024

def packed_name(name):
    a,b=name.split('.')
    return (a.ljust(8)+b.ljust(3)).encode('ascii')+b'\0'
def fnv(data):
    h=2166136261
    for b in data:h=((h^b)*16777619)&0xffffffff
    return h

def build_bundle(directory):
    pieces=[(Path(directory)/n).read_bytes() for n in NAMES]
    total=HEADER+sum(map(len,pieces))
    if total>LIMIT or any(not p.startswith(b'MZ') for p in pieces):raise ValueError('invalid shell PE bundle or size exceeds 128 KiB')
    out=bytearray(struct.pack('<4sII',MAGIC,total,3));offset=HEADER
    for n,p in zip(NAMES,pieces):
        out+=struct.pack('<12sIII',packed_name(n),offset,len(p),fnv(p));offset+=len(p)
    return bytes(out)+b''.join(pieces)

def parse_bundle(data):
    if len(data)<HEADER:raise ValueError('truncated shell bundle')
    magic,total,count=struct.unpack_from('<4sII',data)
    if magic!=MAGIC or count!=3 or not HEADER<=total<=min(LIMIT,len(data)):raise ValueError('invalid shell bundle header')
    result={};end=HEADER
    for i,n in enumerate(NAMES):
        name,off,size,h=struct.unpack_from('<12sIII',data,12+i*24)
        if name!=packed_name(n) or off!=end or not size or size>total-off:raise ValueError('invalid shell bundle entry')
        p=data[off:off+size]
        if fnv(p)!=h or not p.startswith(b'MZ'):raise ValueError('shell bundle checksum mismatch')
        result[n]=p;end+=size
    if end!=total:raise ValueError('invalid shell bundle length')
    return result
