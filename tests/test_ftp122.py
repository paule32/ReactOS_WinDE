"""Stage 122: real C FTP server, INI storage and FAT32 mock disk."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest
ROOT = Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('gcc'), 'GCC required')
class FTP122(unittest.TestCase):
    def test_server_and_storage(self):
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d)/'ftp122'
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-fno-pie','-no-pie','tests/ftp122_host.c','tests/share122_fatmock.c','src/common/sha25675.c','-o',str(exe)],cwd=ROOT,check=True)
            subprocess.run([str(exe)],cwd=ROOT,check=True)
if __name__ == '__main__': unittest.main()
