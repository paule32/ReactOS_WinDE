"""Build the trusted Stage 14 PE32 SYS fixture."""
import struct
from pathlib import Path
from make_pe import make_pe
CODE = bytes.fromhex('8b542404c70240104000c74204801040006a29ff158020400083f82a750d6a21ff159020400031c0c20800b80d0000c0c20800000000000000000000000000008b54240831c9b8100000c0837a0403751db8230000c0837a0c047212578b7a08c707314d44575fb90400000031c0515052ff1584204000c208000000000000008b442404c7400801000000c20400')
def make_sys(code=CODE):
    if code != CODE:
        raise ValueError('SYS code differs from verified fixture; check fixups')
    b=bytearray(make_pe())
    def w(off,fmt,*v): struct.pack_into('<'+fmt,b,off,*v)
    o=0x98
    w(0x84+18,'H',0x0102)
    b[0x200:0x600]=bytes(0x400)
    b[0x200:0x200+len(code)]=code
    b[o+96:o+224]=bytes(128)
    for i,rva,size in [(1,0x2000,60),(5,0x2100,20),(12,0x2080,24)]: w(o+96+i*8,'II',rva,size)
    w(0x400,'IIIII',0x2060,0,0,0x20a0,0x2080)
    w(0x414,'IIIII',0x2070,0,0,0x20b0,0x2090)
    for p in (0x460,0x480): w(p,'III',0x20c0,0x20d0,0)
    for p in (0x470,0x490): w(p,'II',0x20f0,0)
    for p,s in [(0x4a0,b'ntoskrnl.exe\0'),(0x4b0,b'hal.dll\0'),(0x4c2,b'DemoAddOne\0'),(0x4d2,b'RedeCompleteIrp\0'),(0x4f2,b'READ_PORT_UCHAR\0')]:
        b[p:p+len(s)]=s
    # relocation table follows import strings (0x4f2 + 16 = 0x502)
    w(o+96+5*8,'II',0x2120,20)
    w(0x520,'II6H',0x1000,20,0x3006,0x300d,0x3015,0x3022,0x3073,0)
    return bytes(b)
if __name__=='__main__':
    p=Path('dist/demo.sys'); p.parent.mkdir(exist_ok=True); p.write_bytes(make_sys()); print(p)
