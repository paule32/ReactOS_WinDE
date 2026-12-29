"""Stage 140: production text UI + real FAT32, with isolated host child states."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import subprocess, tempfile, unittest, shutil
from tools.build_help import embed, DEFAULT
ROOT=Path(__file__).resolve().parents[1]
CC=shutil.which('clang') or shutil.which('gcc')
@unittest.skipUnless(CC,'clang or gcc required')
class Search140(unittest.TestCase):
    def test_shell_and_children(self):
        with tempfile.TemporaryDirectory() as d:
            out=Path(d); embed(DEFAULT,out/'help_catalog.inc')
            cc=[CC,'-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-Wno-unused-parameter','-Wno-misleading-indentation','-fno-pie','-I'+d]
            defs=['-DREDE_SHELL54=1','-DREDE_NETWORK70=1','-DREDE_TEXTUI_MODULE=1','-DREDE_EMBEDDED_HELP=1','-DREDE_GUI_CHILD=1']
            objs=[]
            for name,role in [('table_a',6),('table_b',6),('console',7),('console_b',7),('designer',5)]:
                obj=out/(name+'.o'); objs.append(str(obj))
                rename=['-D'+sym+'='+name+'_'+sym for sym in ['textui_init','textui_event','textui_present']]
                subprocess.run([*cc,*defs,'-DGUI_ROLE='+str(role),'-Dgui_entry='+name+'_entry',*rename,'-c','src/native/textui/textui.c','-o',str(obj)],cwd=ROOT,check=True)
            mock=out/'mock.o';subprocess.run([*cc,'-c','tests/share122_fatmock.c','-o',str(mock)],cwd=ROOT,check=True)
            exe=out/'test';subprocess.run([*cc,'-DREDE_SHELL54=1','-DREDE_TEXTUI_MODULE=1','-no-pie','src/tests/search140_host.c',*objs,str(mock),'src/userland/tvision/tvision.c','src/userland/shell32/fsproxy.c','src/common/sha25675.c','-o',str(exe)],cwd=ROOT,check=True)
            subprocess.run([str(exe)],cwd=ROOT,check=True)
if __name__=='__main__':unittest.main()
