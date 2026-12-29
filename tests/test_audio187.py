"""Stage 187: host audio protocol, protected syscall and analog filter tests."""
import _repo  # Set up project imports for direct test execution.
import pathlib, subprocess, tempfile, unittest, shutil
from test_c64186 import C64Stage186
ROOT=pathlib.Path(__file__).parents[1]
@unittest.skipUnless(shutil.which('gcc'),'requires GCC')
class Audio187(unittest.TestCase):
    def run_host(self,source,extra=()):
        with tempfile.TemporaryDirectory() as d:
            exe=pathlib.Path(d)/'audio'
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror','-DREDE_DOS_HOST',str(ROOT/'src/tests'/source),*map(str,extra),'-o',str(exe),'-lm'],check=True)
            subprocess.run([str(exe)],check=True,timeout=60)
    def test_ac97_queue_dma_and_resample(self):
        self.run_host('pcm187_host.c')
    def test_filter_response(self):
        self.run_host('sid_filter187_host.c')
    def test_pcm_syscall(self):
        k=ROOT/'src/kernel/userland';n=ROOT/'src/native';a=ROOT/'src/userland/amiga'
        self.run_host('pcm187_service_host.c',(*sorted(k.glob('*.c')),n/'fat32.c',a/'adf.c',a/'tools.c'))
    def test_shared_wiring(self):
        self.assertIn('call pcm_idle187',(ROOT/'src/kernel/kernel.asm').read_text())
        self.assertIn('push dword 7',(ROOT/'src/kernel/wm/retro30.asm').read_text())
        self.assertIn('exchange(8)',(ROOT/'src/kernel/userland/boot/boot_shell.c').read_text())
        self.assertIn('pcm187_sid(sid_pcm,sid_pcm_count)',(ROOT/'src/native/retro/c64_chips186.inc').read_text())
        self.assertIn('RedePcmCall',(ROOT/'src/userland/kernel32/kernel32.c').read_text())
class SID187(C64Stage186):
    def test_sid_register_filter_routing(self):
        p=self.lib.poke186
        p(0xd400,0x34);p(0xd401,0x12);p(0xd405,0);p(0xd406,0xf0);p(0xd404,0x21)
        p(0xd418,15);self.run_ticks(5)
        self.assertTrue(any(self.lib.pcm186(i) for i in range(self.lib.pcmcount186())))
        p(0xd417,1);self.run_ticks(5)
        self.assertTrue(all(not self.lib.pcm186(i) for i in range(self.lib.pcmcount186())))
        p(0xd415,4);p(0xd416,40);p(0xd418,31);self.run_ticks(5)
        self.assertTrue(any(self.lib.pcm186(i) for i in range(self.lib.pcmcount186())))
        p(0xd404,0);p(0xd40e,0x34);p(0xd40f,0x12);p(0xd413,0);p(0xd414,0xf0);p(0xd412,0x21)
        p(0xd417,0);p(0xd418,143);self.run_ticks(20)
        self.assertTrue(all(not self.lib.pcm186(i) for i in range(self.lib.pcmcount186())))
        p(0xd417,4);p(0xd418,159);self.run_ticks(5)
        self.assertTrue(any(self.lib.pcm186(i) for i in range(self.lib.pcmcount186())))
if __name__=='__main__':unittest.main()
