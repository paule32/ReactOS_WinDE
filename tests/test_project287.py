"""Project 287: resident protected-mode INT21h and catalog launch policy."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest
ROOT=Path(__file__).resolve().parents[1]

class Project287(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'),'GCC required')
    def test_real_dos_dispatch(self):
        k=ROOT/'src/kernel/userland'
        with tempfile.TemporaryDirectory() as work:
            exe=Path(work)/'dos21'
            subprocess.run(['gcc','-O2','-Wall','-Wextra','-Werror',
                str(ROOT/'src/tests/dos21_287_host.c'),
                *(str(f) for f in sorted(k.glob('*.c'))),
                str(ROOT/'src/native/fat32.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)

    @unittest.skipUnless(shutil.which('clang'),'Clang required')
    def test_ia32_gate_assembly(self):
        with tempfile.TemporaryDirectory() as work:
            obj=Path(work)/'context.o'
            subprocess.run(['clang','--target=i686-unknown-none-elf','-c',
                str(ROOT/'src/kernel/userland/context.S'),'-o',str(obj)],check=True)
            self.assertIn(b'ul_cpu_dos21_287',obj.read_bytes())

    def test_pic_vectors_are_reserved(self):
        pic=(ROOT/'src/hal/pic8259.asm').read_text()
        idt=(ROOT/'src/kernel/ke/idt.asm').read_text()
        self.assertIn('%ifdef SHELL54\n ; Reserve 20h..2Fh',pic)
        self.assertIn('mov al,0x30',pic);self.assertIn('mov al,0x38',pic)
        self.assertIn('times 16 dd isr_unexpected ; 20h..2Fh',idt)
        self.assertIn('times 192 dd isr_unexpected',idt)

if __name__=='__main__':unittest.main()
