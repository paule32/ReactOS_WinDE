"""Compile fixtures separately and run the actual DBRUN file loader offline."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

import test_stage267

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(platform.system() == 'Linux' and shutil.which('gcc'), 'Linux ABI fixture')
class Command268(unittest.TestCase):
    def test_source_free(self):
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work)
            compilers = [folder / 'cc-dos', folder / 'cc-win']
            runners = [folder / 'run-dos', folder / 'run-win']
            for i, flags in enumerate([[], ['-DREDE_DBASEW262']]):
                test_stage267.Bytecode267().build(compilers[i], *flags)
                subprocess.run([
                    'gcc', '-no-pie', '-std=c11', '-Wall', '-Wextra', '-Werror',
                    '-Wno-unused-function', '-DREDE_BC267', '-DREDE_DBRUN267', *flags,
                    'src/tests/dbrun268_host.c', 'src/userland/dbasec/parser.c',
                    'src/userland/dbasec/preproc218.c', '-o', runners[i]
                ], cwd=ROOT, check=True)

            for name, mode in [('FOO.PRO', 'write'), ('FORM1.WFO', 'form')]:
                path = folder / name
                for i, compiler in enumerate(compilers):
                    subprocess.run([compiler, path, '1979', mode], check=True,
                                   cwd=ROOT / 'examples/bc267', timeout=15)
                    for j, runner in enumerate(runners):
                        expected = 'other' if i == 0 and j == 1 else mode
                        subprocess.run([runner, path, expected], cwd=folder, check=True, timeout=15)
                if mode == 'write':
                    path.write_bytes(path.read_bytes()[:-1])
                    for runner in runners:
                        subprocess.run([runner, path, 'corrupt'], cwd=folder, check=True, timeout=15)


if __name__ == '__main__':
    unittest.main()
