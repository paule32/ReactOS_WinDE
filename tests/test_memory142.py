"""Stage 142: real PMM accounting routine and MEM command, synthetic page tables."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest
ROOT=Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('clang'),'clang required')
class Memory142(unittest.TestCase):
    def test_accounting_and_command(self):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'memtest'
            subprocess.run(['clang','-Wall','-Wextra','-Werror','src/kernel/userland/memory_info.c','src/userland/netapps/mem.c','src/tests/memory142_host.c','-o',str(exe)],cwd=ROOT,check=True)
            subprocess.run([str(exe)],cwd=ROOT,check=True)
if __name__=='__main__':unittest.main()
