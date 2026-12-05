"""Stage 123: production UI event dispatch, rendering, restart and FAT32 persistence."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

from pathlib import Path
import shutil, subprocess, tempfile, unittest
from tools.build_help import embed, DEFAULT
ROOT = Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('clang'), 'clang required')
class FTPUI123(unittest.TestCase):
    def test_ui(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d); embed(DEFAULT,path/'help_catalog.inc')
            exe=path/'ftpui123'
            mock=path/'fatmock.o'
            subprocess.run(['clang','-Wall','-Wextra','-Werror','-c','tests/share122_fatmock.c','-o',str(mock)],cwd=ROOT,check=True)
            subprocess.run(['clang','-Wall','-Wextra','-Werror','-no-pie','-DREDE_SHELL54','-DREDE_TEXTUI_MODULE','-I'+d,'tests/ftpui123_host.c',str(mock),'src/userland/tvision/tvision.c','src/userland/shell32/fsproxy.c','src/common/sha25675.c','-o',str(exe)],cwd=ROOT,check=True)
            subprocess.run([str(exe)],cwd=ROOT,check=True)
if __name__=='__main__':unittest.main()
