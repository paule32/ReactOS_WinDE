"""Independent host-side validation of generated FAT fixtures (not a kernel test)."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import unittest
import struct
from make_fat import volume, PAYLOAD

class Fixtures(unittest.TestCase):
    def test_volumes(self):
        for kind in (12,16,32):
            with self.subTest(kind=kind):
                b=volume(kind)
                u16=lambda n: struct.unpack_from('<H',b,n)[0]
                u32=lambda n: struct.unpack_from('<I',b,n)[0]
                self.assertEqual(b[510:512],b'\x55\xaa')
                self.assertEqual(u16(11),512)
                self.assertEqual(b[13],1)
                total=u16(19) or u32(32)
                self.assertEqual(total*512,len(b))
                start=u16(14); size=u16(22) or u32(36)
                root=start+b[16]*size; first=root+(u16(17)*32+511)//512
                count=total-first
                self.assertEqual(12 if count<4085 else 16 if count<65525 else 32,kind)
                fat=b[start*512:(start+size)*512]
                self.assertEqual(fat,b[(start+size)*512:(start+2*size)*512])
                def next_cluster(c):
                    if kind==12:
                        v=int.from_bytes(fat[c+c//2:c+c//2+2],'little')
                        return (v>>(4 if c&1 else 0))&4095
                    return int.from_bytes(fat[c*(kind//8):(c+1)*(kind//8)],'little') & (0xffff if kind==16 else 0xfffffff)
                directory=(first+u32(44)-2 if kind==32 else root)*512
                self.assertEqual(b[directory:directory+11],b'HELLO   TXT')
                self.assertEqual(u32(directory+28),700)
                c=u16(directory+26)
                self.assertEqual(c,3); self.assertEqual(next_cluster(c),5)
                result=b[(first+c-2)*512:(first+c-1)*512]
                c=next_cluster(c)
                result+=b[(first+c-2)*512:(first+c-1)*512]
                self.assertGreaterEqual(next_cluster(c),{12:0xff8,16:0xfff8,32:0xffffff8}[kind])
                self.assertEqual(result[:700],PAYLOAD)

if __name__=='__main__': unittest.main()
