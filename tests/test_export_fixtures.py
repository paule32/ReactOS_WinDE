# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import unittest
from boot_layout import fat_lba
from export_fixtures import extract_fixtures
from make_fat import volume, PAYLOAD
from make_pe import make_pe
from make_sys import make_sys
from make_exe import make_exe
from make_user20 import make_module

class ExportTest(unittest.TestCase):
    def test_all_stages(self):
        for stage in tuple(range(8,31)):
            with self.subTest(stage=stage):
                pe = make_pe() if stage >= 9 else None
                sys = make_sys() if stage >= 14 else None
                exe = make_exe() if stage >= 16 else None
                dlls = None
                if stage >= 20:
                    exe = make_module("hello")
                    dlls = {name+".dll":make_module(name) for name in ("ntdll","kernel32")}
                lba = fat_lba(stage)
                image = bytes(lba*512)+volume(12,pe=pe,sys=sys,exe=exe,dlls=dlls)
                expected = {'hello.txt':PAYLOAD}
                for name, data in [('demo.dll',pe),('demo.sys',sys),('hello.exe',exe)]:
                    if data is not None: expected[name] = data
                if dlls: expected.update(dlls)
                self.assertEqual(extract_fixtures(image,stage),expected)
                with self.assertRaises(ValueError):
                    extract_fixtures(image[:-1],stage)

if __name__ == '__main__': unittest.main()
