"""Build a relocatable PE32 ABI probe. No external assembler required."""
import struct
from pathlib import Path
try:
    from .build_kmod91 import build
except ImportError:
    from build_kmod91 import build

def build_reloc():
    p=bytearray(build())
    p.extend(bytes(512))
    def put(off,fmt,*v): struct.pack_into('<'+fmt,p,off,*v)
    o=0x98
    put(0x86,'H',3);put(0x96,'H',0x2102)
    put(o+8,'I',1024);put(o+56,'I',0x4000)
    put(o+136,'II',0x3000,12)
    s=o+224+80;p[s:s+8]=b'.reloc\0\0'
    put(s+8,'IIIIIIHHI',12,0x3000,512,0x600,0,0,0,0,0x42000040)
    # init: mov eax,absolute address; mov eax,[eax]; xor eax,eax; ret; stop: xor eax,eax; ret
    p[0x200:0x210]=b'\xb8\x34\x20\x40\x00\x8b\x00\x31\xc0\xc3\x90\x90\x31\xc0\xc3\x90'
    put(o+224+8,'I',16);put(0x400+36,'I',0x100c)
    put(0x600,'IIHH',0x1000,12,0x3001,0)
    return bytes(p)

if __name__=='__main__':
    out=Path('dist/kmods/probe_reloc.kmod');out.parent.mkdir(parents=True,exist_ok=True);out.write_bytes(build_reloc());print(out)
