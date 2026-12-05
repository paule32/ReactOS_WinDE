"""Stage 143: real gap-buffer and page allocator; actual EDIT entry host test."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

from pathlib import Path
import subprocess, tempfile, unittest, shutil
from tools.build_help import embed, DEFAULT
ROOT=Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('clang'),'clang required')
class Editor143(unittest.TestCase):
    def runcc(self,*args):
        subprocess.run(['clang','-O2','-Wall','-Wextra','-Werror',*args],cwd=ROOT,check=True)
    def test_document(self):
        with tempfile.TemporaryDirectory() as d:
            p=str(Path(d)/'doc');self.runcc('-Wno-unused-function','tests/document143_host.c','-o',p);subprocess.run([p],check=True)
    def test_virtual_pages(self):
        with tempfile.TemporaryDirectory() as d:
            p=str(Path(d)/'vm');self.runcc('-ffunction-sections','-fdata-sections','tests/vm143_host.c','src/kernel/userland/platform.c','src/kernel/userland/process_runtime.c','-Wl,--gc-sections','-o',p);subprocess.run([p],check=True)
    def test_large_editor(self):
        with tempfile.TemporaryDirectory() as d:
            out=Path(d);embed(DEFAULT,out/'help_catalog.inc')
            cc=['-Wno-unused-function','-Wno-unused-variable','-Wno-unused-parameter','-fno-pie','-I'+d]
            defs=['-DREDE_SHELL54=1','-DREDE_NETWORK70=1','-DREDE_TEXTUI_MODULE=1','-DREDE_EMBEDDED_HELP=1']
            objs=[]
            for name in ['edit_a','edit_b']:
                obj=str(out/(name+'.o'));objs.append(obj)
                rename=['-D'+sym+'='+name+'_'+sym for sym in ['textui_init','textui_event','textui_present']]
                self.runcc(*cc,*defs,'-Dgui_entry='+name+'_entry',*rename,'-c','src/userland/edit/main.c','-o',obj)
            mock=str(out/'mock.o');self.runcc(*cc,'-DSECTORS122=16384u','-c','tests/share122_fatmock.c','-o',mock)
            p=str(out/'editor');self.runcc(*cc,'-DREDE_SHELL54=1','-DREDE_TEXTUI_MODULE=1','-no-pie','tests/editor143_host.c',*objs,mock,'src/userland/tvision/tvision.c','src/userland/shell32/fsproxy.c','src/common/sha25675.c','-o',p)
            subprocess.run([p],cwd=ROOT,check=True)
if __name__=='__main__':unittest.main()
