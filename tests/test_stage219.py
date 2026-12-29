"""Live GUI switch: VGA register simulation; menu integration in test_desktop141."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest
ROOT=Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('clang'),'clang required')
class Stage219(unittest.TestCase):
    def test_graphics_registers(self):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'vga219'
            subprocess.run(['clang','-Wall','-Wextra','-Werror','-O1','src/tests/vga_graph219_host.c','-o',str(exe)],cwd=ROOT,check=True)
            subprocess.run([str(exe)],check=True)
if __name__=='__main__':unittest.main()
