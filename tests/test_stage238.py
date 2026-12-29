"""Stage 238: high handles, pixel publication and legacy icon mattes."""
import _repo  # Set up project imports for direct test execution.
import platform, re, shutil, subprocess, tempfile, unittest
from pathlib import Path
from test_desktop155 import source155, stage30, gas155, between, WM
from test_wdm153 import DesktopPolicy
from tools.desktop_assets156 import strip_icon_background

class WindowPolicy238(DesktopPolicy):
    def test_high_cycle(self):
        ids = [1,31,32,63,64,95,96,127,128]
        bits = sum(1 << n for n in ids)
        kw = dict(zip(('a','b','c','d','flags'),((bits >> (32*i)) & 0xffffffff for i in range(5))))
        for a,b in zip(ids,ids[1:]+ids[:1]):
            self.assertEqual(self.request(6,id=a,**kw).result,b)
        self.assertEqual(self.request(6,id=0,flags=1).result,128)
        self.request(6,False,flags=2)
        self.request(6,False,a=1)

class Icon238(unittest.TestCase):
    def test_mattes(self):
        for matte in (0,255):
            m=(matte,matte,matte,255); c=(80,100,120,255)
            pixels=[m]*49
            for y in range(1,6):
                for x in range(1,6):pixels[y*7+x]=c
            pixels[24]=m
            pixels[25]=(255-matte,)*3+(255,)
            out=strip_icon_background(pixels,7,7)
            self.assertEqual(out[0][3],0)
            self.assertEqual(out[24:26],pixels[24:26])
            pixels[0]=(0,0,0,0)
            self.assertEqual(strip_icon_background(pixels,7,7),pixels)

@unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'GNU x86 bridge required')
class Instructions238(unittest.TestCase):
    def run_source(self,s):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);(p/'t.s').write_text(s)
            subprocess.run(['as','--64',str(p/'t.s'),'-o',str(p/'t.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'t.o'),'-o',str(p/'t')],check=True)
            self.assertEqual(subprocess.run([str(p/'t')],timeout=10).returncode,0)
    def test_high_handles(self):
        # Same window/desktop instructions as the existing host bridge,
        # with the actual SHELL54 capacity and corresponding backing arrays.
        cap=int(re.search(r'WM_MAX155 equ (\d+)',stage30((WM/'window.asm').read_text(),shell=True))[1]);self.assertEqual(cap,128)
        s=source155().replace('.equ WM_MAX155, 12',f'.equ WM_MAX155, {cap}')
        s=re.sub(r'wm_zorder: .byte [^\n]+','wm_zorder: .byte '+','.join(map(str,range(1,cap+1))),s)
        for a,b in [('wm_maximized: .long 0','wm_maximized: .zero 20'),('sh_hidden: .long 0','sh_hidden: .zero 20'),('wm_restore_rects: .zero 12*16','wm_restore_rects: .zero 128*16'),('comp_focus: .zero 12*4','comp_focus: .zero 128*4'),('comp_valid: .zero 12','comp_valid: .zero 128')]:s=s.replace(a,b)
        body='''_start:
 cld
 mov DWORD PTR [case_no],1
 mov DWORD PTR [wm_next],2
 mov DWORD PTR [wm_windows+2*WM_SIZE+WM_LIVE],1
 mov ebp,4
fill238:
 mov eax,40
 mov ebx,40
 mov ecx,300
 mov edx,200
 mov esi,OFFSET FLAT:title1
 call wm_create
 jc fail
 cmp eax,ebp
 jne fail
 inc ebp
 cmp ebp,129
 jb fill238
 check wm_focus,128
 mov DWORD PTR [case_no],2
 call sm_tasks155
 check sm_task_total238,126
 check sm_task_first238,120
 check sm_task_count155,6
 call wm_switch_open154
 check wm_switch_count154,126
 cmp BYTE PTR [wm_switch_ids154],128
 jne fail
 mov DWORD PTR [case_no],3
 call sh_minimize
 jc fail
 check wm_focus,127
 mov eax,128
 call sh_visible
 jnc fail
 mov eax,128
 call sh_activate
 jc fail
 check wm_focus,128
 mov eax,128
 call wm_toggle_max
 jc fail
 bt DWORD PTR [wm_maximized],eax
 jnc fail
 mov eax,128
 call wm_destroy
 jc fail
 check wm_focus,127
 mov eax,128
 call wm_get
 jnc fail
 mov eax,40
 mov ebx,40
 mov ecx,300
 mov edx,200
 mov esi,OFFSET FLAT:title1
 call wm_create
 jc fail
 cmp eax,128
 jne fail
 bt DWORD PTR [wm_maximized],eax
 jc fail
 xor edi,edi
 jmp quit
'''
        s=s[:s.index('_start:\n')]+body+s[s.index('fail: mov edi,[case_no]'):]
        self.run_source(s)

    def test_pixel_span(self):
        code=stage30(between((WM/'compositor.asm').read_text(),'comp_publish:','; Raised classic'),shell=True)
        code += """
gfx_cursor_origin: ret
gfx_cursor_overlay_row: ret
desk_row237: clc
 ret
comp_hw_base dd framebuffer238
comp_hw_pitch dd 1600
gfx_base dd 0
gfx_pitch dd 0
comp_changed dd 0
comp_written_bytes152 dd 0
comp_only_cursor db 3
comp_first db 1
gfx_cursor_visible db 0
comp_move_y0 dd 10
comp_move_y1 dd 12
gfx_cursor_draw_y dd 0
gfx_cursor_draw_x dd 0
gfx_cursor_draw_h dd 0
gfx_cursor_origin_y dd 0
gfx_cursor_origin_x dd 0
gfx_cursor_origin_h dd 0
exp_pub_x0238 dd 72
exp_pub_x1238 dd 240
COMP_CURSOR_ROW times 1600 db 0
COMP_DESK times 960000 db 0
COMP_SHADOW times 960000 db 0
framebuffer238 times 960000 db 0
"""
        harness="""
.global _start
_start:
 cld
 mov WORD PTR [COMP_DESK+16000+73*2],0x1234
 mov WORD PTR [COMP_DESK+16000+75*2],0x5678
 mov WORD PTR [COMP_DESK+16000+241*2],0xabcd
 mov WORD PTR [COMP_DESK+14400+73*2],0xef01
 call comp_publish
 cmp DWORD PTR [comp_changed],1
 jne fail
 cmp DWORD PTR [comp_written_bytes152],6
 jne fail
 cmp WORD PTR [framebuffer238+16000+73*2],0x1234
 jne fail
 cmp WORD PTR [framebuffer238+16000+75*2],0x5678
 jne fail
 cmp WORD PTR [COMP_SHADOW+16000+75*2],0x5678
 jne fail
 cmp WORD PTR [framebuffer238+16000+241*2],0
 jne fail
 cmp WORD PTR [framebuffer238+14400+73*2],0
 jne fail
 call comp_publish
 cmp DWORD PTR [comp_written_bytes152],0
 jne fail
 xor edi,edi
 jmp quit
fail: mov edi,1
quit: mov eax,60
 syscall
"""
        self.run_source('.intel_syntax noprefix\n.code64\n.section .host155,"awx",@progbits\n'+gas155(code)+'\n'+harness)

if __name__=='__main__':unittest.main()
