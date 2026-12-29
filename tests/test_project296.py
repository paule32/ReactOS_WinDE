"""Project 296: bytecode timestamps and NC32 dual-panel viewer."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest
from test_stage267 import Bytecode267
ROOT=Path(__file__).resolve().parents[1]
class Project296(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'),'gcc required')
    def test_metadata(self):
        for flags in ((),('-DREDE_DBASEW262',)):
            with tempfile.TemporaryDirectory() as work:
                exe=Path(work)/'bc296'
                Bytecode267().build(exe,'-DREDE_CACHE296_TEST',*flags)
                subprocess.run([exe],cwd=ROOT/'examples/bc267',check=True,timeout=30)
    @unittest.skipUnless(shutil.which('gcc'),'gcc required')
    def test_nc(self):
        with tempfile.TemporaryDirectory() as work:
            exe=Path(work)/'nc296'
            subprocess.run(['gcc','-no-pie','-Wall','-Wextra','-Werror','-O2',str(ROOT/'src/tests/nc296_host.c'),'-o',str(exe)],check=True)
            subprocess.run([exe],check=True)
    def test_catalogue(self):
        from tools.build_shell54 import GRAPH_APPS,GUI_APPS,NET_NAMES
        self.assertIn(('NC32.EXE','NC32.EXE',7,'DOS Prompt - NC32'),GRAPH_APPS)
        self.assertEqual(GUI_APPS['NCT32.EXE'],7)
        self.assertIn('NCT32.EXE',NET_NAMES)
        self.assertIn("(text_apps/'NC32.EXE').write_bytes",(ROOT/'build_iso.py').read_text())
if __name__=='__main__':unittest.main()
