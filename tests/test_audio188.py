"""Stage 188: independent PCM diagnostic, DMA watchdog and C64 commands."""
import _repo  # Set up project imports for direct test execution.
import pathlib, subprocess, tempfile, unittest, shutil
import test_c64186 as base
ROOT=pathlib.Path(__file__).parents[1]
@unittest.skipUnless(shutil.which('gcc'),'requires GCC')
class Audio188(unittest.TestCase):
    def test_testtone_mixer_and_watchdog(self):
        with tempfile.TemporaryDirectory() as d:
            exe=pathlib.Path(d)/'pcm188'
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror',str(ROOT/'src/tests/pcm188_host.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=10)
class C64188(base.C64Stage186):
    def test_exact_sid_sequence_and_audioinfo(self):
        for line in ['POKE 54290,0','POKE 54286,69','POKE 54287,29',
                     'POKE 54291,0','POKE 54292,240','POKE 54295,0',
                     'POKE 54296,15','POKE 54290,33']:
            self.enter(line)
        self.run_ticks(10)
        self.assertEqual(self.lib.peek186(54300),255)
        self.assertTrue(any(self.lib.pcm186(i) for i in range(self.lib.pcmcount186())))
        self.enter('AUDIOINFO')
        self.assertIn('SID TICKS: 10',self.text())
        self.assertIn('ENV 3: 255',self.text())
        self.assertIn('HOST: NO AC97 DEVICE',self.text())
        self.enter('SOUNDTEST')
        self.assertIn('HOST: NO AC97 DEVICE',self.text())
if __name__=='__main__':unittest.main()
