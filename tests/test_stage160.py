"""Stage 160: PE launch classification, modal input, PE catalog, registry."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import ctypes as C
import platform, re, shutil, subprocess, tempfile, struct, unittest
from test_desktop155 import source155, gas155
from test_native import NativeTests, File
ROOT=Path(__file__).resolve().parents[1]
BOOT=ROOT/'src/kernel/userland/boot'
WM=ROOT/'src/kernel/wm'

@unittest.skipUnless(shutil.which('gcc'),'gcc required')
class Launch160(unittest.TestCase):
    def test_actual_launch_resolver(self):
        # Compile the actual resolver, mocking only the ISO read service.
        original=(BOOT/'editor159.inc').read_text()
        code=original[original.index('#define LAUNCH_TEXT160'):original.index('static void graph_release159')]
        src=r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "launch160.h"
#include "../../../userland/win32/mdi240.h"
#include "../../../userland/shell32/savefile362_wire.h"
typedef unsigned char ul8;
typedef struct {unsigned size,flags,sub;} iso_node55;
typedef struct {int iso;} shell_state54;
static shell_state54 desktop;
static shell_state54 *desktop153=&desktop;
static const struct graph_desc160 {unsigned kind;char name[16],path[36];} graph_apps160[]={
 {1,"EDIT.EXE","WIN32      /APPS       /EDIT    EXE"},
 {5,"REGEDIT.EXE","WIN32      /APPS       /REGEDIT EXE"},
 {DBRUN267,"DBRUN.EXE","DBASE      /GUI        /DBRUN   EXE"},
 {IDE240,"TBLEDIT.EXE","DBASE      /GUI        /TBLEDIT EXE"}};
static const struct graph_desc160 *pending160;
static int app_equal70(const char*a,const char*b){return !strcmp(a,b);}
static unsigned boot_fat_subsystem160(shell_state54*s,const char*name){(void)s;char path[256];return launch_fat_path160(name,path)&&!strcmp(path,"DBASE      /EDIT    EXE")?3:0;}
static int iso_lookup55(int*fs,const char*path,iso_node55*f){(void)fs;f->flags=0;f->size=512;
 if(!strcmp(path,"/DBASE/GUI/DBRUN.EXE")||!strcmp(path,"/DBASE/GUI/TBLEDIT.EXE")||!strcmp(path,"/WIN32/APPS/EDIT.EXE")||!strcmp(path,"/WIN32/APPS/REGEDIT.EXE"))f->sub=2;
 else if(!strcmp(path,"/DBASE/EDIT.EXE")||!strcmp(path,"/DBASE/DBASEC.EXE")||!strcmp(path,"/DBASE/NET/PING.EXE")||!strcmp(path,"/DBASE/TUI/TBLEDIT.EXE")||!strcmp(path,"/WIN32/APPS/WRONG.EXE"))f->sub=3;
 else if(!strcmp(path,"/DBASE/BAD.EXE")){f->sub=3;f->size=70;}
 else return 0;
 return 1;}
static int iso_read55(int*fs,const iso_node55*f,unsigned off,void*out,unsigned n){(void)fs;unsigned char*b=out;if(off>f->size||n>f->size-off)return 0;memset(b,0,n);
 if(off==0&&n==64){b[0]='M';b[1]='Z';b[60]=128;return 1;}
 if(off==128&&n==94){b[0]='P';b[1]='E';b[4]=0x4c;b[5]=1;b[20]=224;b[22]=2;b[24]=0xb;b[25]=1;b[92]=f->sub;return 1;}return 0;}
'''+code+r'''
int main(void){
 assert(boot_probe287(&desktop,"edit",0)==3);assert(boot_probe287(&desktop,"edit",1)==2);
 assert(boot_probe287(&desktop,"D:/DBASE/NET/PING.EXE",1)==3);
 assert(boot_launch160("D:/DBASE/NET/PING.EXE")==LAUNCH_TEXT160);
 assert(boot_probe287(&desktop,"D:/DBASE/../EDIT.EXE",1)==0);
 assert(boot_launch160("edit")==&graph_apps160[0]);assert(pending160==&graph_apps160[0]);
 assert(boot_launch160("D:\\DBASE\\EDIT.EXE")==LAUNCH_TEXT160);assert(!pending160);
 assert(boot_launch160("/DBASE/EDIT")==LAUNCH_TEXT160);
 assert(boot_launch160("D:\\DBASE\\GUI\\TBLEDIT.EXE")==&graph_apps160[3]);
 assert(boot_launch160("tbledit")==&graph_apps160[3]);
 assert(boot_launch160("/DBASE/TUI/TBLEDIT.EXE")==LAUNCH_TEXT160);
 assert(boot_probe287(&desktop,"tbledit",0)==3);
 assert(!boot_launch160("/DBASE/GUI/REGEDIT.EXE"));
 assert(boot_launch160("C:\\DBASE\\EDIT.EXE")==LAUNCH_TEXT160);
 assert(!boot_launch160("C:/DBASE/../EDIT"));
 assert(boot_launch160("dbasec.exe")==LAUNCH_TEXT160);
 assert(boot_launch160("/WIN32/APPS/WRONG.EXE")==LAUNCH_TEXT160);
 assert(boot_launch160("WRONG.EXE")==LAUNCH_TEXT160);
 assert(boot_launch160("/WIN32/APPS/REGEDIT.EXE")==&graph_apps160[1]);
 assert(!boot_launch160("/WIN32/APPS/DBASEC.EXE"));assert(!pending160);
 assert(!boot_launch160("/WIN32/APP"));assert(!boot_launch160("../EDIT"));assert(!boot_launch160("BAD.EXE"));assert(!boot_launch160("UNKNOWN"));
 assert(!boot_launch160("DBRUN.EXE"));
 assert(!boot_launch160("DBRUN A:/FOO.PRO"));
 assert(boot_launch160("DBRUN C:/BIN/FOO.PRO")==&standalone268);
 assert(pending160->kind==RUN240 && !strcmp(pending160->name,"DBRUN.EXE"));
 assert(!strcmp(argument268,"C:/BIN/FOO.PRO"));
 assert(!boot_launch160(0));assert(!pending160);assert(!argument268[0]);
 return 0;
}
'''
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);(p/'t.c').write_text(src)
            subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-I',str(BOOT),str(p/'t.c'),'-o',str(p/'t')],check=True)
            subprocess.run([str(p/'t')],check=True)

    def test_registry_view(self):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'regedit160'
            subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-Wno-misleading-indentation',
                            '-fno-pie','-no-pie',str(ROOT/'src/tests/regedit160_host.c'),
                            *[str(ROOT/'src/userland'/p) for p in ('user32/window357.c',
                               'user32/controls356.c','gdi32/gdi32.c')],'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)

    def test_popup_supervisor_raster(self):
        source=r"""
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../../../common/popup383.h"
#include "../../../userland/win32/panel159.h"
typedef uint32_t ul32;
typedef uint8_t u8;
typedef struct {int env;struct {int platform;} shared;} shell_state54;
static void *allocate(int env,unsigned bytes){(void)env;return malloc(bytes);}
static void release(int env,void *p){(void)env;free(p);}
static int ul_copy46(int *p,ul32 space,ul32 address,void *out,unsigned size,int write)
{
    (void)p;(void)space;assert(!write);
    memcpy(out,(void *)(uintptr_t)address,size);
    return 1;
}
#include "popup383.inc"
static rede_popup_scene383 wire;
static uint16_t source[12]={1,2,3,4,5,6,7,8,9,10,11,12};
int main(void)
{
    shell_state54 s={0};
    panel159_wire panel={.slot=5};
    popup_present383 reply;
    unsigned bounds=800u|(566u<<16), va=(uint32_t)(uintptr_t)&wire;
    wire.count=1;
    wire.panels[0]=(rede_popup_panel383){794,560,4,3,(uint32_t)(uintptr_t)source,1,2};
    assert(!popup_update383(&s,&panel,1,va,bounds));
    wire.panels[0].first=0;
    wire.panels[0].end=3;
    assert(popup_update383(&s,&panel,1,va,bounds));
    assert(popup_scene383.count==1 && popup_owner383==5);
    const uint16_t *trusted=popup_pixels383[0];
    assert(trusted!=source && trusted[0]==1 && trusted[4]==5);
    wire.panels[0].first=1;
    wire.panels[0].end=2;
    source[0]=23; source[4]=27;
    assert(popup_update383(&s,&panel,1,va,bounds));
    assert(trusted[0]==1 && trusted[4]==27 && trusted[8]==9);
    memcpy(&reply,panel.lines,sizeof reply);
    assert(reply.scene && reply.from==(794u|(561u<<16)) && reply.to==(798u|(562u<<16)));
    wire.panels[0].x=799;
    assert(!popup_update383(&s,&panel,1,va,bounds));
    assert(popup_scene383.panels[0].x==794 && trusted[4]==27);
    wire.count=0;
    assert(popup_update383(&s,&panel,1,va,bounds));
    memcpy(&reply,panel.lines,sizeof reply);
    assert(!reply.scene && reply.from==(794u|(560u<<16)) && reply.to==(798u|(563u<<16)));
    assert(!popup_pixels383[0] && !popup_scene383.count && !popup_owner383);
    return 0;
}
"""
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)
            (p/'popup.c').write_text(source)
            subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-no-pie','-fno-pie',
                            '-I',str(BOOT),str(p/'popup.c'),'-o',str(p/'popup')],check=True)
            subprocess.run([str(p/'popup')],check=True)

    @unittest.skipUnless(platform.machine()=='x86_64' and shutil.which('as') and shutil.which('ld'),
                         'GNU x86 host harness required')
    def test_popup_over_desktop(self):
        code=(WM/'popup383.asm').read_text()
        stubs=r"""
