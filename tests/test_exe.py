"""Independent checks of the Stage 16 PE32 and FAT12 fixture."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import struct
import unittest
from make_exe import make_exe, CODE
from make_fat import volume
from make_pe import make_pe
from make_sys import make_sys

class ExeTest(unittest.TestCase):
    def test_header_and_code(self):
        b = make_exe()
        u16 = lambda p: struct.unpack_from('<H', b, p)[0]
        u32 = lambda p: struct.unpack_from('<I', b, p)[0]
        self.assertEqual(len(b), 1024)
        self.assertEqual(b[:2], b'MZ')
        self.assertEqual(b[u32(0x3c):u32(0x3c)+4], b'PE\0\0')
        self.assertEqual((u16(0x84),u16(0x86)), (0x14c,1))
        o = 0x98
        self.assertEqual((u16(o),u32(o+16),u32(o+28),u32(o+56),u16(o+68)), (0x10b,4096,0x60000000,8192,3))
        self.assertEqual(b[o+96:o+224], bytes(128))
        p = o+224
        self.assertEqual(b[p:p+5], b'.text')
        self.assertEqual((u32(p+12),u32(p+16),u32(p+20),u32(p+36)), (4096,512,512,0x60000020))
        self.assertEqual(b[512:512+len(CODE)], CODE)
        self.assertEqual(CODE[:12], bytes.fromhex('a100000100c6050010006000'))
        self.assertTrue(CODE.endswith(b'Hello from Ring 3!\n'))
    def test_fat(self):
        b = volume(12, pe=make_pe(), sys=make_sys(), exe=make_exe())
        p = 1536+96
        self.assertEqual(b[p:p+11], b'HELLO   EXE')
        c,size = struct.unpack_from('<HI', b,p+26)
        fat = b[512:1024]
        self.assertEqual(fat,b[1024:1536])
        out = bytearray()
        for expected in (12,13):
            self.assertEqual(c,expected)
            start = (4+c-2)*512
            out.extend(b[start:start+512])
            c = (int.from_bytes(fat[c+c//2:c+c//2+2],'little') >> (4 if c&1 else 0)) & 4095
        self.assertGreaterEqual(c,0xff8)
        self.assertEqual(size,1024)
        self.assertEqual(out[:size],make_exe())
    def test_bad_code(self):
        for code in (b'\xc3', b'\x90'+CODE[1:], CODE[:-1], CODE[:12]+bytes(512)+CODE[-19:]):
            with self.assertRaises(ValueError):
                make_exe(code)
if __name__ == '__main__': unittest.main()
