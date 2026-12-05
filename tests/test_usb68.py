# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib,struct,tempfile,unittest
from build_usb import assemble,START
class USB68(unittest.TestCase):
 def test_image(self):
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);boot=bytearray(1474560);boot[510:512]=b'\x55\xaa';boot[512:516]=b'TEST';(p/'boot').write_bytes(boot)
   output=assemble(p/'boot',p/'usb',272)
   with output.open('rb') as f:
    m=f.read(512);self.assertEqual(struct.unpack_from('<II',m,454),(START,272*2048));self.assertEqual(m[450],12);self.assertEqual(f.read(4),b'TEST');f.seek(START*512);b=f.read(512);self.assertEqual(b[82:90],b'FAT32   ');self.assertEqual(struct.unpack_from('<I',b,28)[0],START);f.seek((START+6)*512);self.assertEqual(f.read(512),b)
   self.assertEqual(output.stat().st_size,(START+272*2048)*512)
   with self.assertRaises(FileExistsError):assemble(p/'boot',output,272)
