"""Project 292 form palette and categorized property inspector integration."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

@unittest.skipUnless(platform.system() == 'Linux' and shutil.which('gcc'), 'Linux GCC fixture')
class Project292(unittest.TestCase):
    def test_designer_and_bytecode(self):
        with tempfile.TemporaryDirectory() as work:
            work = Path(work)
            for name, args in [('designer292', []), ('runtime292', ['-DREDE_DBASEW262', '-DREDE_BC267',
                    'src/userland/dbasec/parser.c', 'src/userland/dbasec/preproc218.c'])]:
                exe = work / name
                subprocess.run(['gcc', '-no-pie', '-std=c11', '-Wall', '-Wextra', '-Werror',
                    '-Wno-misleading-indentation', '-Wno-unused-function', f'src/tests/{name}_host.c', *args,
                    '-o', exe], cwd=ROOT, check=True)
                subprocess.run([exe], cwd=work, check=True, timeout=20)

if __name__ == '__main__':
    unittest.main()
