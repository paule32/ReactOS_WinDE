"""Stage 218: stateful preprocessing, source maps, script exits and modal UI."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest
ROOT=Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('clang'),'clang required')
class Stage218(unittest.TestCase):
    def test_preprocessor(self):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'pp218'
            subprocess.run(['clang','-O1','-Wall','-Wextra','-Werror','-fsanitize=address,undefined',str(ROOT/'src/tests/preproc218_host.c'),str(ROOT/'src/userland/dbasec/preproc218.c'),str(ROOT/'src/userland/dbasec/parser.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
    def test_editor_shell_integration(self):
        from test_stage144 import Stage144
        Stage144()._editor_run('src/tests/dbasec218_host.c',[[]],preprocess=True)
if __name__=='__main__':unittest.main()
