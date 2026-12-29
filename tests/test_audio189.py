"""Stage 189 targeted source/host integration tests."""
import _repo  # Set up project imports for direct test execution.
import pathlib, subprocess, tempfile, unittest, shutil, wave, struct
from tools.audio_demo189 import write_sample
from test_c64186 import C64Stage186
ROOT=pathlib.Path(__file__).parents[1]
@unittest.skipUnless(shutil.which('gcc'),'requires GCC')
class Audio189(unittest.TestCase):
    def host(self,name,*extra):
        with tempfile.TemporaryDirectory() as d:
            exe=pathlib.Path(d)/'audio189'
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror',str(ROOT/'src/tests'/name),*map(str,extra),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=10)
    def test_mix_paula_dma(self):self.host('audio189_host.c')
    def test_winmm_polling(self):self.host('winmm189_host.c')
    def test_wav_parser_and_resampling(self):self.host('wav189_host.c')
    def test_sid_exact_phase(self):self.host('sid189_host.c',ROOT/'src/native/fat32.c',ROOT/'src/drivers/usb/hid_keyboard.c')
    def test_wav_fixture(self):
        with tempfile.TemporaryDirectory() as d:
            p=write_sample(pathlib.Path(d)/'TONE189.WAV')
            with wave.open(str(p),'rb') as w:
                self.assertEqual((w.getnchannels(),w.getsampwidth(),w.getframerate(),w.getnframes()),(2,2,48000,144000))
                for left,right in ((True,False),(False,True),(True,True)):
                    samples=struct.unpack('<96000h',w.readframes(48000))
                    self.assertEqual((any(samples[::2]),any(samples[1::2])),(left,right))
class SID189(C64Stage186):
    def test_sid_profiles_and_ring_sync(self):
        self.enter('SIDMODEL 6581');self.assertIn('SID MODEL: 6581',self.text())
        self.enter('SIDMODEL 8580');self.assertIn('SID MODEL: 8580',self.text())
        p=self.lib.poke186
        for address,value in ((0xd400,0x21),(0xd401,0x18),(0xd405,0),(0xd406,0xf0),(0xd404,0x11),(0xd40e,0x55),(0xd40f,0x29),(0xd418,15)):
            p(address,value)
        self.run_ticks(5);baseline=[self.lib.pcm186(i) for i in range(self.lib.pcmcount186())]
        p(0xd404,0x15);self.run_ticks(5);ring=[self.lib.pcm186(i) for i in range(self.lib.pcmcount186())]
        p(0xd404,0x13);self.run_ticks(5);sync=[self.lib.pcm186(i) for i in range(self.lib.pcmcount186())]
        self.assertTrue(any(baseline));self.assertNotEqual(baseline,ring);self.assertNotEqual(ring,sync)
if __name__=='__main__':unittest.main()
