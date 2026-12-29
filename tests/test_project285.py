"""GNU GMP host tests for both bytecode targets and CALC, with real libgmp."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
@unittest.skipUnless(platform.system()=='Linux' and shutil.which('gcc'), 'Linux GCC and GMP development headers required')
class Project285(unittest.TestCase):
    def run_target(self,*flags):
        with tempfile.TemporaryDirectory() as work:
            exe=Path(work)/'fixture'
            subprocess.run(['gcc','-O2','-no-pie','-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-DREDE_GMP285','-DREDE_BC267',*flags,'src/tests/bytecode267_host.c','src/userland/dbasec/parser.c','src/userland/dbasec/preproc218.c','-lgmp','-o',exe],cwd=ROOT,check=True)
            subprocess.run([exe],cwd=ROOT/'examples/bc267',check=True,timeout=100)
    def test_text_dos32(self): self.run_target()
    def test_gui_win32(self): self.run_target('-DREDE_DBASEW262')
    def test_calculator(self):
        with tempfile.TemporaryDirectory() as work:
            exe=Path(work)/'calc'
            subprocess.run(['gcc','-O2','-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-DREDE_GMP285','src/tests/calculator168_host.c','-lgmp','-o',exe],cwd=ROOT,check=True)
            subprocess.run([exe],check=True,timeout=15)
if __name__=='__main__': unittest.main()
