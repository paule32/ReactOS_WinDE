"""Exercise the actual Stage 154 x86 task-switch and mouse-capture paths.

The host harness uses GNU as/ld to run the selected NASM routines in a
32-bit Linux process. It does not claim to emulate BIOS, IRQs or VESA.
"""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import re
import shutil
import subprocess
import tempfile
import unittest
from test_resize_cursor import gas, stage30
from test_compositor import constants

ROOT=Path(__file__).resolve().parents[1]
WM=ROOT/'src/kernel/wm'

def section(s, start, end):
    return s[s.index(start):s.index(end)]

@unittest.skipUnless(platform.system()=='Linux' and platform.machine() in ('x86_64','i686','i386') and shutil.which('as') and shutil.which('ld'), 'Linux x86 GNU assembler/linker required')
class Desktop154(unittest.TestCase):
    def test_real_state_and_pixels(self):
        ts=(WM/'taskswitch154.asm').read_text()
        dlg=(WM/'dialog.asm').read_text()
        wnd=(WM/'window.asm').read_text()
        sh=(WM/'shell28.asm').read_text()
        z=(WM/'shell30.asm').read_text()
        gfx=(ROOT/'src/drivers/video/gfx.asm').read_text()
        comp=(WM/'compositor.asm').read_text()
        frame=(WM/'frame30.asm').read_text()
        menu=(WM/'menubar30.asm').read_text()
        code='\n'.join([
            ts.split('wm_switch_active154 db',1)[0],
            stage30(section(dlg,'DL_SIZE equ','; Draw controls only')),
            stage30(section(dlg,'dlg_draw_control:','align 4\ndlg_template:')),
            dlg[dlg.index('dlg_button_event154:'):dlg.index('dlg_button_state154 db')],
            stage30(section(wnd,'WM_X equ','; EAX=x EBX=y ECX=w EDX=h ESI=trusted title')),
            stage30(section(wnd,'wm_hit:','%if STAGE >= 30\nwm_windows times')),
            stage30(section(sh,'sh_visible:','; Minimize focused window')),
            re.sub(r'%ifdef SHELL54\n.*?%endif\n','',section(z,'wm_raise:','wm_pick_focus:'),flags=re.S),
            section(comp,'wm_bevel:','; EAX surface base'),
            section(gfx,'gfx_setpixel:','; EAX=x EBX=y ECX=w ESI=h EBP=packed RGB565 source.'),
            section(frame,'wm_caption_outline154:','wm_maximized dd'),
            section(menu,'wm_menu_ink154:','app_menu_owner dd'),
        ])
        code=re.sub(r'\bmov (esi|edi),(wm_icon_c|dlg_template|dlg_unchecked|dlg_checked_text)\b',r'mov \1,OFFSET FLAT:\2',code)
        equ={'SH_BAR':566,**{k:v for k,v in constants().items() if k.startswith('WIN95_')}}
        prefix='.intel_syntax noprefix\n.code32\n'+''.join(f'.equ {k},{v}\n' for k,v in equ.items())+'.text\n'
        translated=gas(code).splitlines()
        source=prefix+'\n'.join([v for v in translated if v.startswith('.equ ')]+[v for v in translated if not v.startswith('.equ ')])+'\n'+(ROOT/'src/tests/desktop154_host.S').read_text()
        with tempfile.TemporaryDirectory() as td:
            p=Path(td);(p/'test.S').write_text(source)
            subprocess.run(['as','--32',str(p/'test.S'),'-o',str(p/'test.o')],check=True)
            subprocess.run(['ld','-m','elf_i386',str(p/'test.o'),'-o',str(p/'test')],check=True)
            try:r=subprocess.run([str(p/'test')],timeout=5)
            except OSError as e:
                if platform.machine()!='x86_64':self.skipTest(f'32-bit ELF execution unavailable: {e}')
                # Native x86-64 bridge: same low-address 32-bit operands. Stack
                # locals in gfx_line stay 32-bit; saved registers are 8 bytes.
                source=source.replace('.code32','.code64')
                source=source.replace('mov [esp+28],eax\n popad','mov [esp+48],eax\n popad')
                source=source.replace('mov eax,[esp+4]\nmov ebx,[esp]','mov eax,[esp+8]\nmov ebx,[esp]')
                # gas() strips indentation: saved return EAX in dlg_hit only.
                source=source.replace('mov [esp+28],eax\npopad','mov [esp+48],eax\npopad')
                regs=('rax','rcx','rdx','rbx','rbp','rsi','rdi')
                source=re.sub(r'\bpushad\b','\n'.join('push '+r for r in regs),source)
                source=re.sub(r'\bpopad\b','\n'.join('pop '+r for r in reversed(regs)),source)
                source=re.sub(r'\b(push|pop) e(ax|bx|cx|dx|si|di|bp)\b',r'\1 r\2',source)
                source=re.sub(r'\besp\b','rsp',source)
                source=source.replace('mov eax,1\n int 0x80','mov edi,ebx\n mov eax,60\n syscall')
                (p/'test.S').write_text(source)
                subprocess.run(['as','--64',str(p/'test.S'),'-o',str(p/'test.o')],check=True)
                subprocess.run(['ld','-m','elf_x86_64',str(p/'test.o'),'-o',str(p/'test')],check=True)
                r=subprocess.run([str(p/'test')],timeout=5)
            self.assertEqual(r.returncode,0,f'host case {r.returncode}')

    def test_integration_contract(self):
        desktop=(WM/'desktop.asm').read_text()
        idle=(ROOT/'src/drivers/input/inputtest.asm').read_text()
        self.assertLess(idle.index('call wm_switch_key154'),idle.index('call wm_menu_key'))
        self.assertLess(idle.index('call wm_switch_key154'),idle.index('call console_key'))
        self.assertLess(desktop.index('call sh_paint'),desktop.index('call wm_switch_draw154'))
        self.assertLess(desktop.index('call wm_switch_mouse154'),desktop.index('call console_wheel153'))
        self.assertLess(desktop.index('call dlg_button_event154'),desktop.index('call console_wheel153'))
        self.assertIn('APP_MENU_TAB equ 38',(WM/'menubar30.asm').read_text())
        self.assertIn('cmp byte [wm_switch_active154],0',(WM/'consolepaint152.asm').read_text())
        self.assertIn('%include "taskswitch154.asm"',(ROOT/'src/kernel/kernel.asm').read_text())

if __name__=='__main__':unittest.main()
