"""Stage 211: VGA register mock and dBASE print-manager event tests."""
import _repo  # Set up project imports for direct test execution.
import platform, shutil, subprocess, tempfile, unittest
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]

@unittest.skipUnless(platform.system() == 'Linux' and shutil.which('clang'), 'Linux clang required')
class Stage211(unittest.TestCase):
    def run_host(self, *sources):
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d) / 'test'
            subprocess.run(['clang', '-O1', '-Wall', '-Wextra', '-Werror', '-fno-pie', '-no-pie', *[str(ROOT / s) for s in sources], '-o', str(exe)], check=True)
            subprocess.run([str(exe)], check=True, timeout=15)
    def test_vga_registers(self):
        self.run_host('src/tests/vga_display211_host.c')
    def test_print_manager(self):
        self.run_host('src/tests/printset211_host.c', 'src/userland/printing/printset209.c')

if __name__ == '__main__':
    unittest.main()
