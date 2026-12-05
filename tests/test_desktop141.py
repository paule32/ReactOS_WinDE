"""Stage 141: production text UI + real FAT32, with isolated host child states."""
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
class Search140(unittest.TestCase):
    def test_shell_and_children(self):
        with tempfile.TemporaryDirectory() as d:
            out=Path(d); embed(DEFAULT,out/'help_catalog.inc')
            cc=['clang','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-Wno-unused-parameter','-fno-pie','-I'+d]
            defs=['-DREDE_SHELL54=1','-DREDE_NETWORK70=1','-DREDE_TEXTUI_MODULE=1','-DREDE_EMBEDDED_HELP=1','-DREDE_GUI_CHILD=1']
            objs=[]
            for name,role in [('console_a',7),('console_b',7),('edit_a',8),('edit_b',8)]:
                obj=out/(name+'.o'); objs.append(str(obj))
                rename=['-D'+sym+'='+name+'_'+sym for sym in ['textui_init','textui_event','textui_present']]
                subprocess.run([*cc,*defs,'-DGUI_ROLE='+str(role),'-Dgui_entry='+name+'_entry',*rename,'-c','src/native/textui/textui.c','-o',str(obj)],cwd=ROOT,check=True)
            mock=out/'mock.o';subprocess.run([*cc,'-c','tests/share122_fatmock.c','-o',str(mock)],cwd=ROOT,check=True)
            exe=out/'test';subprocess.run([*cc,'-DREDE_SHELL54=1','-DREDE_TEXTUI_MODULE=1','-no-pie','tests/desktop141_host.c',*objs,str(mock),'src/userland/tvision/tvision.c','src/userland/shell32/fsproxy.c','src/common/sha25675.c','-o',str(exe)],cwd=ROOT,check=True)
            subprocess.run([str(exe)],cwd=ROOT,check=True)
if __name__=='__main__':unittest.main()
