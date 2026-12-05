"""Verify the boot-time static kernel module boundary using the real linker."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib
import shutil
import struct
import tempfile
import unittest
from tools.build_boot_userland50 import build

class LoaderModule75(unittest.TestCase):
    @unittest.skipUnless(all(shutil.which(x) for x in ('gcc','ld','objcopy')), 'i386 ELF tools required')
    def test_module_split(self):
        base = 0x111180
        with tempfile.TemporaryDirectory() as td:
            out = pathlib.Path(td)
            image = build(base, cc='gcc', ld='ld', out=out, shell=True)
            obj = (out/'pe_loader.kmod.o').read_bytes()
            self.assertEqual(obj[:6], b'\x7fELF\x01\x01')
            self.assertEqual(struct.unpack_from('<HH',obj,16), (1,3))
            core = (out/'supervisor.kmod.bin').read_bytes()
            loader = (out/'pe_loader.kmod.bin').read_bytes()
            self.assertGreater(len(loader), 1000)
            offset = len(image)-len(loader)
            self.assertEqual(image, core.ljust(offset,b'\0')+loader)
            self.assertIn(f'PE loader base: 0x{base+offset:08x}', (out/'pe_loader.kmod.map').read_text())
            self.assertEqual(image[:8], b'ULB5\x03\0\0\0')
