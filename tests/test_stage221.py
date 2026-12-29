"""Exercise the actual Stage 221 modal and frame event instructions on Linux.
The host substitutes only graphics and window-manager boundaries; no VGA or PE guest execution.
"""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform, shutil, subprocess, tempfile, unittest
from test_desktop155 import gas155
ROOT=Path(__file__).resolve().parents[1]
WM=ROOT/'src/kernel/wm'

@unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),'GNU x86 host required')
class Stage221(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'),'GCC required')
    def test_power_preparation(self):
        source=(ROOT/'src/kernel/userland/boot/environment221.inc').read_text()
        code=source[source.index('static unsigned power_port228('):source.index('static int boot_switch_environment221(')]
        prefix=r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
typedef uint32_t ul32;
typedef struct {int service,disk;} shell_state54;
static unsigned base,kind,enabled,registry_ok,ata_error,usb_error,stop_ok,steps;
static ul32 pci_read56(ul32 dev,unsigned reg){
    if(dev!=0x80000b00u)return 0xffffffffu;
    switch(reg){case 0:return kind==1?0x71138086u:kind==2?0x29188086u:0xffffffffu;
    case 0x80:return enabled?1:0;case 0x44:return enabled?0x80:0;case 0x40:return base|1;default:return 0;}
}
static int ul_registry_flush228(int *s){(void)s;assert(steps==0);steps=1;return registry_ok;}
static int ata_pio_flush(int *d){(void)d;assert(steps==1);steps=2;return ata_error;}
#define REDE_USB_KERNEL69 1
static struct media {int *device;} media;
static struct media *usb_media=&media;
static int usb_storage_sync69(int *d){(void)d;assert(steps==2);steps=3;return usb_error;}
static int usb_media_stop69(struct media *m){(void)m;assert(steps==3);steps=4;return stop_ok;}
static void message(const char *s){assert(strstr(s,"SYNC OK"));assert(steps==2||steps==4);steps=5;}
'''
        main=r'''
int main(void){
    shell_state54 s={0};int device=0;
    kind=1;base=0xb000;enabled=1;registry_ok=1;stop_ok=1;
    assert(power_port228()==0xb004);assert(power_prepare228(&s)==0xb004&&steps==5);
    steps=0;kind=2;base=0x600;media.device=&device;
    assert(power_port228()==0x604);assert(power_prepare228(&s)==0x604&&steps==5);
    steps=0;enabled=0;assert(!power_prepare228(&s)&&!steps);
    enabled=1;base=0x800;assert(!power_prepare228(&s)&&!steps);
    base=0x600;registry_ok=0;assert(!power_prepare228(&s)&&steps==1);
    steps=0;registry_ok=1;ata_error=1;assert(!power_prepare228(&s)&&steps==2);
    steps=0;ata_error=0;usb_error=1;assert(!power_prepare228(&s)&&steps==3);
    steps=0;usb_error=0;stop_ok=0;assert(!power_prepare228(&s)&&steps==4);
    return 0;
}
'''
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);(p/'power.c').write_text(prefix+code+main)
            subprocess.run(['gcc','-Wall','-Wextra','-Werror',str(p/'power.c'),'-o',str(p/'power')],check=True)
            subprocess.run([str(p/'power')],check=True)

    def test_modal_and_caption_capture(self):
        code=(WM/'modal221.asm').read_text()+'\n'+(WM/'frame221.asm').read_text()
        fr=(WM/'frame30.asm').read_text();code+='\n'+fr[fr.index('wm_caption_hit:'):fr.index('; ECX local x',fr.index('wm_caption_hit:'))]
        prefix=''' .intel_syntax noprefix
.code64
.section .host,"awx",@progbits
.equ SH_BAR,566
.equ WIN95_FACE,0xc618
.equ WIN95_ACTIVE_TITLE,0x10
.equ WIN95_SHADOW,0x8410
.equ WM_X,0
.equ WM_Y,4
.equ WM_W,8
.equ WM_H,12
'''
        stubs='''
wm_menu_close: ret
btn_cancel167: ret
dlg_button_cancel167: ret
wm_geometry_dirty: ret
gfx_fillrect: ret
gfx_rectangle: ret
ui_arial_normal221: ret
ui_arial_width221: mov eax,50
 ret
wm_sunken: mov DWORD PTR [bevel],1
 ret
wm_bevel: mov DWORD PTR [bevel],0
 ret
sh_visible: clc
 ret
wm_hit: mov eax,[hit]
 ret
wm_get: mov edi,OFFSET FLAT:record
 clc
 ret
ed_close158: mov DWORD PTR [action],3
 ret
sh_minimize: mov DWORD PTR [action],1
 ret
wm_toggle_max153: mov DWORD PTR [action],2
 ret
sh_menu: .byte 0
btn_state167: .byte 0
dlg_button_state154: .byte 0
comp_dirty: .byte 0
.balign 4
wm_system_menu: .long 0
wm_button: .long 0
wm_focus: .long 2
gfx_cursor_x: .long 0
gfx_cursor_y: .long 0
record: .long 100,100,300,200
hit: .long 2
bevel: .long 0
action: .long 0
event: .zero 16
case_no: .long 0
.macro check addr,value
 cmp DWORD PTR [\\addr],\\value
 jne fail
.endm
.macro bytecheck addr,value
 cmp BYTE PTR [\\addr],\\value
 jne fail
.endm
.macro mouse x,y,b,fn
 mov DWORD PTR [gfx_cursor_x],\\x
 mov DWORD PTR [gfx_cursor_y],\\y
 mov DWORD PTR [event+12],\\b
 mov edi,OFFSET FLAT:event
 call \\fn
 jnc fail
.endm
.global _start
_start:
 mov DWORD PTR [case_no],1
 call launch_message160
 mouse 380,336,1,launch_message_mouse160
 bytecheck launch_pressed160,1
 bytecheck launch_modal160,1
 call launch_message_draw160
 check bevel,1
 mouse 600,336,1,launch_message_mouse160
 bytecheck launch_pressed160,0
 call launch_message_draw160
 check bevel,0
 mouse 380,336,0,launch_message_mouse160
 bytecheck launch_modal160,1
 mouse 380,336,1,launch_message_mouse160
 mouse 380,336,0,launch_message_mouse160
 bytecheck launch_modal160,0
 mov DWORD PTR [case_no],6
 call launch_message160
 mov edi,OFFSET FLAT:event
 mov DWORD PTR [event+8],65
 mov DWORD PTR [event+12],0
 call launch_message_key160
 jnc fail
 bytecheck launch_modal160,1
 mov DWORD PTR [event+8],13
 mov DWORD PTR [event+12],1
 call launch_message_key160
 bytecheck launch_modal160,1
 mov DWORD PTR [event+12],0
 call launch_message_key160
 bytecheck launch_modal160,0
 call launch_message_key160
 jc fail
 mov DWORD PTR [case_no],2
 call launch_message160
 mouse 200,240,1,launch_message_mouse160
 bytecheck modal_drag221,1
 mouse 280,290,1,launch_message_mouse160
 check modal_x221,265
 check modal_y221,280
 mouse 280,290,0,launch_message_mouse160
 bytecheck modal_drag221,0
 mouse 460,385,1,launch_message_mouse160
 mouse 460,385,0,launch_message_mouse160
 bytecheck launch_modal160,0
 mov DWORD PTR [case_no],3
 call shutdown_open221
 mouse 320,220,1,launch_message_mouse160
 check environment_pending221,0
 mouse 320,220,0,launch_message_mouse160
 check environment_pending221,1
 call shutdown_open221
 mouse 320,252,1,launch_message_mouse160
 mouse 320,252,0,launch_message_mouse160
 check environment_pending221,3
 call shutdown_open221
 mouse 320,284,1,launch_message_mouse160
 mouse 320,284,0,launch_message_mouse160
 check environment_pending221,4
 mov DWORD PTR [environment_pending221],0
 call shutdown_open221
 mouse 320,316,1,launch_message_mouse160
 mouse 320,316,0,launch_message_mouse160
 check environment_pending221,0
 bytecheck launch_modal160,2
 mouse 320,340,1,launch_message_mouse160
 bytecheck launch_pressed160,4
 check environment_pending221,0
 mouse 560,340,1,launch_message_mouse160
 mouse 320,340,0,launch_message_mouse160
 check environment_pending221,0
 bytecheck launch_modal160,2
 mouse 320,340,1,launch_message_mouse160
 mouse 320,340,0,launch_message_mouse160
 check environment_pending221,5
 bytecheck launch_modal160,0
 mov DWORD PTR [environment_pending221],0
 call shutdown_open221
 mouse 320,372,1,launch_message_mouse160
 mouse 320,372,0,launch_message_mouse160
 check environment_pending221,0
 bytecheck launch_modal160,0
 call shutdown_open221
 check modal_selected221,4
 mov edi,OFFSET FLAT:event
 mov DWORD PTR [event+12],0
 mov DWORD PTR [event+8],9
 call launch_message_key160
 check modal_selected221,0
 mov DWORD PTR [event+8],0
 mov DWORD PTR [event+4],0x48
 call launch_message_key160
 check modal_selected221,4
 mov DWORD PTR [event+4],0x48
 call launch_message_key160
 check modal_selected221,3
 mov DWORD PTR [event+4],0x1c
 mov DWORD PTR [event+8],13
 call launch_message_key160
 check environment_pending221,5
 mov DWORD PTR [environment_pending221],0
 mov DWORD PTR [case_no],4
 call shutdown_open221
 mouse 265,185,1,launch_message_mouse160
 mouse 315,215,1,launch_message_mouse160
 check modal_x221,300
 check modal_y221,205
 mouse 315,215,0,launch_message_mouse160
 mouse 370,280,1,launch_message_mouse160
 mouse 370,280,0,launch_message_mouse160
 check environment_pending221,3
 mov DWORD PTR [case_no],5
 mov eax,2
 mov edx,1
 call frame_arm221
 mov ebp,2
 call frame_bevel221
 check bevel,1
 mouse 350,110,1,frame_event221
 check action,0
 mouse 200,200,1,frame_event221
 check frame_kind221,0
 mov ebp,2
 mov edx,1
 call frame_bevel221
 check bevel,0
 mouse 350,110,0,frame_event221
 check action,0
 mov eax,2
 mov edx,1
 call frame_arm221
 mouse 350,110,0,frame_event221
 check action,1
 mov eax,2
 mov edx,2
 call frame_arm221
 mouse 368,110,0,frame_event221
 check action,2
 mov eax,2
 mov edx,3
 call frame_arm221
 mouse 386,110,0,frame_event221
 check action,3
 xor edi,edi
 jmp quit
fail: mov edi,[case_no]
quit: mov eax,60
 syscall
'''
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);(p/'t.s').write_text(prefix+gas155(code)+stubs)
            subprocess.run(['as','--64',str(p/'t.s'),'-o',str(p/'t.o')],check=True)
            subprocess.run(['ld','-m','elf_x86_64',str(p/'t.o'),'-o',str(p/'t')],check=True)
            r=subprocess.run([str(p/'t')],timeout=5)
            self.assertEqual(r.returncode,0,f'host case {r.returncode}')
