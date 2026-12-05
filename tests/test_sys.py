"""Independent checks of the Stage 14 fixture and FAT chain."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import struct
import unittest
from make_sys import make_sys, CODE
from make_pe import make_pe
from make_fat import volume

class SysTest(unittest.TestCase):
    def test_imports_and_relocations(self):
        b=make_sys()
        u=lambda p: struct.unpack_from('<I',b,p)[0]
        self.assertEqual(len(b),1536)
        self.assertEqual(u(0x98+104),0x2000)
        self.assertEqual(u(0x98+108),60)
        def raw(r): return r-0x2000+0x400
        def name(r):
            p=raw(r); return b[p:b.index(0,p)]
        for p,mod,names in [(0x400,b'ntoskrnl.exe',[b'DemoAddOne',b'RedeCompleteIrp']),(0x414,b'hal.dll',[b'READ_PORT_UCHAR'])]:
            self.assertEqual(name(u(p+12)),mod)
            for i,n in enumerate(names):
                v=u(raw(u(p))+4*i)
                self.assertEqual(name(v+2),n)
                self.assertEqual(u(raw(u(p+16))+4*i),v)
            self.assertEqual(u(raw(u(p))+4*len(names)),0)
        self.assertEqual(b[0x428:0x43c],bytes(20))
        self.assertEqual(u(0x524),20)
        for off,target in [(6,0x401040),(13,0x401080),(21,0x402080),(34,0x402090),(115,0x402084)]:
            self.assertEqual(u(0x200+off),target)
        self.assertEqual(struct.unpack_from('<6H',b,0x528),(0x3006,0x300d,0x3015,0x3022,0x3073,0))
        self.assertEqual(b[0x200:0x200+len(CODE)],CODE)
    def test_fat(self):
        b=volume(12,pe=make_pe(),sys=make_sys()); p=1536+64
        self.assertEqual(b[p:p+11],b'DEMO    SYS')
        c,size=struct.unpack_from('<HI',b,p+26)
        fat=b[512:1024]; out=bytearray()
        for expected in (9,10,11):
            self.assertEqual(c,expected); start=(4+c-2)*512; out+=b[start:start+512]
            c=(int.from_bytes(fat[c+c//2:c+c//2+2],'little')>>(4 if c&1 else 0))&4095
        self.assertGreaterEqual(c,0xff8); self.assertEqual(out[:size],make_sys())
    def test_bad_code(self):
        with self.assertRaises(ValueError): make_sys(b'\xc3')
if __name__=='__main__': unittest.main()
