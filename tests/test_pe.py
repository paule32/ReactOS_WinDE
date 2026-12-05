"""Independent host checks of PE headers, imports, exports, fixups and FAT storage."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import struct
import unittest
from make_pe import make_pe, CODE
from make_fat import volume

class PETest(unittest.TestCase):
    def test_image(self):
        b=make_pe()
        u16=lambda x:struct.unpack_from('<H',b,x)[0]
        u32=lambda x:struct.unpack_from('<I',b,x)[0]
        self.assertEqual(len(b),1536)
        self.assertEqual(b[:2],b'MZ')
        p=u32(60); self.assertEqual(b[p:p+4],b'PE\0\0')
        self.assertEqual(u16(p+4),0x14c)
        self.assertEqual(u16(p+6),2)
        o=p+24; self.assertEqual(u16(o),0x10b)
        base=u32(o+28); self.assertEqual(base,0x400000)
        image=bytearray(u32(o+56)); image[:u32(o+60)]=b[:u32(o+60)]
        for i in range(u16(p+6)):
            h=o+u16(p+20)+40*i
            rva,size,raw=u32(h+12),u32(h+16),u32(h+20)
            image[rva:rva+size]=b[raw:raw+size]
        self.assertEqual(image[0x1000:0x1000+len(CODE)],CODE)
        def I(x):return struct.unpack_from('<I',image,x)[0]
        def Z(x):return image[x:image.index(0,x)]
        imp=u32(o+104); self.assertEqual(Z(I(imp+12)),b'ntoskrnl.exe')
        self.assertEqual(Z(I(I(imp))+2),b'DemoAddOne')
        self.assertEqual(image[imp+20:imp+40],bytes(20))
        exp=u32(o+96); self.assertEqual(Z(I(I(exp+32))),b'TestEntry')
        self.assertEqual(I(I(exp+28)),u32(o+16))
        reloc=u32(o+136); self.assertEqual(I(reloc+4),12)
        delta=0x50001000-base
        for x in (reloc+8,reloc+10):
            v=struct.unpack_from('<H',image,x)[0]; self.assertEqual(v>>12,3)
            target=I(reloc)+(v&4095)
            struct.pack_into('<I',image,target,(I(target)+delta)&0xffffffff)
        self.assertEqual(I(0x1001),0x50003000)
        self.assertEqual(I(0x1008),0x50003050)
        self.assertEqual(I(0x2000),41)
    def test_fat_embedding(self):
        b=volume(12,pe=make_pe()); self.assertEqual(len(b),32768)
        fat=b[512:1024]; self.assertEqual(fat,b[1024:1536])
        root=1536; self.assertEqual(b[root+32:root+43],b'DEMO    DLL')
        c,size=struct.unpack_from('<HI',b,root+32+26)
        self.assertEqual(size,1536); out=bytearray()
        for expected in (6,7,8):
            self.assertEqual(c,expected)
            start=(4+c-2)*512; out+=b[start:start+512]
            v=int.from_bytes(fat[c+c//2:c+c//2+2],'little'); c=(v>>(4 if c&1 else 0))&4095
        self.assertGreaterEqual(c,0xff8); self.assertEqual(out,make_pe())
    def test_bad_code(self):
        with self.assertRaises(ValueError): make_pe(b'\xc3')

if __name__=='__main__': unittest.main()