PN_LINES equ 228
COMP_CURSOR_ROW times 16 dw 0
comp_width259 dd 8
comp_dwords259 dd 4
comp_work_h352 dd 6
comp_cursor_dirty db 0
gfx_cursor_x dd 0
gfx_cursor_y dd 0
mdi_right_state241 dd 0
timer_ticks dd 0
WM_X equ 0
WM_Y equ 4
sh_visible: ret
panel_call159: ret
panel_changed159: ret
panel_key159: ret
background dw 10,11,12,13,14,15,16,17
old_menu dw 20,21,22
child_menu dw 30,31,32
scene:
 dd 2
 dd 2,1,3,1,old_menu,0,1
 dd 5,1,3,1,child_menu,0,1
reply:
 times PN_LINES db 0
 dd scene,0x10002,0x20008
"""
        main=r"""
.global _start
_start:
 cld
 mov eax, OFFSET FLAT:reply
 mov ebp, 5
 call popup_sync383
 cmp DWORD PTR [popup_dirty_top383], 1
 jne fail
 cmp DWORD PTR [popup_dirty_bottom383], 2
 jne fail
 mov esi, OFFSET FLAT:background
 mov edx, 1
 call popup_scanline383
 cmp esi, OFFSET FLAT:COMP_CURSOR_ROW
 jne fail
 cmp DWORD PTR [esi+4], 0x00150014
 jne fail
 cmp DWORD PTR [esi+8], 0x001e0016
 jne fail
 cmp DWORD PTR [esi+12], 0x0020001f
 jne fail
 cmp WORD PTR [background+6], 13
 jne fail
 mov WORD PTR [background+14], 99
 mov DWORD PTR [scene], 1
 mov eax, OFFSET FLAT:reply
 mov DWORD PTR [eax+PN_LINES+4], 0x10005
 mov DWORD PTR [eax+PN_LINES+8], 0x20008
 call popup_sync383
 mov esi, OFFSET FLAT:background
 mov edx, 1
 call popup_scanline383
 cmp WORD PTR [esi+14], 99
 jne fail
 mov DWORD PTR [reply+PN_LINES], 0
 mov eax, OFFSET FLAT:reply
 call popup_sync383
 mov esi, OFFSET FLAT:background
 call popup_scanline383
 cmp esi, OFFSET FLAT:background
 jne fail
 cmp WORD PTR [esi+6], 13
 jne fail
 cmp WORD PTR [esi+14], 99
 jne fail
 xor edi,edi
 jmp finish
