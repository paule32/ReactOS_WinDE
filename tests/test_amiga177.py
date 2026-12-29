"""Stage 177: real FAT32/OFS application and Workbench event integration."""
import _repo  # Set up project imports for direct test execution.
import pathlib, shutil, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('gcc'),'requires GCC')
class Amiga177(unittest.TestCase):
    def test_workbench_filesystem_operations(self):
        with tempfile.TemporaryDirectory() as d:
            exe=pathlib.Path(d)/'amiga177';k=ROOT/'src/kernel/userland';a=ROOT/'src/userland/amiga'
            subprocess.run(['gcc','-DREDE_DOS_HOST','-O2','-Wall','-Wextra','-Werror',str(ROOT/'src/tests/amiga177_host.c'),*map(str,sorted(k.glob('*.c'))),str(ROOT/'src/native/fat32.c'),*map(str,[a/'adf.c',a/'tools.c',a/'shell.c',a/'wdm.c']),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=120)
