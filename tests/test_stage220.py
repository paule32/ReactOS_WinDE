"""Stage 220: execute the real VBE query instructions with a simulated BIOS.
The BIOS and segment accesses are mocked; this does not execute a guest.
"""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import re
import shutil
import subprocess
import tempfile
import unittest
from boot_layout import KERNEL_BASE_30, kernel_bytes, kernel_disk_bytes

ROOT = Path(__file__).resolve().parents[1]

class Stage220(unittest.TestCase):
    def test_reported_budget(self):
        base = KERNEL_BASE_30 + (256 * 1024 - 132368)
        self.assertEqual(base, 0x11faf0)
        self.assertGreaterEqual(KERNEL_BASE_30 + kernel_bytes(30) - base, 133973)
        self.assertLessEqual(KERNEL_BASE_30 + kernel_bytes(30), 0x180000)
        self.assertEqual(kernel_disk_bytes(30), 208 * 1024)
        self.assertEqual(kernel_bytes(30), 448 * 1024)

    @unittest.skipUnless(platform.system() == 'Linux' and platform.machine() == 'x86_64' and shutil.which('gcc'), 'Linux x86-64 GCC required')
    def test_early_bios_query(self):
        loader = (ROOT / 'src/loader.asm').read_text()
        self.assertLess(loader.index('call query_graphics220'), loader.index('call load_kernel'))
        routine = loader.split('query_graphics220:', 1)[1].split('text_gui_fb219 dd', 1)[0]
        regs = ('rax', 'rbx', 'rcx', 'rdx', 'rsi', 'rdi', 'rbp')
        lines = ['.intel_syntax noprefix', '.text', '.global query_graphics220', 'query_graphics220:']
        for raw in routine.splitlines():
            line = raw.split(';', 1)[0].strip()
            if not line or line in ('push ds', 'pop ds', 'push es', 'pop es'):
                continue
            if line == 'pushad':
                lines += ['push ' + r for r in regs]
            elif line == 'popad':
                lines += ['pop ' + r for r in reversed(regs)]
            elif line == 'mov di,modeinfo':
                lines += ['lea rdi,[rip+modeinfo]']
            elif line == 'int 0x10':
                lines += ['cmp ax,0x4f01', 'jne bad_bios_call', 'cmp cx,0x114', 'jne bad_bios_call', 'mov ax,word ptr [bios_status]']
            else:
                lines.append(re.sub(r'\b(byte|word|dword) \[', r'\1 ptr [', line))
        lines += ['bad_bios_call: ud2', '.section .note.GNU-stack,"",@progbits']
        c = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
unsigned char modeinfo[256], boot_graphics220;
uint32_t text_gui_fb219;
uint16_t bios_status;
extern void query_graphics220(void);
static void word(unsigned n,uint16_t v){memcpy(modeinfo+n,&v,2);}
static void dword(unsigned n,uint32_t v){memcpy(modeinfo+n,&v,4);}
static void valid(void){
    memset(modeinfo,0,sizeof modeinfo);bios_status=0x004f;
    word(0,0x91);word(16,1600);word(18,800);word(20,600);
    modeinfo[25]=16;modeinfo[27]=6;dword(31,0x05060b05);word(35,5);
    dword(40,0xe0000000u);
}
static void check(unsigned boot,uint32_t live){
    boot_graphics220=99;text_gui_fb219=0x11111111;
    query_graphics220();assert(boot_graphics220==boot&&text_gui_fb219==live);
}
int main(void){
    valid();bios_status=0x014f;check(0,0);
    valid();check(1,0xe0000000u);
    valid();word(16,1664);check(1,0);
    valid();dword(40,0x200000u);check(1,0);
    valid();word(0,0x11);check(0,0);
    valid();word(18,640);check(0,0);
    valid();modeinfo[25]=8;check(0,0);
    valid();modeinfo[33]=5;check(0,0);
    valid();word(16,1598);check(0,0);
    valid();dword(40,0xfffff000u);check(0,0);
    valid();dword(40,0xe0000001u);check(1,0);
    puts("Stage220: early BIOS capability query: 11 cases OK");return 0;
}
'''
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            (p / 'query.S').write_text('\n'.join(lines) + '\n')
            (p / 'query.c').write_text(c)
            subprocess.run(['gcc', '-Wall', '-Wextra', '-Werror', '-no-pie', str(p / 'query.S'), str(p / 'query.c'), '-o', str(p / 'test')], check=True)
            subprocess.run([str(p / 'test')], check=True)

if __name__ == '__main__':
    unittest.main()
