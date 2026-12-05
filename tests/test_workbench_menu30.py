"""Exercise the new 32-bit instruction paths using the existing GNU x86 host
bridge. BIOS, PIT interrupts, PMM and VESA are not emulated. Graphics primitives
write a guarded RAM surface; command targets are instrumented. The guest QEMU
smoke tests separately check the real PNG/Workbench and F10 markers.
"""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

from pathlib import Path
import errno
import json
import platform
import re
import shutil
import subprocess
import tempfile
import unittest
from tests.test_resize_cursor import gas
from tests.test_compositor import constants

ROOT=Path(__file__).resolve().parents[1]
WM=ROOT/'src/kernel/wm'
MENU=(WM/'menubar30.asm').read_text()
WB=(WM/'workbench30.asm').read_text()


def data_gas(text):
    out=[]
    for raw in text.splitlines():
        line=raw.split(';',1)[0].strip()
        if not line: continue
        m=re.fullmatch(r"(\w+) db '([^']*)'(?:,([0-9,]+))?",line)
        if m:
            out.append(m[1]+': .ascii '+json.dumps(m[2]))
            if m[3]: out.append('.byte '+m[3])
            continue
        m=re.fullmatch(r"(\w+) times (.+) dw (.+)",line)
        if m:
            out.append(f"{m[1]}: .fill {m[2]},2,{m[3]}")
            continue
        elif line.startswith('dd '): out.append('.long '+line[3:])
        else: out.append(gas(line))
    return '\n'.join(out)


def code_gas(text):
    # Explicit address immediates for GNU Intel syntax.
    text=re.sub(r'\bmov (esi|edi|ebp),(app_menu_open_msg|wb_rects|wb_labels|wb_ok|wb_error|wb_cursor_saved)\b',r'lea \1,[\2]',text)
    text=re.sub(r'\bcmp edi,(wb_rects_end|wb_labels_end)\b',r'cmp edi,OFFSET FLAT:\1',text)
    return gas(text)


