"""Stage 190 host tests, independent of QEMU. Run with Python unittest."""
import _repo  # Set up project imports for direct test execution.
import pathlib, shutil, subprocess, tempfile, unittest
from tools.audio_demo190 import write_samples
ROOT=pathlib.Path(__file__).parents[1]
CC=shutil.which('gcc') or shutil.which('clang')
@unittest.skipUnless(CC, 'requires GCC or Clang')
class Audio190(unittest.TestCase):
    def run_host(self, name, music=False):
        with tempfile.TemporaryDirectory() as d:
            folder=pathlib.Path(d)
            exe=folder/'audio190.exe'
            subprocess.run([CC,'-O2','-Wall','-Wextra','-Werror',str(ROOT/'src/tests'/name),'-o',str(exe)],check=True)
            args=[]
            if music:
                write_samples(folder)
                args=[str(folder/'DEMO190.MOD'),str(folder/'DEMO190.SID')]
            subprocess.run([str(exe),*args],check=True,timeout=30)
    def test_gain_capture(self):self.run_host('audio190_host.c')
    def test_winmm_queue(self):self.run_host('winmm190_host.c')
    def test_dsound(self):self.run_host('dsound190_host.c')
    def test_mod_sid(self):self.run_host('music190_host.c',True)
    def test_hda_ring(self):self.run_host('hda190_host.c')
    def test_mixer_window_kind(self):
        from tools.build_shell54 import GRAPH_APPS
        self.assertIn(('SNDVOL32.EXE','SNDVOL32.EXE',15,'Volume Control'),GRAPH_APPS)
        self.assertNotIn(14,[row[2] for row in GRAPH_APPS])
        self.assertIn('cmp byte [sm_window_kind155+eax-1],14', (ROOT/'src/kernel/wm/editor158.asm').read_text())
if __name__=='__main__':unittest.main()