fail:
 mov edi,1
finish:
 mov eax,60
 syscall
"""
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)
            (p/'popup.S').write_text('.intel_syntax noprefix\n.section .host,"awx",@progbits\n'+
                                    gas155(code+'\n'+stubs)+'\n'+main)
            subprocess.run(['as','--64',str(p/'popup.S'),'-o',str(p/'popup.o')],check=True)
            subprocess.run(['ld',str(p/'popup.o'),'-o',str(p/'popup')],check=True)
            subprocess.run([str(p/'popup')],check=True)

    def test_pe_catalog(self):
        from tools.build_shell54 import GRAPH_APPS
        from tools.net_manifest70 import header
        d=ROOT/'dist/shell54'
        if not (d/'FONTVIEW.EXE').is_file():self.skipTest('build_shell54.py required')
        self.assertEqual({row[2] for row in GRAPH_APPS}, {1, 3, *range(5,14), *range(15,22)})
        for internal,name,kind,title in GRAPH_APPS:
            b=(d/internal).read_bytes();p=struct.unpack_from('<I',b,60)[0]
            self.assertEqual(b[p:p+4],b'PE\0\0');self.assertEqual(struct.unpack_from('<H',b,p+92)[0],2,name)
        for name in ('EDIT.EXE','DBASEC.EXE','DBRUN.EXE','SHELL32.EXE'):
            b=(d/name).read_bytes();p=struct.unpack_from('<I',b,60)[0];self.assertEqual(struct.unpack_from('<H',b,p+92)[0],3)
        self.assertIn('WIN32      /APPS       /REGEDIT EXE',header(d))

    @unittest.skipUnless(shutil.which('as') and shutil.which('ld'),'GNU x86 host harness required')
    def test_modal_keyboard_mouse(self):
        # Stage 221 moved this modal to a shared draggable implementation.
        # Its dedicated harness retains keyboard/press/leave/release coverage.
        from test_stage221 import Stage221
        Stage221('test_modal_and_caption_capture').test_modal_and_caption_capture()

class Hive160(NativeTests):
    def test_single_file_two_slots(self):
        f=File();self.assertEqual(self.lib.fat_create(C.byref(self.fs),b'HIVES   R32',C.byref(f)),0)
        self.assertEqual(self.lib.fat_grow(C.byref(f),16384),0)
        f=self.open(b'HIVES   R32');out=C.create_string_buffer(4740);seq=C.c_uint32()
        for i in (1,2):self.assertEqual(self.lib.hive_save160(C.byref(f),bytes([i])*4740,4740,i),0)
        self.assertEqual(self.lib.hive_load160(C.byref(f),out,4740,C.byref(seq),None),0)
        self.assertEqual((seq.value,out.raw[0]),(2,2))
        n=C.c_uint32();self.assertEqual(self.lib.fat_seek(C.byref(f),512),0)
        self.assertEqual(self.lib.fat_write(C.byref(f),b'X',1,C.byref(n)),0)
        self.assertEqual(self.lib.hive_load160(C.byref(f),out,4740,C.byref(seq),None),0)
        self.assertEqual((seq.value,out.raw[0]),(1,1))
