"""Large GUI WFM/WFO and paged MDI tests (no QEMU needed)."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]

@unittest.skipUnless(platform.system()=='Linux' and shutil.which('gcc'),'Linux host fixture')
class Project293(unittest.TestCase):
    def test_large_form(self):
        with tempfile.TemporaryDirectory() as work:
            work=Path(work)
            with (work/'MASS.WFM').open('w',encoding='ascii') as f:
                f.write('f=NEW MassForm()\nf.ReadModal()\nf.Free()\nCLASS MassForm OF FORM\nWITH (THIS)\nWidth=16000\nHeight=16000\nENDWITH\n')
                for i in range(1,8193):
                    f.write(f'THIS.C{i}=NEW PUSHBUTTON(THIS,"C{i}")\nWITH (THIS.C{i})\nLeft={((i-1)%128)*120}\nTop={((i-1)//128)*40}\nWidth=106\nHeight=26\nOnClick=class::Click{i}\nENDWITH\n')
                for i in range(1,8193):
                    f.write(f'PROCEDURE Click{i}(Sender)\n? {i}\nRETURN\n')
                f.write('ENDCLASS\n')
            flags=['gcc','-O2','-no-pie','-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-misleading-indentation']
            for name in ('designer293','runtime293','pages293'):
                args=[] if name=='designer293' else ['-DREDE_DBASEW262','src/userland/dbasec/parser.c','src/userland/dbasec/preproc218.c']
                if name=='runtime293':args+=['-DREDE_BC267']
                exe=work/name
                subprocess.run([*flags,f'src/tests/{name}_host.c',*args,'-o',exe],cwd=ROOT,check=True)
                subprocess.run([exe],cwd=work,check=True,timeout=90)

if __name__=='__main__':unittest.main()
