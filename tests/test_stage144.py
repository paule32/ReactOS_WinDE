"""Stage 144 host tests: real parser, editor/SHELL entry and FAT paging."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import subprocess, tempfile, unittest, shutil
from tools.build_help import embed, DEFAULT
ROOT=Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('clang'),'clang required')
class Stage144(unittest.TestCase):
    def cc(self,*args):
        subprocess.run(['clang','-O2','-Wall','-Wextra','-Werror',*args],cwd=ROOT,check=True)
    def test_pagefile(self):
        with tempfile.TemporaryDirectory() as d:
            p=str(Path(d)/'vm');self.cc('-DREDE_DOS_HOST','-ffunction-sections','-fdata-sections','src/tests/vm144_host.c','src/kernel/userland/platform.c','src/kernel/userland/process_runtime.c','src/kernel/userland/boot/pagefile.c','src/native/fat32.c','-Wl,--gc-sections','-o',p);subprocess.run([p],check=True)
    def _editor_run(self,host,variants,preprocess=False):
        with tempfile.TemporaryDirectory() as d:
            out=Path(d);embed(DEFAULT,out/'help_catalog.inc')
            cc=['-Wno-unused-function','-Wno-unused-variable','-Wno-unused-parameter','-fno-pie','-I'+d]
            defs=['-DREDE_SHELL54=1','-DREDE_NETWORK70=1','-DREDE_TEXTUI_MODULE=1','-DREDE_EMBEDDED_HELP=1']
            obj=str(out/'edit.o');rename=['-D'+sym+'=edit_a_'+sym for sym in ['textui_init','textui_event','textui_present']]
            self.cc(*cc,*defs,'-Dgui_entry=edit_a_entry',*rename,'-c','src/userland/edit/main.c','-o',obj)
            db=str(out/'dbasec.o');self.cc(*cc,*(['-DREDE_PP218=1'] if preprocess else []),'-Dgui_entry=dbasec_entry','-c','src/userland/dbasec/main.c','-o',db)
            mock=str(out/'mock.o');self.cc(*cc,'-c','tests/share122_fatmock.c','-o',mock)
            p=str(out/'run');self.cc(*cc,'-DREDE_SHELL54=1','-DREDE_TEXTUI_MODULE=1','-no-pie',host,obj,db,mock,'src/userland/dbasec/parser.c',*(['src/userland/dbasec/preproc218.c'] if preprocess else []),'src/userland/tvision/tvision.c','src/userland/shell32/fsproxy.c','src/common/sha25675.c','-o',p)
            for args in variants:subprocess.run([p,*args],check=True)
    def test_editor_run(self):
        self._editor_run('src/tests/dbasec144_host.c',[[],['error'],['load-error']])
    def test_log145(self):
        self._editor_run('src/tests/dbasec145_host.c',[[]])
    def test_twindow146(self):
        self._editor_run('src/tests/dbasec146_host.c',[[]])
    def test_task_switch147(self):
        self._editor_run('src/tests/dbasec147_host.c',[[]])
    def test_parser148(self):
        self._editor_run('src/tests/dbasec148_host.c',[[]])
    def test_modal149(self):
        self._editor_run('src/tests/dbasec149_host.c',[[]])
    def test_exceptions150(self):
        self._editor_run('src/tests/dbasec150_host.c',[[]])
    def test_oop151(self):
        self._editor_run('src/tests/dbasec151_host.c',[[]])
if __name__=='__main__':unittest.main()
