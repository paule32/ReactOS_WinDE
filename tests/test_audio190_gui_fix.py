"""Stage 190 Fix 1: actual GUI console and AUDIOTST code, mock hardware."""
import _repo  # Set up project imports for direct test execution.
import pathlib, shutil, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).parents[1]
@unittest.skipUnless(shutil.which('gcc'),'GCC required')
class Audio190GuiFix(unittest.TestCase):
    def run_host(self,name):
        with tempfile.TemporaryDirectory() as d:
            exe=pathlib.Path(d)/'test'
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation','-no-pie',str(ROOT/'src/tests'/name),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=10)
    def test_gui_console(self): self.run_host('audio190_gui_fix_host.c')
    def test_diagnostic(self): self.run_host('audiotst190_fix_host.c')
    def test_supervisor_gate(self):
        self.assertIn('!panel159_valid_kind(q[4])',(ROOT/'src/kernel/userland/boot/editor159.inc').read_text())
