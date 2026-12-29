"""Stage 201 dBASE language, limits and memory regression."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest
ROOT=Path(__file__).resolve().parents[1]
class Stage201(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'),'gcc required')
    def test_interpreter(self):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'parser201'
            subprocess.run(['gcc','-std=c99','-O2','-Wall','-Wextra','-Werror','-I',str(ROOT/'src/userland/dbasec'),str(ROOT/'src/tests/dbasec201_host.c'),str(ROOT/'src/userland/dbasec/parser.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=60)
    def test_editor_to_interpreter(self):
        from test_stage144 import Stage144
        Stage144()._editor_run('src/tests/dbasec201_editor_host.c',[[]])
if __name__=='__main__': unittest.main()
