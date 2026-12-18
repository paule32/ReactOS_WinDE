"""Stage 160: PE launch classification, modal input, PE catalog, registry."""
from pathlib import Path
import ctypes as C
import shutil, subprocess, tempfile, struct, unittest
from test_desktop155 import source155, gas155
from test_native import NativeTests, File
ROOT=Path(__file__).resolve().parent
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
typedef unsigned char ul8;
typedef struct {unsigned size,flags,sub;} iso_node55;
typedef struct {int iso;} shell_state54;
static shell_state54 desktop;
static shell_state54 *desktop153=&desktop;
static const struct graph_desc160 {unsigned kind;char name[16];} graph_apps160[]={{1,"EDIT.EXE"},{5,"REGEDIT.EXE"},{DBRUN267,"DBRUN.EXE"}};
static const struct graph_desc160 *pending160;
static int app_equal70(const char*a,const char*b){return !strcmp(a,b);}
static unsigned boot_fat_subsystem160(shell_state54*s,const char*name){(void)s;char path[256];return launch_fat_path160(name,path)&&!strcmp(path,"DBASE      /EDIT    EXE")?3:0;}
static int iso_lookup55(int*fs,const char*path,iso_node55*f){(void)fs;f->flags=0;f->size=512;
 if(!strcmp(path,"/WIN32/APPS/DBRUN.EXE")||!strcmp(path,"/WIN32/APPS/EDIT.EXE")||!strcmp(path,"/WIN32/APPS/REGEDIT.EXE"))f->sub=2;
 else if(!strcmp(path,"/DBASE/EDIT.EXE")||!strcmp(path,"/DBASE/DBASEC.EXE")||!strcmp(path,"/DBASE/NET/PING.EXE")||!strcmp(path,"/WIN32/APPS/WRONG.EXE"))f->sub=3;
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
            subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-Wno-misleading-indentation',str(ROOT/'src/tests/regedit160_host.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)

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
