# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
from tools import build_probe50 as probe

class FixtureTests(unittest.TestCase):
    def test_missing_set_rebuilt(self):
        with tempfile.TemporaryDirectory() as d:
            out=Path(d)
            def build(out):
                for name in probe.NAMES:
                    (out/name).write_bytes(b'test')
            with patch.object(probe,'build',side_effect=build) as mocked:
                self.assertEqual(probe.ensure(out),out)
                mocked.assert_called_once_with(out=out)
                probe.ensure(out)
                mocked.assert_called_once_with(out=out)
                (out/'LEAF.DLL').unlink()
                probe.ensure(out)
                self.assertEqual(mocked.call_count,2)
    def test_missing_tool_diagnostic(self):
        with tempfile.TemporaryDirectory() as d, patch.object(probe,'build',side_effect=FileNotFoundError('clang')):
            with self.assertRaisesRegex(SystemExit,'PE_CC and PE_LINK'):
                probe.ensure(d)
    def test_real_clean_build(self):
        with tempfile.TemporaryDirectory() as d:
            out=probe.ensure(d)
            for name in probe.NAMES:
                self.assertTrue((out/name).stat().st_size)
                if name.endswith(('.EXE','.DLL')):
                    self.assertEqual((out/name).read_bytes()[:2],b'MZ')

if __name__=='__main__':unittest.main()
