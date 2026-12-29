"""Round-trip both native bytecode targets through the guest C codec and VM."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(platform.system() == 'Linux' and shutil.which('gcc'), 'Linux guest ABI fixture')
class Bytecode267(unittest.TestCase):
    def build(self, exe, *flags):
        subprocess.run(['gcc', '-no-pie', '-std=c11', '-Wall', '-Wextra', '-Werror',
                        '-Wno-unused-function', '-DREDE_BC267', *flags,
                        'src/tests/bytecode267_host.c', 'src/userland/dbasec/parser.c',
                        'src/userland/dbasec/preproc218.c', '-o', exe], cwd=ROOT, check=True)

    def check_target(self, *flags):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / 'bytecode'
            self.build(exe, *flags)
            subprocess.run([exe], cwd=ROOT/'examples/bc267', check=True, timeout=15)

    def test_combined(self):
        with tempfile.TemporaryDirectory() as work:
            dos, win, file = [Path(work) / n for n in ('dos', 'win', 'PROGRAM1.PRO')]
            self.build(dos)
            self.build(win, '-DREDE_DBASEW262')

            def act(exe, value, mode):
                subprocess.run([exe, file, str(value), mode],
                               cwd=ROOT/'examples/bc267', check=True, timeout=15)
            act(win, 1979, 'write')
            act(dos, 1979, 'write')
            size = file.stat().st_size
            act(win, 1979, 'read')
            act(dos, 2026, 'write')
            act(win, 1979, 'read')
            act(win, 2026, 'write')
            act(dos, 2026, 'read')
            act(win, 2026, 'read')
            self.assertEqual(size, file.stat().st_size)
            result = subprocess.check_output(['python', ROOT/'tools/dbcode267.py', file, '--list'])
            self.assertIn(b'WIN32', result)
            self.assertIn(b'DOS32', result)

    def test_win32(self):
        self.check_target('-DREDE_DBASEW262')

    def test_dos32(self):
        self.check_target()


if __name__ == '__main__':
    unittest.main()
