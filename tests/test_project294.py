"""Revisioned component deltas: real VM replies replayed by the MDI client."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]

@unittest.skipUnless(platform.system()=='Linux' and shutil.which('gcc'),'Linux host fixture')
class Project294(unittest.TestCase):
    def test_delta(self):
        with tempfile.TemporaryDirectory() as work:
            work=Path(work)
            with (work/'DELTA.WFM').open('w',encoding='ascii') as f:
                f.write('f=NEW F1()\nf.ReadModal()\nf.Free()\nCLASS F1 OF FORM\n')
                for i in range(1,8193):
                    f.write(f'THIS.C{i}=NEW PUSHBUTTON(THIS,"C{i}")\n')
                    if i<=3: f.write(f'WITH(THIS.C{i})\nOnClick=class::Click{i}\nENDWITH\n')
                f.write('PROCEDURE Click1(Sender)\nTHIS.C8192.Text="last changed"\nRETURN\n')
                f.write('PROCEDURE Click2(Sender)\n')
                for i in range(100,133):f.write(f'THIS.C{i}.Text="batch"\n')
                f.write('RETURN\nPROCEDURE Click3(Sender)\nRETURN\nENDCLASS\n')
            flags=['gcc','-O2','-no-pie','-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-misleading-indentation']
            for name in ('delta294_vm','delta294_mdi'):
                args=['-DREDE_DBASEW262','src/userland/dbasec/parser.c','src/userland/dbasec/preproc218.c'] if name.endswith('_vm') else []
                exe=work/name
                subprocess.run([*flags,f'src/tests/{name}_host.c',*args,'-o',exe],cwd=ROOT,check=True)
                subprocess.run([exe],cwd=work,check=True,timeout=90)

if __name__=='__main__':unittest.main()
