"""Exercise drive selectors in the actual SHELL32 UI with mocked KERNEL32."""
import _repo  # Set up project imports for direct test execution.
import pathlib, subprocess, tempfile, unittest, shutil, sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Dialog57(unittest.TestCase):
    @unittest.skipUnless(sys.platform.startswith('linux') and shutil.which('clang'),'clang required for host shell test')
    def test_drive_dialogs(self):
        with tempfile.TemporaryDirectory() as d:
            exe=pathlib.Path(d)/'dialog57'
            subprocess.run(['clang','-Wall','-Wextra','-Werror','-no-pie','-DREDE_SHELL54','-DREDE_TEXTUI_MODULE',str(ROOT/'src/tests/dialog57_host.c'),str(ROOT/'src/userland/tvision/tvision.c'),str(ROOT/'src/userland/shell32/fsproxy.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
