"""Project 288: protected-mode DOS services, standalone PE fixtures and ISR gates."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest
from tools.build_shell54 import build_dos21_288, DOS21_APPS288
from tools.source_manifest import supervisor_sources, shell_sources
ROOT=Path(__file__).resolve().parents[1]

class Project288(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'),'GCC required')
    def test_real_dispatch(self):
        k=ROOT/'src/kernel/userland'
        with tempfile.TemporaryDirectory() as work:
            work=Path(work); exe=work/'dos21_host'
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror',
                str(ROOT/'src/tests/dos21_288_host.c'),*(str(f) for f in sorted(k.glob('*.c'))),
                str(ROOT/'src/native/fat32.c'),'-o',str(exe)],check=True)
            fixtures=[]
            if shutil.which('clang') and shutil.which('lld-link'):
                build_dos21_288(work,['clang'],['lld-link'])
                fixtures=[str(work/name) for name in DOS21_APPS288]
            subprocess.run([str(exe),*fixtures],check=True)

    @unittest.skipUnless(shutil.which('clang'),'Clang required')
    def test_vector_stubs(self):
        with tempfile.TemporaryDirectory() as work:
            obj=Path(work)/'context.o'
            subprocess.run(['clang','--target=i686-unknown-none-elf','-c',str(ROOT/'src/kernel/userland/context.S'),'-o',str(obj)],check=True)
            for i in range(8):self.assertIn(f'ul_cpu_dosvec288_{i}'.encode(),obj.read_bytes())

    def test_manifests(self):
        self.assertIn(ROOT/'src/kernel/userland/dos21_288.c',supervisor_sources(ROOT,True))
        self.assertIn(ROOT/'src/userland/dos21/demo288.S',shell_sources(ROOT))
        import json
        inventory=json.loads((ROOT/'manifests/inventory.json').read_text())['sources']
        for p in ('src/kernel/userland/dos21_288.c','src/kernel/userland/dos21_288.h',
                  'src/kernel/userland/boot/dos21_boot288.inc','src/common/dos21_288.h',
                  'src/userland/dos21/demo288.S','src/tests/dos21_288_host.c','tests/test_project288.py'):
            self.assertIn(p,inventory)

if __name__=='__main__':unittest.main()
