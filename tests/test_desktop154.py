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
    @unittest.skipUnless(platform.machine() == 'x86_64' and shutil.which('nasm'),
                         'x86-64 NASM host required for mouse dispatch')
    def test_right_click_promotes_the_window_before_client_damage(self):
        window = (WM/'window.asm').read_text()
        shell = (WM/'shell30.asm').read_text()
        panel = (WM/'panel159.asm').read_text()
        source = '\n'.join([
            'bits 64\n%define STAGE 30\n%define SHELL54 1\nsection .text',
            section(window, 'WM_X equ', '; EAX=x EBX=y ECX=w EDX=h ESI=trusted title'),
            section(window, 'wm_hit:', '%if STAGE >= 30\nwm_windows times'),
            section((WM/'shell28.asm').read_text(), 'sh_visible:', '; Activate/restore'),
            section(shell, 'wm_raise:', 'wm_pick_focus:'),
            section(shell, 'wm_click_reset:', 'wm_click_motion:'),
            section(panel, 'PN_MODE equ', 'DISPLAY_KIND359 equ'),
            section((WM/'mdi240.asm').read_text(), 'mdi_right241:', 'mdi_right_state241 dd'),
            section((WM/'mdi242.asm').read_text(), 'mdi_changed242:', '; Borrow the existing drag'),
            '''
global _start
%macro press_at 2
 mov dword [mdi_right_state241],0
 mov byte [comp_dirty],0
 mov dword [gfx_cursor_x],%1
 mov dword [gfx_cursor_y],%2
 call mdi_right241
%endmacro
_start:
 mov edi,event
 mov esi,1
 ; Hosted window 4 is partly covered by foreground window 5.
 press_at 90,150
 jnc fail
 cmp byte [wm_zorder+WM_MAX155-1],4
 jne fail
 cmp byte [comp_dirty],1
 jne fail
 call mdi_right241      ; a held button must not send a second right-click
 jc fail
 cmp dword [calls],1
 jne fail

 inc esi
 press_at 90,150        ; same window still uses the client dirty rectangle
 jnc fail
 cmp byte [comp_dirty],14
 jne fail
 cmp dword [mdi_owner242],4
 jne fail

 inc esi
 mov dword [reply+PN_SELECTED],0
 press_at 530,150       ; Registry 6 returns no changed client pixels
 jnc fail
 cmp byte [wm_zorder+WM_MAX155-1],6
 jne fail
 cmp byte [comp_dirty],1
 jne fail

 inc esi
 mov dword [save_owner362],4
 press_at 90,150        ; a modal dialog blocks its owner
 jc fail
 cmp dword [wm_focus],6
 jne fail
 cmp byte [comp_dirty],0
 jne fail
 cmp dword [calls],3
 jne fail

 inc esi
 press_at 370,150       ; native console still gets the original event
 jc fail
 cmp dword [wm_focus],3
 jne fail
 cmp byte [comp_dirty],1
 jne fail
 cmp dword [calls],3
 jne fail
 xor esi,esi
fail:
 mov edi,esi
 mov eax,60
 syscall

btn_focus_change167: ret
mdi_focus_leave359: ret
panel_call159:
 cmp ebp,[wm_focus]
 jne fail
 cmp eax,2
 jne fail
 cmp edx,-1
 jne fail
 inc dword [calls]
 mov eax,reply
 ret
panel_changed159: jmp mdi_changed242

section .data
wm_windows: times 2*WM_SIZE db 0
 dd 350,80,170,170,0,1, 60,60,220,180,0,1
 dd 130,120,180,150,0,1, 520,80,160,165,0,1
 times (WM_MAX155-6)*WM_SIZE db 0
wm_zorder: db 1,2,3,4,6
 times WM_MAX155-6 db 0
 db 5
wm_focus dd 5
sm_window_kind155 db 0,0,0,23,6,5
 times WM_MAX155-6 db 0
event dd 2,0,0,2
reply: times PN_AVAILABLE db 0
 dd 0x00180004
 times PN_SELECTED-PN_AVAILABLE-4 db 0
 dd 0x0020000c
comp_work_h352 dd 566
calls dd 0
comp_dirty db 0
sh_menu db 0
console_menu db 0
section .bss
wm_button resd 1
wm_click_target resd 1
sh_hidden resd 4
save_owner362 resd 1
save_child362 resd 1
app_menu_owner resd 1
wm_system_menu resd 1
gfx_cursor_x resd 1
gfx_cursor_y resd 1
mdi_right_state241 resd 1
mdi_owner242 resd 1
mdi_l242 resd 1
mdi_t242 resd 1
mdi_r242 resd 1
mdi_b242 resd 1
mdi_limit242 resb WM_MAX155
mdi_work242 resb WM_MAX155
comp_valid resb WM_MAX155
'''])
        # These routines use no implicit saved-register stack offsets.
        registers = ('rax','rcx','rdx','rbx','rbp','rsi','rdi')
        source = source.replace('pushad', '\n'.join('push '+r for r in registers))
        source = source.replace('popad', '\n'.join('pop '+r for r in reversed(registers)))
        source = re.sub(r'\b(push|pop) e(ax|bx|cx|dx|si|di|bp)\b', r'\1 r\2', source)
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)
            (p/'focus.asm').write_text(source)
            subprocess.run(['nasm','-f','elf64',str(p/'focus.asm'),'-o',str(p/'focus.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'focus.o'),'-o',str(p/'focus')],check=True)
            result=subprocess.run([str(p/'focus')],timeout=5)
            self.assertEqual(result.returncode,0,f'right-click host case {result.returncode}')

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
