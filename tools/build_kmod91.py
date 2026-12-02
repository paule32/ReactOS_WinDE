"""Build a freestanding PE32 test kernel module, with a standard section table.
The position-independent demonstration code returns success; it is not a driver.
"""
import argparse
import struct
from pathlib import Path

def build():
    p=bytearray(0x800)
    def put(off,fmt,*v): struct.pack_into('<'+fmt,p,off,*v)
    p[:2]=b'MZ';put(0x3c,'I',0x80);p[0x80:0x84]=b'PE\0\0'
    put(0x84,'HHIIIHH',0x14c,2,0,0,0,224,0x2103)
    o=0x98;put(o,'H',0x10b);put(o+4,'II',512,512);put(o+16,'IIIIII',0x1000,0x1000,0x2000,0x400000,0x1000,512)
    put(o+40,'HHHHHH',4,0,0,0,4,0);put(o+56,'II',0x3000,512);put(o+68,'HH',1,0);put(o+72,'IIIIII',0x10000,0x1000,0x10000,0x1000,0,16)
    for i,(name,va,off,sz,flags) in enumerate(((b'.text',0x1000,0x200,8,0x60000020),(b'.kmod',0x2000,0x400,64,0x40000040))):
        s=o+224+40*i;p[s:s+len(name)]=name;put(s+8,'IIIIIIHHI',sz,va,512,off,0,0,0,0,flags)
    p[0x200:0x208]=b'\x31\xc0\xc3\x90\x31\xc0\xc3\x90'
    put(0x400,'IIIHHHHHHIIIIIII',0x444f4d4b,52,4,1,0,1,0,0,0,0,0,0x1000,0x1004,0x2034,0,0)
    p[0x434:0x43e]=b'probe.kmod';return bytes(p[:0x600])

if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('--out',type=Path,default=Path('dist/kmods/probe.kmod'));o=a.parse_args().out;o.parent.mkdir(parents=True,exist_ok=True);o.write_bytes(build());print(o)
