"""Stage 224: decoder notifications and real protected-mode bar instructions."""
import _repo  # Set up project imports for direct test execution.
import ctypes
import platform
import shutil
import struct
import subprocess
import tempfile
import unittest
import zlib
from pathlib import Path
from tools.pack_kernel import pack_kernel_image, METHODS
from boot_layout import kernel_bytes
from test_stage223 import deflate_variant
from test_resize_cursor import gas

ROOT = Path(__file__).resolve().parents[1]

@unittest.skipUnless(platform.system() == 'Linux' and shutil.which('gcc'), 'Linux GCC required')
class Stage224(unittest.TestCase):
    def test_decoder_progress(self):
        """Notifications are actual output bytes, even inside long matches."""
        with tempfile.TemporaryDirectory() as td:
            so=Path(td)/'decoder.so'
            subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror',
                            '-fsanitize=undefined','-fno-sanitize-recover=all',
                            str(ROOT/'src/bootcodec/decode223.c'),'-o',str(so)],check=True)
            cbtype=ctypes.CFUNCTYPE(None,ctypes.c_uint)
            lib=ctypes.CDLL(str(so));f=lib.boot_decode223
            f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint,cbtype]
            f.restype=ctypes.c_int
            # Highly compressible long LZ4 matches, literals, tiny streams,
            # both real payload sizes, and the three DEFLATE block types.
            samples=[b'X',bytes(range(256))*257,b'ABCD'*(kernel_bytes(30)//4),b'Z'*196608]
            cases=[(raw,pack_kernel_image(raw,m),m) for raw in samples for m in METHODS[:-1]]
            raw=bytes(range(256))*300
            cases += [(raw,deflate_variant(raw,0,zlib.Z_DEFAULT_STRATEGY),'stored'),
                      (raw,deflate_variant(raw,9,zlib.Z_FIXED),'fixed')]
            for raw,b,m in cases:
                for corrupt in (False,True):
                    with self.subTest(method=m,size=len(raw),corrupt=corrupt):
                        buf=ctypes.create_string_buffer(b'\xa5'*(len(raw)+2))
                        points=[]; failures=[]
                        @cbtype
                        def cb(done):
                            points.append(done)
                            # Callback can inspect prefix at this very moment,
                            # not merely after the decoder returns.
                            if buf.raw[1:1+done] != raw[:done]:failures.append('prefix')
                            if done<len(raw) and buf.raw[1+done]!=0xa5:failures.append('early write')
                        if corrupt:
                            b=b[:12]+struct.pack('<I',struct.unpack_from('<I',b,12)[0]^1)+b[16:]
                        result=f(b,len(b),ctypes.byref(buf,1),len(raw),cb)
                        self.assertEqual(result,int(not corrupt))
                        self.assertEqual(failures,[])
                        self.assertEqual(points[0],0)
                        self.assertEqual(points,sorted(set(points)))
                        self.assertTrue(all(0<y-x<=1024 for x,y in zip(points,points[1:])))
                        if corrupt:self.assertLess(points[-1],len(raw))
                        else:self.assertEqual(points[-1],len(raw))
                        self.assertEqual(buf.raw[0],0xa5)
                        self.assertEqual(buf.raw[len(raw)+1],0xa5)
    def test_boot_wiring(self):
        from tools.build_bootcodec223 import build,verify
        loader=(ROOT/'src/loader.asm').read_text()
        self.assertEqual(loader.count('push dword boot_progress_callback224'),2)
        self.assertEqual(loader.count('call BOOTCODEC223_BASE+16\n add esp,20'),3)
        self.assertLess(loader.index('call boot_draw_logo'), loader.index('call boot_relocate_payloads'))
        self.assertIn('0x34323242 ; B224',loader)
        self.assertIn('mov dword [boot_progress_base224],KERNEL_BYTES',loader)
        self.assertIn('call boot_relocate_native119\n jc pm_fatal',loader)
        self.assertIn('mov eax,[boot_progress_total224]\n call boot_progress_update_bytes',loader)
        with tempfile.TemporaryDirectory() as td:
            b=build(Path(td))
            self.assertEqual(b[:4],b'B224')
            self.assertLessEqual(verify(b),8176)
            with self.assertRaises(ValueError):verify(b'B223'+b[4:])

    @unittest.skipUnless(platform.machine()=='x86_64','x86-64 translated instruction harness')
    def test_bar_instructions(self):
        self._bar_instructions(False)

    @unittest.skipUnless(platform.machine()=='x86_64','x86-64 translated instruction harness')
    def test_legacy_bar_instructions(self):
        self._bar_instructions(True)

    def _bar_instructions(self, legacy):
        """Execute the actual NASM bar routines translated to GNU Intel syntax.
        Only adapt pushad, pointer/stack width and the video memory location.
        This is not a full NASM assembly or a BIOS/graphics hardware test.
        """
        loader=(ROOT/'src/loader.asm').read_text()
        text=loader.split('; Stage 224: one combined bar',1)[1].split('%else\nboot_progress_init:',1)[0]
        text=text[text.index('boot_progress_init:'):]
        if legacy:
            text='boot_progress_init:'+loader.split('%else\nboot_progress_init:',1)[1].split('%endif ; PACK223 percentage computation',1)[0]
        text=text.replace('%ifdef NATIVE28','').replace('%endif','')
        text+='\nboot_make_loading_string:'+loader.split('boot_make_loading_string:',1)[1].split('boot_gfx_fill_rect:',1)[0]
        text+='\nboot_gfx_fill_rect:'+loader.split('boot_gfx_fill_rect:',1)[1].split('; Physical VESA',1)[0]
        text=text.replace('mov edi,0xb8000','mov edi,OFFSET FLAT:text_vga')
        text=text.replace('mov esi,progress_status225','mov esi,OFFSET FLAT:progress_status225')
        text=text.replace('mov edi,progress_status225','mov edi,OFFSET FLAT:progress_status225')
        text=text.replace('push ebx','push rbx').replace('pop ebx','pop rbx')
        text=text.replace('[esp+4]','[rsp+8]')
        regs=['rax','rbx','rcx','rdx','rbp','rsi','rdi']
        text=gas(text).replace('pushad','\n'.join('push '+r for r in regs)).replace('popad','\n'.join('pop '+r for r in reversed(regs)))
        text=text.replace('push ecx','push rcx').replace('pop ecx','pop rcx')
        # GAS treats multi-character NASM quote literals differently; all
        # immediates here are single characters, which we expand explicitly.
        import re
        text=re.sub(r"'([^'])'",lambda m:str(ord(m[1])),text)
        asm='''.intel_syntax noprefix
.equ KERNEL_BYTES,327680
.equ NATIVE_CODE_END,196608
.equ NATIVE_LOAD_BASE,0
.equ BI_FB,0
.equ BI_PITCH,4
.equ BI_TARGET,8
.equ BI_AMIGA_SPLASH,12
.equ BOOT_TARGET_AMIGA,4
.equ AMIGA_SPLASH_MAGIC,0x474f4c41
.text
.global boot_progress_init, report, finish
report:
 push rdi
 call boot_progress_callback224
 add rsp,8
 ret
finish:
 mov eax,[boot_progress_total224]
 jmp boot_progress_update_bytes
'''+text+'''
.data
.global graphics, boot_progress_percent, boot_progress_base224, boot_progress_total224, boot_progress_offset, NATIVE_STAGE_BASE, text_vga, framebuffer, BI
.balign 4
graphics: .byte 0
.balign 4
boot_progress_percent: .long -1
boot_progress_base224: .long 0
boot_progress_total224: .long 0
boot_progress_offset: .long 0
NATIVE_STAGE_BASE: .long 0
progress_status225: .asciz "  0 %  Loading ..."
boot_font_ptr: .long font
.global font
font: .space 4096
BI: .long framebuffer, 1616, 0, 0
.bss
.balign 16
text_vga: .space 4000
framebuffer: .space 969600
.section .note.GNU-stack,"",@progbits
'''
        c=r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
extern uint8_t graphics;
extern uint32_t boot_progress_percent,boot_progress_base224,boot_progress_total224,NATIVE_STAGE_BASE;
extern uint16_t text_vga[2000],framebuffer[600][808];
extern unsigned char font[4096];
extern uint32_t BI[4];
<<<<<<< HEAD
extern uint32_t boot_progress_offset;
=======
>>>>>>> 0fc014fceb9efeecdddac9ba69a2d352062515de
extern void boot_progress_init(void),report(uint32_t),finish(void);
static void text_check(unsigned pct){
    unsigned x, i=12*80+14;
    char label[32]; snprintf(label,sizeof(label),"%3u %%  Loading ...",pct);
    assert((text_vga[i]&255)=='[' && (text_vga[i+51]&255)==']');
    for(x=0;x<50;x++)assert(text_vga[i+1+x]==(x<pct/2?0x0a3d:0x082e));
    for(x=0;x<18;x++)assert(text_vga[14*80+31+x]==(0x0f00|(unsigned char)label[x]));
}
static void gfx_check(unsigned pct, int amiga){
<<<<<<< HEAD
    unsigned x,y, offset=boot_progress_offset;
=======
    unsigned x,y, offset=amiga?176:0;
>>>>>>> 0fc014fceb9efeecdddac9ba69a2d352062515de
    unsigned label_y=324+offset, bar_y=288+offset;
    uint16_t white=0xffff, ink=amiga?0:white, paper=amiga?white:0;
    char label[32];snprintf(label,sizeof(label),"%3u %%  Loading ...",pct);
    for(y=label_y;y<label_y+16;y++)for(x=328;x<472;x++){
        unsigned char ch=label[(x-328)/8];
        uint16_t c=(font[ch*16+y-label_y]&(0x80>>((x-328)%8)))?ink:paper;
        assert(framebuffer[y][x]==c);
    }
    assert(framebuffer[label_y-1][328]==0x5555 && framebuffer[label_y+16][328]==0x5555);
    for(y=bar_y;y<bar_y+24;y++)for(x=198;x<602;x++){
        uint16_t c=(y<bar_y+2||y>=bar_y+22||x<200||x>=600)?ink:
                   (x<200+4*pct?0x07e0:amiga?0xdefb:0x2104);
        assert(framebuffer[y][x]==c);
    }
    for(y=0;y<600;y++)for(x=800;x<808;x++)assert(framebuffer[y][x]==0x5555);
    assert(framebuffer[bar_y-1][200]==0x5555 && framebuffer[bar_y+24][200]==0x5555);
    if(amiga)assert(framebuffer[288][200]==0x5555);
}
int main(void){
    for(unsigned ch=0;ch<256;ch++)for(unsigned y=0;y<16;y++)font[ch*16+y]=ch;
<<<<<<< HEAD
    for(unsigned mode=0;mode<4;mode++)for(unsigned raw=0;raw<2;raw++){
        int amiga=mode==2, kernel_only=raw;
        graphics=mode!=0;NATIVE_STAGE_BASE=raw?0x344e4452:0x334d434b;
        BI[2]=amiga?4:0;BI[3]=amiga?0x474f4c41:0;
        boot_progress_offset=amiga?176:mode==3?172:0;
=======
    for(unsigned mode=0;mode<3;mode++)for(unsigned raw=0;raw<2;raw++){
        int amiga=mode==2, kernel_only=raw;
        graphics=mode!=0;NATIVE_STAGE_BASE=raw?0x344e4452:0x334d434b;
        BI[2]=amiga?4:0;BI[3]=amiga?0x474f4c41:0;
>>>>>>> 0fc014fceb9efeecdddac9ba69a2d352062515de
        memset(framebuffer,0x55,sizeof(framebuffer));boot_progress_init();
        assert(boot_progress_total224==(kernel_only?327680:524288));
        assert(boot_progress_percent==0);if(mode)gfx_check(0,amiga);else text_check(0);
        for(unsigned n=1024;n<=327680;n+=1024){
            report(n);unsigned p=(uint64_t)n*100/boot_progress_total224;if(p==100)p=99;
            assert(boot_progress_percent==p);if(mode)gfx_check(p,amiga);else text_check(p);
        }
        if(!kernel_only){boot_progress_base224=327680;report(0);assert(boot_progress_percent==62);
            for(unsigned n=1024;n<=196608;n+=1024){report(n);unsigned p=(uint64_t)(327680+n)*100/524288;if(p==100)p=99;
                assert(boot_progress_percent==p);if(mode)gfx_check(p,amiga);else text_check(p);}}
        assert(boot_progress_percent==99);finish();assert(boot_progress_percent==100);
        if(mode)gfx_check(100,amiga);else text_check(100);
    }
    return 0;
}
'''
        if legacy:
            asm=asm.replace('push rdi\n call boot_progress_callback224\n add rsp,8\n ret','mov eax,edi\n jmp boot_progress_update_bytes').replace('mov eax,[boot_progress_total224]\n jmp boot_progress_update_bytes','mov eax,327680\n jmp boot_progress_update_bytes')
            c=c.replace('raw=0;raw<2','raw=1;raw<2').replace('assert(boot_progress_total224==(kernel_only?327680:524288));','boot_progress_total224=327680;').replace('if(p==100)p=99;','').replace('assert(boot_progress_percent==99);','assert(boot_progress_percent==100);')
        # Exercise the actual current output reservation, including both
        # legacy progress and combined native-code decompression progress.
        size = kernel_bytes(30)
        asm = asm.replace('327680', str(size))
        c = c.replace('327680', str(size)).replace('524288', str(size+196608))
        c = c.replace('boot_progress_percent==62', f'boot_progress_percent=={size*100//(size+196608)}')
        with tempfile.TemporaryDirectory() as td:
            p=Path(td);(p/'bar.S').write_text(asm);(p/'bar.c').write_text(c)
            subprocess.run(['gcc','-O2','-fno-pie','-no-pie','-Wall','-Wextra','-Werror',str(p/'bar.S'),str(p/'bar.c'),'-o',str(p/'bar')],check=True)
            subprocess.run([str(p/'bar')],check=True,timeout=20)

if __name__=='__main__':unittest.main()
