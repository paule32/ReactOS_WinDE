"""Build a small PE32 fixture from NASM code (or equivalent reference bytes)."""
import struct
from pathlib import Path
import argparse
CODE = bytes.fromhex('a10020400050ff1550204000c3')
def make_pe(code=CODE):
    if code != CODE:
        raise ValueError('Unexpected demo instructions; update relocation offsets')
    b=bytearray(0x600)
    def w(off,fmt,*v): struct.pack_into('<'+fmt,b,off,*v)
    b[:2]=b'MZ'; w(0x3c,'I',0x80); b[0x80:0x84]=b'PE\0\0'
    w(0x84,'HHIIIHH',0x14c,2,0,0,0,224,0x2102)
    o=0x98
    w(o,'HBBIIIIII',0x10b,0,0,0x200,0x200,0,0x1000,0x1000,0x2000)
    w(o+28,'III',0x400000,0x1000,0x200)
    w(o+40,'HHHHHH',4,0,0,0,4,0)
    w(o+56,'IIIHHIIIIII',0x3000,0x200,0,1,0,0x10000,0x1000,0x10000,0x1000,0,16)
    for i,rva,size in [(0,0x2080,0x60),(1,0x2020,40),(5,0x2100,12),(12,0x2050,8)]: w(o+96+i*8,'II',rva,size)
    for i,(name,rva,raw,flags) in enumerate([(b'.text',0x1000,0x200,0x60000020),(b'.data',0x2000,0x400,0xc0000040)]):
        p=o+224+i*40; b[p:p+len(name)]=name; w(p+8,'IIIIIIHHI',0x200,rva,0x200,raw,0,0,0,0,flags)
    b[0x200:0x200+len(code)]=code
    w(0x400,'I',41)
    w(0x420,'IIIII',0x2048,0,0,0x2060,0x2050)
    w(0x448,'II',0x2070,0); w(0x450,'II',0x2070,0)
    b[0x460:0x46d]=b'ntoskrnl.exe\0'; w(0x470,'H',0); b[0x472:0x47e]=b'DemoAddOne\0\0'
    w(0x480,'IIHHIIIIIII',0,0,0,0,0x20b0,1,1,1,0x20a8,0x20ac,0x20d0)
    w(0x4d0,'H',0); w(0x4a8,'I',0x1000); w(0x4ac,'I',0x20c0)
    b[0x4b0:0x4b9]=b'DEMO.DLL\0'; b[0x4c0:0x4ca]=b'TestEntry\0'
    w(0x500,'IIHH',0x1000,12,0x3001,0x3008)
    return bytes(b)
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('--code',type=Path); p.add_argument('--output',type=Path,default=Path('dist/demo.dll')); a=p.parse_args(); a.output.parent.mkdir(parents=True,exist_ok=True); a.output.write_bytes(make_pe(a.code.read_bytes() if a.code else CODE))
