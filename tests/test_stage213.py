"""Stage 213: all seven VGA geometries and real FAT-backed display registry."""
import _repo  # Set up project imports for direct test execution.
import platform, shutil, subprocess, tempfile, unittest
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
@unittest.skipUnless(platform.system() == 'Linux' and shutil.which('clang') and shutil.which('gcc'), 'Linux clang/GCC required')
class Stage213(unittest.TestCase):
    def test_vga_modes(self):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'vga'
            subprocess.run(['clang','-O1','-Wall','-Wextra','-Werror',str(ROOT/'src/tests/vga_display213_host.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=15)
    def test_display_registry(self):
        k=ROOT/'src/kernel/userland';n=ROOT/'src/native'
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'registry'
            subprocess.run(['gcc','-DREDE_DOS_HOST','-O1','-Wall','-Wextra','-Werror','-Wno-misleading-indentation',str(ROOT/'src/tests/display_registry213_host.c'),*map(str,sorted(k.glob('*.c'))),str(n/'fat32.c'),*[str(n/'network'/f) for f in ('network.c','dns.c','net.c')],'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=15)
if __name__=='__main__':unittest.main()
