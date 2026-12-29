"""Exercise the actual supervisor allocator with host-emulated page tables."""
import _repo  # Set up project imports for direct test execution.
import pathlib, shutil, subprocess, tempfile, unittest, sys
ROOT = pathlib.Path(__file__).resolve().parents[1]
@unittest.skipUnless(sys.platform.startswith('linux') and shutil.which('gcc'), 'Linux GCC mmap harness required')
class VMM178(unittest.TestCase):
    def test_dynamic_arena(self):
        with tempfile.TemporaryDirectory() as d:
            exe = pathlib.Path(d)/'vmm178'
            subprocess.run(['gcc','-std=c11','-O2','-Wall','-Wextra','-Werror',str(ROOT/'src/tests/vmm178_host.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
