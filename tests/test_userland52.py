# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import os
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
from tools import pe_toolchain52 as tc

class ToolchainTests(unittest.TestCase):
    def test_explicit_path_with_spaces(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/'tool folder';p.mkdir();exe=p/'clang.exe';exe.touch()
            self.assertEqual(tc.resolve(str(exe),'PE_CC','clang'),[str(exe)])
    def test_missing_explicit_tool(self):
        with self.assertRaisesRegex(FileNotFoundError,'PE_CC'):
            tc.resolve('missing-clang-52','PE_CC','clang')
    def test_native_sibling(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);cc=p/'clang.exe';link=p/'lld-link.exe';cc.touch();link.touch()
            with patch.dict(os.environ,{'PE_LINK':''}),patch.object(tc.shutil,'which',return_value=None):
                self.assertEqual(tc.resolve(None,'PE_LINK','lld-link',str(cc)),[str(link)])
    def test_path_search(self):
        with patch.dict(os.environ,{'PE_CC':''}),patch.object(tc.shutil,'which',return_value='/tools/clang'):
            self.assertEqual(tc.resolve(None,'PE_CC','clang'),['/tools/clang'])
