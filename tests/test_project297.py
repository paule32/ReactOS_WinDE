"""Project 297: actual FAT32/USB service, mapped Amiga images and OFS/FFS."""
import _repo  # Set up project imports for direct test execution.
import pathlib, subprocess, tempfile, unittest, shutil
ROOT=pathlib.Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('gcc'),'GCC required')
class Project297(unittest.TestCase):
 def run_host(self,name,sources,extra=()):
  with tempfile.TemporaryDirectory() as d:
   exe=pathlib.Path(d)/name
   subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror',*extra,str(ROOT/'src/tests'/f'{name}_host.c'),*map(str,sources),'-o',str(exe)],check=True)
   subprocess.run([str(exe)],check=True,timeout=120)
 def test_ofs_ffs(self):
  self.run_host('adf297',[ROOT/'src/userland/amiga/adf.c'])
 def test_carrier(self):
  k=ROOT/'src/kernel/userland';a=ROOT/'src/userland/amiga'
  self.run_host('amiga297',[*sorted(k.glob('*.c')),ROOT/'src/native/fat32.c',a/'adf.c',a/'tools.c'],['-DREDE_DOS_HOST'])
 def test_nc_usb(self):
  k=ROOT/'src/kernel/userland';u=ROOT/'src/drivers/usb'
  self.run_host('nc297',[*sorted(k.glob('*.c')),ROOT/'src/native/fat32.c',*(u/n for n in ('volume.c','drives.c','media.c'))],['-DREDE_DOS_HOST','-no-pie','-I',str(k)])
