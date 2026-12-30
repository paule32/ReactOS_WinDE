"""Hidden Stage 30 desktop boot: source checks and x86 RAM-backed scanout test.
Only CLI and PMM/diagnostic services are mocked. No BIOS/QEMU is emulated.
"""
import _repo  # Set up project imports for direct test execution.
import errno
import platform
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path
from test_compositor import constants
from test_resize_cursor import gas, instructions, stage30

ROOT = Path(__file__).resolve().parents[1]
WM = ROOT / 'src/kernel/wm'


class BootVideo30(unittest.TestCase):
    def test_boot_order_and_range(self):
        c = constants()
        self.assertEqual(c['COMP_BOOT_FB'], c['COMP_BASE'] + c['COMP_EXT_BYTES'])
        self.assertEqual(c['COMP_BOOT_FB'] % 4096, 0)
        self.assertEqual(c['COMP_BOOT_END'] - c['COMP_BOOT_FB'], 1048576)
        self.assertLessEqual(800 * 600 * 2, c['COMP_BOOT_END'] - c['COMP_BOOT_FB'])
        self.assertLessEqual(c['COMP_MOVE_BG'] + 0x100000, c['COMP_BOOT_FB'])
        loader = (ROOT / 'src/loader.asm').read_text()
        self.assertIn('%if STAGE >= 30', loader.split('.gfx:', 1)[1].split('.enter:', 1)[0])
        self.assertIn('call boot_clear_graphics', loader.split('.gfx:', 1)[1].split('.enter:', 1)[0])
        gfx = stage30((ROOT / 'src/drivers/video/gfxtest.asm').read_text().split('gfx_init:', 1)[1].split('gfx_test_surface times', 1)[0])
        for name in ('gfx_fillrect', 'gfx_setpixel', 'gfx_cursor_show', 'gfx_textout'):
            self.assertNotIn('call ' + name, gfx)
        kernel = (ROOT / 'src/kernel/kernel.asm').read_text().split('.gfx_checked:', 1)[0]
        order = ['call gfx_init', 'call comp_init', 'call comp_selftest', 'call wm_frame_selftest',
                 'call wm_cursor_selftest', 'call comp_boot_finish', 'mov esi,wm_ready']
        self.assertEqual([kernel.index(x) for x in order], sorted(kernel.index(x) for x in order))
        comp = (WM / 'compositor.asm').read_text()
        boot = (WM / 'bootvideo30.asm').read_text()
        self.assertIn('cmp ebx,[comp_boot_end352]', boot)
        self.assertIn('mov ebx,COMP353_BOOT', boot)
        self.assertIn('call comp_boot_begin', comp.split('comp_init:', 1)[1].split('comp_target:', 1)[0])
        # Fatal/STOP paths remain independent of the redirected compositor target.
        fill = (ROOT / 'src/kernel/kernel.asm').read_text().split('fill_screen:', 1)[1].split('debug_string:', 1)[0]
        self.assertIn('mov edi,[BI+BI_FB]', fill)
        self.assertIn('call fill_screen', (ROOT / 'src/kernel/ke/idt.asm').read_text())

    @unittest.skipUnless(platform.system() == 'Linux' and platform.machine() in ('x86_64', 'i386', 'i686') and shutil.which('as') and shutil.which('ld'), 'requires Linux x86 GNU assembler/linker')
    def test_hidden_then_full_frame_instructions(self):
        prefix = '.intel_syntax noprefix\n.code32\n.equ SH_BAR,566\n.equ WIN95_FACE,0xc618\n.equ WIN95_HIGHLIGHT,0xffff\n.equ SH_MENU,454\n.equ CUR_W,15\n.equ CUR_H,19\n.equ CUR_COLOR,0x9e66\n.equ CON_ROW_H,10\n.equ CON_TEXT_TOP,45\n.equ CON_CLIENT_TOP,43\n.equ CON_SCROLL_W,14\n'
        bi = (ROOT / 'src/include/bootinfo.inc').read_text()
        for name in ('BI_VIDEO', 'BI_FB', 'BI_PITCH', 'BI_WIDTH', 'BI_HEIGHT',
                     'BI_TARGET', 'BI_AMIGA_SPLASH', 'BOOT_TARGET_AMIGA', 'AMIGA_SPLASH_MAGIC'):
            offset = re.search(r'^%define\s+' + name + r'\s+(\S+)', bi, re.M)[1]
            prefix += f'.equ {name},{offset}\n'
        prefix += '.text\n'
        loader = (ROOT / 'src/loader.asm').read_text().split('boot_clear_graphics:', 1)[1].split('%endif', 1)[0]
        gfx = stage30((ROOT / 'src/drivers/video/gfxtest.asm').read_text().split('gfx_init:', 1)[1].split('gfx_test_surface times', 1)[0])
        getpixel = (ROOT / 'src/drivers/video/gfx.asm').read_text().split('gfx_getpixel:', 1)[1].split('; EAX=x EBX=y ECX=width', 1)[0]
        boot = (WM / 'bootvideo30.asm').read_text().split('comp_boot_real_base dd', 1)[0]
        binding = (ROOT / 'src/drivers/video/video_mode258.asm').read_text().split('; EAX descriptor', 1)[0]
        asm = gas(binding + '\nboot_clear_graphics:' + loader + '\ngfx_init:' + gfx + '\ngfx_getpixel:' + getpixel + '\n' + boot)
        # Address syntax differences; the hardware test uses a memory-backed LFB.
        asm = re.sub(r'\bBI\+', 'boot_info+', asm)
        asm = re.sub(r'\bmov esi,(comp_boot_\w+_msg|gfx_vesa_ok|gfx_error)\b', r'lea esi,[\1]', asm)
        asm = re.sub(r'(?<=,)COMP353_BOOT\b', r'OFFSET FLAT:COMP353_BOOT', asm)
        # CLI is privileged; allocation and IRQ exclusion are not host-tested.
        asm = re.sub(r'^cli$', 'nop', asm, flags=re.M)
        previous = (ROOT / 'src/tests/resize_cursor_host.S').read_text().replace('_start:', 'previous_cases:', 1)
        harness = (ROOT / 'src/tests/boot_video30_host.S').read_text()
        source = prefix + instructions() + '\n' + previous + '\n.text\n' + asm + '\n' + harness
        with tempfile.TemporaryDirectory() as temp:
            p = Path(temp)
            def build(code, bits):
                (p/'boot.s').write_text(code)
                subprocess.run(['as','--'+bits,str(p/'boot.s'),'-o',str(p/'boot.o')], check=True)
                subprocess.run(['ld','-m','elf_i386' if bits == '32' else 'elf_x86_64',str(p/'boot.o'),'-o',str(p/'boot')], check=True)
                return subprocess.run([str(p/'boot')], timeout=10)
            try:
                r = build(source, '32')
            except OSError as exc:
                if exc.errno != errno.ENOEXEC or platform.machine() != 'x86_64':
                    raise
                source = source.replace('.code32', '.code64')
                regs = ('rax','rcx','rdx','rbx','rbp','rsi','rdi')
                source = re.sub(r'\bpushad\b','\n'.join('push '+r for r in regs),source)
                source = re.sub(r'\bpopad\b','\n'.join('pop '+r for r in reversed(regs)),source)
                source = re.sub(r'\b(push|pop) e(ax|bx|cx|dx|si|di|bp)\b',r'\1 r\2',source)
                source = re.sub(r'push DWORD PTR (\[[^\n]+\])',r'mov r8d,DWORD PTR \1\npush r8',source)
                source = re.sub(r'pop DWORD PTR (\[[^\n]+\])',r'pop r8\nmov DWORD PTR \1,r8d',source)
                source = source.replace('pushfd','pushfq').replace('popfd','popfq')
                source = source.replace('mov eax,1\n int 0x80','mov edi,ebx\n mov eax,60\n syscall')
                r = build(source, '64')
            self.assertEqual(r.returncode, 0, f'boot video test case {r.returncode} failed')


if __name__ == '__main__':
    unittest.main()
