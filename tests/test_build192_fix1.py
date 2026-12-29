"""Regression tests for normal and numbered kernel release markers."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import runpy
import tempfile
import unittest

MODULE = Path(__file__).resolve().parents[1] / 'tools/build_stamp160.py'


class Release192Fix1(unittest.TestCase):
    def load(self, source):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            module = root / 'tools/build_stamp160.py'
            kernel = root / 'src/kernel/kernel.asm'
            module.parent.mkdir(parents=True)
            kernel.parent.mkdir(parents=True)
            module.write_bytes(MODULE.read_bytes())
            kernel.write_bytes(source)
            return runpy.run_path(str(module))

    def test_normal_and_fix_versions(self):
        for suffix, release in [(b'', 'Stage 192'), (b' FIX 1', 'Stage 192 Fix 1'),
                                (b' FIX 12', 'Stage 192 Fix 12')]:
            for newline in (b'\n', b'\r\n'):
                with self.subTest(suffix=suffix, newline=newline):
                    marker = b'REACTOS DE STAGE 192' + suffix
                    m = self.load(b"release160fix1 db '" + marker + b"',10,0" + newline)
                    self.assertEqual(m['RELEASE'], release)
                    self.assertEqual(m['KERNEL_MARKER'], marker)
                    m['validate_kernel_release'](marker + b'\n\0')
                    for bad in (b'REACTOS DE STAGE 191', marker + b'0', marker + b' FIX 99'):
                        with self.assertRaises(ValueError):
                            m['validate_kernel_release'](bad + b'\n\0')
                    with self.assertRaises(ValueError):
                        m['validate_kernel_release'](marker + b'\n\0' + marker + b'\n\0')
                    with self.assertRaises(ValueError):
                        m['validate_kernel_release'](marker + b'\n\0REACTOS DE STAGE 191 FIX 2\n\0')

    def test_missing_duplicate_and_invalid_source(self):
        line = b"release160fix1 db 'REACTOS DE STAGE 192 FIX 1',10,0\n"
        for source in (b'', line * 2, line.replace(b'FIX 1', b'FIX X')):
            with self.subTest(source=source), self.assertRaisesRegex(ValueError, 'exactly one'):
                self.load(source)


if __name__ == '__main__':
    unittest.main()
