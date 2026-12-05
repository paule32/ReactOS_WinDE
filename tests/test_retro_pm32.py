"""Protected-mode contract and executable snapshot-predicate tests.

The host cannot read CR0 or execute the guest's GDT transition in user mode.
The real privileged snapshot is tested by test_boot.py in QEMU.
"""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

from pathlib import Path
import platform
import re
import shutil
import subprocess
import tempfile
import unittest
from tests.test_resize_cursor import gas

ROOT = Path(__file__).resolve().parents[1]
ASM = (ROOT/'src/kernel/wm/retro_pm32.asm').read_text()


class RetroPM32(unittest.TestCase):
    def test_guest_wiring(self):
        loader = (ROOT/'src/loader.asm').read_text()
        for entry in ('c64_mode:', 'amiga_mode:'):
            self.assertIn(entry, loader)
        self.assertRegex(loader, r'lgdt \[gdtr\]\s+mov eax,cr0\s+or eax,1\s+mov cr0,eax\s+jmp 0x08:protected')
        self.assertIn('bits 32\nprotected:', loader)
        self.assertIn('jmp 0x08:KERNEL', loader.split('bits 32\nprotected:',1)[1])
        self.assertIn('dq 0,0x00cf9a000000ffff,0x00cf92000000ffff', loader)
        kernel = (ROOT/'src/kernel/kernel.asm').read_text()
        self.assertLess(kernel.index('call vmm_init'), kernel.index('.gfx_c64:'))
        self.assertIn('.gfx_c64:\n call retro_pm32_start\n jc fatal', kernel)
        self.assertIn('.gfx_amiga:\n call retro_pm32_start\n jc fatal', kernel)
        self.assertIn('%include "retro_pm32.asm"', kernel)
        self.assertIn('mov eax,cr0', ASM)
        self.assertIn('lar ecx,eax\n jnz .bad', ASM)
        self.assertIn('lar ebx,eax\n jnz .bad', ASM)
        self.assertIn('pushfd\n pop edx', ASM)
        self.assertIn('call retro_pm32_validate\n jc .bad', ASM)
        self.assertIn('mov ax,ss', ASM)
        self.assertIn('mov ax,ds', ASM)
        self.assertIn('mov ax,es', ASM)
        self.assertIn('mov ax,cs', ASM)
        self.assertIn('C64 PM32 PAGING OK', (ROOT/'test_boot.py').read_text())
        self.assertIn('AMIGA PM32 PAGING OK', (ROOT/'test_boot.py').read_text())
        self.assertIn('-m32', (ROOT/'tools/build_native.py').read_text())

    @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'), 'Linux x86-64 GNU tools required')
    def test_snapshot_predicate_instructions(self):
        code = gas(ASM.split('retro_pm32_check:',1)[0])
        # Execute exact integer validation instructions with synthetic register
        # snapshots. Test both outcomes and ignored accessed/granularity bits.
        valid = (0x80000001,0x202,0x00cf9a00,0x00cf9200)
        cases = [(valid,0), ((0x80010033,0x246,0x00c09b00,0x00c09300),0)]
        for index, value in [(0,0),(0,1),(0,0x80000000),(1,0x20202),
                            (2,0x008f9a00),(2,0x00ef9a00),(2,0x00cf7a00),
                            (2,0x00cf1a00),(2,0x00cf9200),(2,0x00cfba00),
                            (3,0x008f9200),(3,0x00cf9000),(3,0x00cf9600),
                            (3,0x00cf9a00),(3,0x00cfb200),(3,0x00cf1200)]:
            v=list(valid); v[index]=value; cases.append((v,1))
        source='.intel_syntax noprefix\n.code64\n.text\n.global _start\n'+code+'\n_start:\n'
        for n,(values,expected) in enumerate(cases,1):
            source+=''.join(f'mov {reg},{v}\n' for reg,v in zip(('eax','edx','ecx','ebx'),values))
            source+=f'call retro_pm32_validate\nsetc al\ncmp al,{expected}\nje case_{n}\nmov edi,{n}\njmp exit\ncase_{n}:\n'
        source+='xor edi,edi\nexit:\nmov eax,60\nsyscall\n'
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp); (p/'test.S').write_text(source)
            subprocess.run(['as','--64',str(p/'test.S'),'-o',str(p/'test.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'test.o'),'-o',str(p/'test')],check=True)
            r=subprocess.run([str(p/'test')],timeout=5)
            self.assertEqual(r.returncode,0,f'CPU snapshot case {r.returncode}')

if __name__=='__main__': unittest.main()