class WorkbenchMenu(unittest.TestCase):
    def test_integration_contract(self):
        k=(ROOT/'src/kernel/kernel.asm').read_text()
        amiga=k.split('.gfx_amiga:',1)[1].split('.gfx_checked:',1)[0]
        order=['call boot_png_amiga','call boot_draw_amiga','call wb_wait_splash','call boot_workbench','mov byte [gfx_active],0']
        self.assertEqual([amiga.index(x) for x in order],sorted(amiga.index(x) for x in order))
        self.assertIn('WB_SPLASH_TICKS equ 300',WB)
        self.assertIn('sti\n.wait:\n hlt',WB)
        self.assertIn('call gfx_bitblt',WB)
        self.assertLess(WB.index('call wb_draw'),WB.index('call gfx_bitblt'))
        self.assertIn('call free_page',WB)
        self.assertIn('wb_cursor_present:',WB)
        self.assertIn('wb_cursor_visible db 0',WB)
        self.assertEqual(constants()['COMP_BOOT_END']%4096,0)
        desktop=(WM/'desktop.asm').read_text()
        self.assertIn('call wm_menu_bar',desktop)
        self.assertLess(desktop.index('call wm_menu_overlay'),desktop.index('call sh_paint'))
        self.assertLess(desktop.index('call wm_menu_bar_press'),desktop.index('call console_mouse_press'))
        idle=(ROOT/'src/drivers/input/inputtest.asm').read_text()
        self.assertLess(idle.index('call wm_menu_key'),idle.index('call console_key'))
        self.assertIn('cmp dword [BI+BI_TARGET],BOOT_TARGET_AMIGA',idle)
        self.assertIn('call retro_wb_event',idle)
        con=(WM/'console30.asm').read_text()
        self.assertIn('CON_CLIENT_TOP equ 43',con)
        self.assertIn('APP_MENU_Y equ 23',MENU)
        self.assertIn('APP_MENU_H equ 20',MENU)

    @unittest.skipUnless(platform.system()=='Linux' and platform.machine() in ('x86_64','i686','i386') and all(shutil.which(x) for x in ('as','ld')),'Linux x86 GNU tools required')
    def test_actual_menu_and_workbench_instructions(self):
        code, data = MENU.split('app_menu_owner dd',1)
        # Execute the complete Workbench path with simulated PIT and PMM.
        # Only privileged interrupt state, HLT and physical mapping are mocked.
        wb_code,wb_data=WB.split('wb_rects:',1)
        wb_code=wb_code.replace('mov ebx,WB_SURFACE','mov ebx,OFFSET FLAT:WB_SURFACE').replace('cmp ebx,WB_SURFACE','cmp ebx,OFFSET FLAT:WB_SURFACE').replace('cmp ebx,WB_END','cmp ebx,OFFSET FLAT:WB_END').replace('mov dword [gfx_base],WB_SURFACE','mov dword [gfx_base],OFFSET FLAT:WB_SURFACE').replace('mov ebp,WB_SURFACE','mov ebp,OFFSET FLAT:WB_SURFACE')
        wb_code=wb_code.replace('pushfd','nop').replace('popfd','nop').replace('\n cli\n','\n nop\n').replace('\n sti\n','\n nop\n').replace('\n hlt\n','\n call fake_timer_irq\n')
        prefix=''' .intel_syntax noprefix
.code32
.equ WM_X,0
.equ WM_Y,4
.equ WM_W,8
.equ WM_H,12
.equ SH_BAR,566
.equ WIN95_FACE,0xc618
.equ WIN95_SHADOW,0x8410
.equ WIN95_ACTIVE_TITLE,0x0010
.equ WIN95_HIGHLIGHT,0xffff
.equ COMP_BOOT_END,wb_pixels
.text
'''
        # Actual GDI rectangle drawing into RAM, with textout instrumented.
        gfx=(ROOT/'src/drivers/video/gfx.asm').read_text()
        gfx_code=gfx[gfx.index('gfx_setpixel:'):gfx.index('; EAX=x EBX=y ECX=w ESI=h DX=color. Entire outline')]
        gfx_code += gfx[gfx.index('gfx_bitblt:'):gfx.index('; 5x7 uppercase test font')]
        # Include the real packed-source framebuffer transfer.
        harness=(ROOT/'tests/workbench_menu30_host.S').read_text()
        source=prefix+code_gas(code)+'\n'+code_gas(wb_code)+'\n'+gas(gfx_code)+'\n.data\n'+data_gas('app_menu_owner dd'+data)+'\n'+data_gas('wb_rects:'+wb_data)+'\n'+harness
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)
            def run(source,bits):
                (p/'test.S').write_text(source)
                subprocess.run(['as','--'+bits,str(p/'test.S'),'-o',str(p/'test.o')],check=True)
                subprocess.run(['ld','-m','elf_i386' if bits=='32' else 'elf_x86_64',str(p/'test.o'),'-o',str(p/'test')],check=True)
                return subprocess.run([str(p/'test')],timeout=5)
            try: r=run(source,'32')
            except OSError as exc:
                if exc.errno!=errno.ENOEXEC or platform.machine()!='x86_64': raise
                source=source.replace('.code32','.code64')
                regs=('rax','rcx','rdx','rbx','rbp','rsi','rdi')
                source=re.sub(r'\bpushad\b','\n'.join('push '+r for r in regs),source)
                source=re.sub(r'\bpopad\b','\n'.join('pop '+r for r in reversed(regs)),source)
                source=re.sub(r'\b(push|pop) e(ax|bx|cx|dx|si|di|bp)\b',r'\1 r\2',source)
                source=re.sub(r'push DWORD PTR (\[[^\n]+\])',r'mov r8d,DWORD PTR \1\npush r8',source)
                source=re.sub(r'pop DWORD PTR (\[[^\n]+\])',r'pop r8\nmov DWORD PTR \1,r8d',source)
                source=source.replace('mov eax,1\n int 0x80','mov edi,ebx\n mov eax,60\n syscall')
                r=run(source,'64')
            self.assertEqual(r.returncode,0,f'menu/workbench host case {r.returncode}')

if __name__=='__main__': unittest.main()
