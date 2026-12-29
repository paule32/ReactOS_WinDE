"""Global supervisor queue on actual FAT32/USB service; Amiga callback test."""
import _repo  # Set up project imports for direct test execution.
import pathlib, subprocess, tempfile, unittest, shutil
ROOT=pathlib.Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('gcc'),'GCC required')
class Project300(unittest.TestCase):
 def test_queue(self):
  k=ROOT/'src/kernel/userland';u=ROOT/'src/drivers/usb'
  with tempfile.TemporaryDirectory() as d:
   exe=pathlib.Path(d)/'transfer300'
   subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror','-DREDE_DOS_HOST','-no-pie','-I',str(k),str(ROOT/'src/tests/transfer300_host.c'),*map(str,sorted(k.glob('*.c'))),str(ROOT/'src/native/fat32.c'),*(str(u/n) for n in ('volume.c','drives.c','media.c')),'-o',str(exe)],check=True)
   subprocess.run([str(exe)],check=True,timeout=120)
