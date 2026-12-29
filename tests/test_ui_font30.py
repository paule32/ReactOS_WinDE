"""Stage 30 Fix 19: test the actual cached mask painter and PS/2 decoder.

GNU x86-64 bridge keeps the 32-bit operands and adapts stack operations;
no BIOS, IRQ or VESA emulation. Real FAT/TTF tests live in test_native_kernel.
"""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import re
import shutil
import subprocess
import tempfile
import unittest
from test_compositor import constants
from test_resize_cursor import gas, stage30

ROOT=Path(__file__).resolve().parents[1]
WM=ROOT/'src/kernel/wm'


def run_x86(code,data,harness):
    code=gas(code)
    regs=('rax','rcx','rdx','rbx','rbp','rsi','rdi')
    code=re.sub(r'\bpushad\b','\n'.join('push '+r for r in regs),code)
    code=re.sub(r'\bpopad\b','\n'.join('pop '+r for r in reversed(regs)),code)
    code=re.sub(r'\b(push|pop) e(ax|bx|cx|dx|si|di|bp)\b',r'\1 r\2',code)
    code=re.sub(r'push DWORD PTR (\[[^\n]+\])',r'mov r8d,DWORD PTR \1\npush r8',code)
    code=re.sub(r'pop DWORD PTR (\[[^\n]+\])',r'pop r8\nmov DWORD PTR \1,r8d',code)
    code=re.sub(r'\besp\b','rsp',code)
    src='.intel_syntax noprefix\n.code64\n.text\n'+code+'\n'+harness+'\n.data\n'+data
    with tempfile.TemporaryDirectory() as d:
        p=Path(d);(p/'test.s').write_text(src)
        subprocess.run(['as','--64',str(p/'test.s'),'-o',str(p/'test.o')],check=True)
        subprocess.run(['ld','-m','elf_x86_64',str(p/'test.o'),'-o',str(p/'test')],check=True)
        return subprocess.run([str(p/'test')],timeout=5).returncode


@unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'Linux x86-64 GNU tools required')
class UIInstructions(unittest.TestCase):
    def test_mask_painter_styles_and_clipping(self):
        ui=(WM/'uifont30.asm').read_text()
        code='UI_STRIDE equ 257\nUI_STYLE equ 95*257\n'+ui[ui.index('ui_title_text:'):ui.index('ui_font_ready db')]
        code=re.sub(r'mov ebp,COMP_UI_ATLAS(.*)',r'mov ebp,OFFSET FLAT:atlas\1',code)
        code=code.replace('mov ebp,COMP_ARIAL221','mov ebp,OFFSET FLAT:arial').replace('cmp ebp,COMP_ARIAL221','cmp ebp,OFFSET FLAT:arial').replace('COMP_ARIAL221','arial')
        code=code.replace('mov esi,ui_fallback_char','mov esi,OFFSET FLAT:ui_fallback_char')
        gfx=(ROOT/'src/drivers/video/gfx.asm').read_text()
        code+='\n'+gfx[gfx.index('gfx_address:'):gfx.index('; EAX=x EBX=y -> EAX=RGB565')]
        code+='\n'+gfx[gfx.index('gfx_alpha_mask:'):gfx.index('%endif\n\ngfx_base')]
        # style 0: two adjacent pixels at top of A; style 1/2: different rows.
        data='''
ui_font_ready: .byte 1
ui_fallback_char: .byte 0,0
.balign 4
gfx_base: .long pixels
gfx_width: .long 20
gfx_height: .long 18
gfx_pitch: .long 44
fallback_calls: .long 0
text: .asciz "AA"
atlas: .zero 3*95*257
arial: .zero 3*95*257+1
pixels: .fill 22*18,2,0x1234
guard: .word 0xa55a
'''
        harness='''
.global _start
_start:
 mov BYTE PTR [atlas+33*257],5
 mov BYTE PTR [atlas+33*257+1],255
 mov BYTE PTR [atlas+33*257+2],255
 mov BYTE PTR [atlas+UI_STYLE+33*257],5
 mov BYTE PTR [atlas+UI_STYLE+33*257+1+16],255
 mov BYTE PTR [atlas+2*UI_STYLE+33*257],5
 mov BYTE PTR [atlas+2*UI_STYLE+33*257+1+32],255
 mov eax,2
 mov ebx,0
 mov ecx,19
 mov edx,0xffff
 mov esi,OFFSET FLAT:text
 call ui_title_text
 cmp WORD PTR [pixels+2*2],0xffff
 jne fail
 cmp WORD PTR [pixels+3*2],0xffff
 jne fail
 cmp WORD PTR [pixels+7*2],0xffff
 jne fail
 cmp WORD PTR [pixels+4*2],0x1234
 jne fail
 call ui_menu_bold
 cmp WORD PTR [pixels+44+2*2],0xffff
 jne fail
 call ui_menu_normal
 cmp WORD PTR [pixels+88+2*2],0xffff
 jne fail
 mov eax,18
 call ui_title_text
 cmp WORD PTR [pixels+18*2],0xffff
 jne fail
 cmp WORD PTR [pixels+19*2],0x1234
 jne fail
 cmp WORD PTR [pixels+20*2],0x1234
 jne fail
 cmp DWORD PTR [gfx_width],20
 jne fail
 cmp WORD PTR [guard],0xa55a
 jne fail
 mov BYTE PTR [arial+3*UI_STYLE],1
 mov BYTE PTR [arial+2*UI_STYLE+33*257],5
 mov BYTE PTR [arial+2*UI_STYLE+33*257+1],255
 mov eax,12
 call ui_arial_normal221
 cmp WORD PTR [pixels+12*2],0xffff
 jne fail
 mov BYTE PTR [ui_font_ready],0
 call ui_title_text
 cmp DWORD PTR [fallback_calls],1
 jne fail
 cmp DWORD PTR [gfx_width],20
 jne fail
 xor edi,edi
 jmp quit
fail: mov edi,1
quit: mov eax,60
 syscall
gfx_textout: inc DWORD PTR [fallback_calls]
 ret
'''
        self.assertEqual(run_x86(code,data,harness),0)

    def test_german_bitmap_pixels(self):
        from test_retro30 import kernel_font
        chars,rows=kernel_font()
        gfx=(ROOT/'src/drivers/video/gfx.asm').read_text()
        code=gfx[gfx.index('gfx_setpixel:'):gfx.index('; EAX=x EBX=y ECX=width')]
        code+=gfx[gfx.index('gfx_textout:'):gfx.index('%if STAGE >= 28\n; Alpha mask')]
        code=code.replace('mov esi,gfx_font_chars','mov esi,OFFSET FLAT:gfx_font_chars')
        data='gfx_font_chars: .byte '+','.join(map(str,chars))+'\ngfx_font_rows: .byte '+','.join(map(str,rows))+'\n'
        german=[0xc4,0xd6,0xdc,0xdf,0xe4,0xf6,0xfc]
        data+='glyphs: .byte '+','.join(map(str,german))+',0\n'
        data+='gfx_base: .long pixels\ngfx_pitch: .long 84\ngfx_width: .long 42\ngfx_height: .long 7\npixels: .zero 42*7*2\nguard: .word 0xa55a\n'
        harness='.global _start\n_start:\n xor eax,eax\n xor ebx,ebx\n mov edx,0xc618\n mov esi,OFFSET FLAT:glyphs\n call gfx_textout\n'
        # Every pixel of each actual 5x7 bitmap, including the blank column.
        for i,c in enumerate(german):
            at=chars.index(c)*7
            for y in range(7):
                for x in range(6):
                    value=0xc618 if x<5 and rows[at+y]&(16>>x) else 0
                    harness+=f' cmp WORD PTR [pixels+{(y*42+i*6+x)*2}],{value}\n jne fail\n'
        harness+=' cmp WORD PTR [guard],0xa55a\n jne fail\n xor edi,edi\n jmp quit\nfail: mov edi,1\nquit: mov eax,60\n syscall\n'
        self.assertEqual(run_x86(code,data,harness),0)

    def test_ps2_german_scancodes(self):
        inp=(ROOT/'src/drivers/input/input.asm').read_text()
        code=stage30(inp[inp.index('input_key:'):inp.index('input_map:')])
        def nasm_bytes(start,end):
            lines=inp.split(start,1)[1].split(end,1)[0]
            out=[]
            for token in re.findall(r"'[^']*'|\d+",lines):
                out.extend(token[1:-1].encode('ascii') if token.startswith("'") else [int(token)])
            return ','.join(map(str,out))
        data='''
input_extended: .byte 0
input_held194: .zero 256
.balign 4
input_pressed200: .zero 1024
timer_ticks: .long 0
input_shift: .byte 0
input_ctrl: .byte 0
input_altgr: .byte 0
input_left_alt: .byte 0
input_caps: .byte 0
input_altchars: .byte 123,91,93,125
last_ascii: .long 0
last_flags: .long 0
'''
        data+='input_map: .byte '+nasm_bytes('input_map:','input_shiftmap:')+'\ninput_shiftmap: .byte '+nasm_bytes('input_shiftmap:','input_mouse:')+'\n'
        harness='''
.global _start
.macro key scan,expected
 mov al,\\scan
 call input_key
 cmp DWORD PTR [last_ascii],\\expected
 jne fail
.endm
_start:
 key 0x1a,0xfc
 key 0x27,0xf6
 key 0x28,0xe4
 key 0x0c,0xdf
 key 0x2a,0
 key 0x1a,0xdc
 key 0x27,0xd6
 key 0x28,0xc4
 key 0x0c,63
 key 0xaa,0
 key 0x3a,0
 key 0xba,0
 key 0x28,0xc4
 key 0x2a,0
 key 0x28,0xe4
 key 0xaa,0
 mov al,0xe0
 call input_key
 key 0x38,0
 key 0x0c,92
 mov al,0xe0
 call input_key
 key 0xb8,0
 key 0x0c,0xdf
 key 0x0f,9
 cmp DWORD PTR [last_flags],0
 jne fail
 key 0x38,0
 key 0x0f,0
 cmp DWORD PTR [last_flags],4
 jne fail
 key 0x8f,0
 cmp DWORD PTR [last_flags],5
 jne fail
 key 0x2a,0
 key 0x0f,0
 cmp DWORD PTR [last_flags],12
 jne fail
 key 0xaa,0
 key 0xb8,0
 key 0x0f,9
 cmp DWORD PTR [last_flags],0
 jne fail
 mov al,0xe0
 call input_key
 key 0x38,0
 key 0x0f,9
 cmp DWORD PTR [last_flags],0
 jne fail
 mov al,0xe0
 call input_key
 key 0xb8,0
 xor edi,edi
 jmp quit
fail: mov edi,1
quit: mov eax,60
 syscall
input_push: mov [last_ascii],ecx
 and edx,0xffffffef
 mov [last_flags],edx
 ret
input_prune_repeat194: ret
'''
        self.assertEqual(run_x86(code,data,harness),0)


class UILayout(unittest.TestCase):
    def test_atlas_and_caption_layout(self):
        c=constants();self.assertEqual(c['COMP_UI_ATLAS'],c['COMP_MOVE_BG']+0x100000)
        self.assertLessEqual(c['COMP_UI_ATLAS']+3*95*257,c['COMP_BOOT_FB'])
        frame=(WM/'frame30.asm').read_text()
        self.assertIn('cmp ebx,20',frame);self.assertIn('sub eax,56',frame)
        self.assertIn('sub eax,38',frame)
        self.assertEqual(frame.split('wm_extra_buttons:',1)[1].count('mov ecx,16'),2)
        comp=(WM/'compositor.asm').read_text();self.assertIn('sub eax,20',comp)
        self.assertIn('call ui_title_text',comp)
        menu=(WM/'menubar30.asm').read_text();self.assertNotIn('call ui_menu_bold',menu);self.assertGreaterEqual(menu.count('call ui_menu_normal'),2)
        self.assertIn('call ui_menu_normal',menu)
        self.assertIn('sub ebx,16\n shr ebx,1',(WM/'shell28.asm').read_text())

if __name__=='__main__':unittest.main()
