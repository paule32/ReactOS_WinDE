"""Exercise actual PE application code against mock syscalls; not a QEMU test."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest
ROOT=Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('gcc'),'gcc required')
class Panel159(unittest.TestCase):
    def run_app(self,name):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/name
            subprocess.run(['gcc','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-no-pie',str(ROOT/f'src/tests/{name}_host.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=10)
    def test_settings(self):self.run_app('settings159')
    def test_help(self):self.run_app('help159')
