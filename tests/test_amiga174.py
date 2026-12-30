"""Stage 174: actual ADF structures, user-mode logic and dirty compositing."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import hashlib
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest
from test_retro30 import Renderers, ROOT, W, H, rgb
from tools.build_shell54 import AMIGA_APPS
from tools.net_manifest70 import header
from test_iso55 import BLOCK, both, record, directory

PE=ROOT/'dist/shell54'
K=ROOT/'src/kernel/userland'
A=ROOT/'src/userland/amiga'

@unittest.skipUnless(shutil.which('gcc'),'requires GCC')
class Adf174(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory();p=Path(cls.tmp.name)
        (p/'adf.c').write_text('''#include "src/userland/amiga/adf.c"
#include <string.h>
static unsigned char disk[ADF_BYTES];static int fail_after=-1;
static int rd(void*c,unsigned n,unsigned char*b){(void)c;if(n>=ADF_BLOCKS)return 0;memcpy(b,disk+n*512,512);return 1;}
static int wr(void*c,unsigned n,const unsigned char*b){(void)c;if(n>=ADF_BLOCKS||fail_after==0)return 0;if(fail_after>0)fail_after--;memcpy(disk+n*512,b,512);return 1;}
static adf174 d={0,rd,wr,0};
int format(void){fail_after=-1;return adf_format(&d,"Empty");}
int mkdir_adf(const char*p){return adf_mkdir(&d,p);}
unsigned char*bytes(void){return disk;}
void fail(int n){fail_after=n;}
static char listing[65536];static unsigned pos;
static int visit(void*c,const char*s,int dir,unsigned size){(void)c;(void)size;unsigned n=strlen(s);if(pos+n+3>=sizeof listing)return 0;memcpy(listing+pos,s,n);pos+=n;listing[pos++]=dir?'D':'F';listing[pos++]='\\n';listing[pos]=0;return 1;}
const char*list_adf(const char*p){pos=0;listing[0]=0;return adf_dir(&d,p,visit,0)==1?listing:0;}
''')
        dst=p/'adf.so';subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-I',str(ROOT),str(p/'adf.c'),'-o',str(dst)],check=True)
        cls.lib=C.CDLL(str(dst));cls.lib.bytes.restype=C.POINTER(C.c_ubyte);cls.lib.list_adf.restype=C.c_char_p
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def setUp(self):self.assertEqual(self.lib.format(),1)
    def image(self):return C.string_at(self.lib.bytes(),901120)
    def block(self,n):return struct.unpack_from('>128I',self.image(),n*512)
    def test_format_compatible_layout(self):
        b=self.image();self.assertEqual(len(b),880*1024);self.assertEqual(b[:4],b'DOS\0');self.assertEqual(sum(struct.unpack_from('>256I',b))&0xffffffff,0xffffffff)
        self.assertEqual(self.block(0)[2],880);r=self.block(880);self.assertEqual((r[0],r[3],r[78],r[79],r[127]),(2,72,0xffffffff,881,1));self.assertEqual(sum(r)&0xffffffff,0)
        self.assertEqual(b[880*512+432:880*512+438],b'\x05Empty');m=self.block(881);self.assertEqual(sum(m)&0xffffffff,0)
        self.assertEqual(sum((m[1+(i-2)//32]>>((i-2)%32))&1 for i in range(2,1760)),1756);self.assertEqual(self.lib.list_adf(b''),b'')
    def test_mkdir_nested_collision_case_and_file_listing(self):
        for p in (b'Utilities',b'Utilities/Tools',b'Work',b'A',b'B'):self.assertEqual(self.lib.mkdir_adf(p),1)
        self.assertEqual(self.lib.mkdir_adf(b'UTILITIES'),0);self.assertEqual(self.lib.mkdir_adf(b'Missing/X'),0);self.assertEqual(self.lib.mkdir_adf(b'bad:name'),0)
        self.assertEqual(self.lib.list_adf(b'UTILITIES'),b'ToolsD\n');self.assertEqual(self.lib.list_adf(b'Utilities/Tools'),b'')
        root=self.block(880);self.assertEqual(sum(root)&0xffffffff,0);bitmap=self.block(881);self.assertEqual(sum(bitmap)&0xffffffff,0)
        self.assertEqual(sum((bitmap[1+(i-2)//32]>>((i-2)%32))&1 for i in range(2,1760)),1751)
        # Insert a valid independently built file header into Work, then list it.
        work=next(n for n in root[6:78] if n and self.image()[n*512+433:n*512+437]==b'Work')
        block=bytearray(512);struct.pack_into('>I',block,0,2);struct.pack_into('>I',block,4,50);struct.pack_into('>I',block,81*4,123);block[432:437]=b'\x04Test';struct.pack_into('>II',block,125*4,work,0);struct.pack_into('>I',block,127*4,0xfffffffd)
        struct.pack_into('>I',block,20,(-sum(struct.unpack('>128I',block)))&0xffffffff)
        C.memmove(C.addressof(self.lib.bytes().contents)+50*512,bytes(block),512)
        h=4
        for ch in b'TEST':h=(h*13+ch)&2047
        d=bytearray(self.image()[work*512:(work+1)*512]);struct.pack_into('>I',d,(6+h%72)*4,50);struct.pack_into('>I',d,20,0);struct.pack_into('>I',d,20,(-sum(struct.unpack('>128I',d)))&0xffffffff);C.memmove(C.addressof(self.lib.bytes().contents)+work*512,bytes(d),512)
        self.assertEqual(self.lib.list_adf(b'Work'),b'TestF\n')
    def test_interrupted_mkdir_marks_image_invalid(self):
        self.lib.fail(1);self.assertEqual(self.lib.mkdir_adf(b'Broken'),0);self.assertEqual(self.block(880)[78],0);self.assertIsNone(self.lib.list_adf(b''))
    def test_hash_collision_and_corrupt_chain(self):
        def h(s):
            v=len(s)
            for ch in s.upper():v=(v*13+ch)&2047
            return v%72
        names={}
        for i in range(200):
            n=f'File{i}'.encode();k=h(n)
            if k in names:a,b=names[k],n;break
            names[k]=n
        self.assertEqual(self.lib.mkdir_adf(a),1);self.assertEqual(self.lib.mkdir_adf(b),1);self.assertEqual(set(self.lib.list_adf(b'').splitlines()),{a+b'D',b+b'D'})
        root=self.block(880);n=root[6+h(a)];self.assertEqual(self.block(n)[124],2);self.assertEqual(self.lib.mkdir_adf(a.upper()),0)

@unittest.skipUnless(shutil.which('gcc'),'requires GCC')
class Workbench174(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory();p=Path(cls.tmp.name)
        (p/'wb.c').write_text('''#include "src/native/retro/retro.c"
#include "src/drivers/usb/hid_keyboard.c"
extern int amiga_entry(amiga174*);
void activate(void){retro_wb_exchange174(0);amiga174*r=retro_wb_exchange174(1);amiga_entry(r);retro_wb_exchange174(2);}
int dispatch(void){amiga174*r=retro_wb_exchange174(1);if(!r)return -1;amiga_entry(r);int d=r->wm.dirty;retro_wb_exchange174(2);return d;}
void repaint(void){publish();}
static hid_keyboard test_hid;
void reset_hid(void){test_hid=(hid_keyboard){0};}
void usb_key(const u8*r,u32 now){hid_event e;hid_report(&test_hid,r,now);while(hid_next(&test_hid,now,&e)){retro_wb_key(e.scan,e.ascii,e.flags);dispatch();}}
int state(int n,int f){Win*v=win+n;switch(f){case 0:return v->x;case 1:return v->y;case 2:return v->w;case 3:return v->h;case 4:return v->sx;case 5:return v->sy;default:return v->kind;}}
int slot(void){return shell_slot;}int rows(void){return shell_slot>=0?shell_rows(win+shell_slot):0;}int cols(void){return shell_slot>=0?shell_cols(win+shell_slot):0;}
int caret(void){return shell_caret;}
int anchor(void){return request174.shell_anchor;}
int edit_menu(int field){switch(field){case 0:return request174.edit_menu_open;case 1:return request174.edit_menu_enabled;case 2:return request174.edit_menu_x;default:return request174.edit_menu_y;}}
unsigned resize_cursor(void){return request174.cursor_edges;}
int modal(void){return request174.dialog;}
const char*folder_name(void){return request174.folder;}
const char*input(void){return shell_input;}const char*line(int i){return shell_lines[i];}int count(void){return shell_count;}
const char*program(void){return request174.program;}const char*argument(void){return request174.argument;}
int active_drive179(void){return request174.active_drive;}
int progress179(void){return request174.format_progress;}
int continuation179(void){return retro_wb_exchange174(13)&&request174.op==A179_FORMAT_STEP;}
void progress_result179(int percent){request174.op=A174_RESULT;request174.success=2;request174.output[0]='P';int i=1;if(percent==100)request174.output[i++]='1';if(percent>=10)request174.output[i++]=(char)('0'+percent/10%10);request174.output[i++]=(char)('0'+percent%10);request174.output[i]=0;amiga_entry(&request174);pending174=1;retro_wb_exchange174(2);}
int wheel179(int delta){u8 r[4]={0,0,0,(u8)delta},previous=0;hid_event e;if(!hid_mouse_report(r,4,&previous,&e))return 0;retro_wb_mouse(e.scan,e.ascii,e.flags,123);return dispatch();}
void net_reply232(unsigned status){request174.net_result232=1;request174.net_status232=status;request174.op=A174_RESULT;request174.output[0]=0;request174.argument[0]=0;amiga_entry(&request174);pending174=1;retro_wb_exchange174(2);}
void result(int success){request174.op=A174_RESULT;request174.success=success;request174.output[0]=0;amiga_entry(&request174);pending174=1;retro_wb_exchange174(2);}
''')
        dst=p/'wb.so';subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-I',str(ROOT),str(p/'wb.c'),str(A/'shell.c'),str(A/'wdm.c'),'-o',str(dst)],check=True)
        cls.lib=C.CDLL(str(dst));cls.lib.retro_wb_start.argtypes=[C.POINTER(C.c_uint16),C.POINTER(C.c_uint16),C.c_uint32,C.c_void_p,C.c_void_p,C.c_uint32];cls.lib.retro_wb_mouse.argtypes=[C.c_int,C.c_int,C.c_uint32,C.c_uint32];cls.lib.retro_wb_key.argtypes=[C.c_uint32]*3
        for name in ('input','line','program','argument','folder_name'):getattr(cls.lib,name).restype=C.c_char_p
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    setUp=Renderers.setUp;start=Renderers.start;guards=Renderers.guards
    def move(self,x,y,b=0,t=0):
        self.lib.retro_wb_mouse(x-self.mx,y-self.my,b,t);self.mx,self.my=x,y;return self.lib.dispatch()
    def click(self,x,y,t):self.move(x,y,1,t);self.move(x,y,0,t+1)
    def type(self,s):
        for k in s:self.lib.retro_wb_key(0,k,0);self.lib.dispatch()
    def enter(self):self.lib.retro_wb_key(28,13,0);self.lib.dispatch()
    def test_dirty_drag_equals_full_render(self):
        self.start();self.lib.activate();self.click(130,140,10);self.click(130,140,20)
        # Drag topmost drawer across an overlapping window and compare every pixel.
        x,y=[self.lib.state(2,i) for i in (0,1)];self.move(x+60,y+10,1,100)
        for dx,dy in [(10,12),(30,40),(110,130),(-40,10)]:
            self.assertEqual(self.move(x+60+dx,y+10+dy,1,101),2)
            dirty=C.string_at(self.scene,W*H*2);fb=C.string_at(self.fb,self.stride*H*2);self.lib.repaint()
            self.assertEqual(dirty,C.string_at(self.scene,W*H*2));self.assertEqual(fb,C.string_at(self.fb,self.stride*H*2))
        self.move(self.mx,self.my,0,102);self.guards()
    def test_net_commands232(self):
        from tools.build_shell54 import NETWORK232
        self.start();self.lib.activate();self.click(130,200,10)
        for prefix in (b'',b'SYS:NET/',b'/AMIGA/NET/'):
            for name in NETWORK232:
                self.type(prefix+name.lower().encode()+b' example');self.enter()
                self.assertEqual(self.lib.program(),name.encode())
                self.assertEqual(self.lib.argument(),b'example')
                self.lib.net_reply232(0)
        self.type(b'ftp');self.enter();self.lib.net_reply232(3)
        self.type(b'sample');self.assertEqual(self.lib.input(),b'******');self.enter()
        self.assertEqual(self.lib.program(),b'NETINPUT')
        self.assertEqual(self.lib.argument(),b'sample')
        self.lib.net_reply232(1)
        self.lib.retro_wb_key(1,27,0);self.lib.dispatch()
        self.assertEqual(self.lib.program(),b'NETSTOP')
        self.lib.net_reply232(0)
        self.assertFalse(any(b'sample' in self.lib.line(j) for j in range(self.lib.count())))
        self.guards()
    def test_edit_selection_and_resize_cursor(self):
        self.start();self.lib.activate();self.click(130,200,10)
        self.type(b'abc def')
        for _ in range(3):
            self.lib.retro_wb_key(0x4b,0,10);self.lib.dispatch()
        self.assertEqual((self.lib.anchor(),self.lib.caret()),(7,4))
        self.type(b'X');self.assertEqual(self.lib.input(),b'abc X')
        n=self.lib.slot()
        x,y,w,h=[self.lib.state(n,i) for i in range(4)]
        for px,py,edges in [(x,y+30,1),(x+w-1,y+30,2),(x+40,y,4),(x+40,y+h-1,8),
                            (x,y,5),(x+w-1,y,6),(x,y+h-1,9),(x+w-1,y+h-1,10)]:
            self.move(px,py)
            self.assertEqual(self.lib.resize_cursor(),edges)
        # Close the shell and both initial drawers, then open the domain chooser.
        self.click(x+10,y+12,100)
        self.click(238,322,110)
        self.click(76,102,120)
        self.move(85,85,2,130);self.move(85,85,0,131)
        self.assertEqual(self.lib.modal(),3)
        self.lib.retro_wb_key(1,27,0);self.lib.dispatch()
        self.assertEqual(self.lib.modal(),0)
        self.guards()
    def test_drag_selection_and_clipboard(self):
        self.start();self.lib.activate();self.click(130,200,10);self.type(b'abc def')
        slot=self.lib.slot()
        start=self.lib.state(slot,0)+17+8*7
        y=self.lib.state(slot,1)+27

        def drag(first,last,t):
            self.move(start+first*7,y,1,t)
            self.move(start+last*7,y,1,t+1)
            self.move(start+last*7,y,0,t+2)
            self.assertEqual((self.lib.anchor(),self.lib.caret()),(first,last))

        def key(scan,ascii,flags):
            self.lib.retro_wb_key(scan,ascii,flags);self.lib.dispatch()

        drag(1,3,100)
        pixels={self.scene[row*W+x] for row in range(y-2,y+12)
                for x in range(start+7,start+21)}
        self.assertIn(rgb(96,160,224),pixels)
        self.assertIn(65535,pixels)
        self.move(start+14,y,2,110);self.move(start+14,y,0,111)
        self.assertEqual(self.lib.edit_menu(0),1)
        self.assertEqual(self.lib.edit_menu(1)&3,3)
        self.assertEqual((self.lib.anchor(),self.lib.caret()),(1,3))
        menu_x,menu_y=[self.lib.edit_menu(i) for i in (2,3)]
        self.move(menu_x+10,menu_y+5,0,112)
        dirty=C.string_at(self.scene,W*H*2)
        self.lib.repaint()
        self.assertEqual(dirty,C.string_at(self.scene,W*H*2))
        self.click(menu_x+10,menu_y+5,115)
        self.assertEqual(self.lib.edit_menu(0),0)
        self.assertEqual(self.lib.input(),b'a def')
        key(0x52,0,10)
        self.assertEqual(self.lib.input(),b'abc def')

        drag(7,4,160)
        key(0x52,0,34)
        self.assertEqual(self.lib.input(),b'abc def')
        key(0x47,0,2);key(0x2f,22,32)
        self.assertEqual(self.lib.input(),b'defabc def')
        drag(3,0,200)
        key(0x2d,24,32)
        self.assertEqual(self.lib.input(),b'abc def')
        key(0x4f,0,2);key(0x52,0,10)
        self.assertEqual(self.lib.input(),b'abc defdef')

        def menu_action(click_at,row,t):
            self.move(click_at,y,2,t);self.move(click_at,y,0,t+1)
            self.assertEqual(self.lib.edit_menu(0),1)
            x,top=[self.lib.edit_menu(i) for i in (2,3)]
            self.click(x+10,top+5+row*20,t+3)
            self.assertEqual(self.lib.edit_menu(0),0)

        drag(0,3,250)
        menu_action(start+7,1,260)
        self.assertEqual(self.lib.input(),b'abc defdef')
        self.click(start+7*10,y,268)
        menu_action(start+7*10,2,270)
        self.assertEqual(self.lib.input(),b'abc defdefabc')
        drag(0,3,295)
        key(0x2e,3,32)
        key(0x47,0,2);key(0x52,0,10)
        self.assertEqual(self.lib.input(),b'abcabc defdefabc')
        self.guards()
    def test_folder_field_clipboard(self):
        self.start();self.lib.activate();self.click(130,200,10)
        self.type(b'format test.adf');self.enter();self.lib.result(1)
        self.click(575,80,100);self.click(575,80,110);self.lib.result(1)
        slot=next(i for i in range(16) if self.lib.state(i,6)==16)
        x=self.lib.state(slot,0)+30
        y=self.lib.state(slot,1)+self.lib.state(slot,3)-50
        self.move(x,y,2,200);self.move(x,y,0,201)
        self.click(x+30,y+128,210);self.click(x+235,y+128,220)
        self.assertEqual(self.lib.modal(),1)
        self.type(b'New Folder')
        self.move(247,297,1,230)
        self.assertEqual(self.move(247+4*7,297,1,231),7)
        dirty=C.string_at(self.scene,W*H*2)
        self.lib.repaint()
        self.assertEqual(dirty,C.string_at(self.scene,W*H*2))
        self.move(247+4*7,297,0,232)
        self.lib.retro_wb_key(0x2d,24,32);self.lib.dispatch()
        self.assertEqual(self.lib.folder_name(),b'Folder')
        self.lib.retro_wb_key(0x52,0,10);self.lib.dispatch()
        self.assertEqual(self.lib.folder_name(),b'New Folder')
        self.guards()
    def test_external_shell_wrap_and_commands(self):
        self.start();self.lib.activate();self.click(130,200,10);self.assertGreaterEqual(self.lib.slot(),0)
        n=self.lib.slot();cols=self.lib.cols();self.type(b'x'*(cols+5));self.assertGreaterEqual(self.lib.rows(),2);self.assertEqual(len(self.lib.input()),cols+5)
        # Backspace across the wrap boundary; no hard newline in the logical input.
        for _ in range(cols+5):self.lib.retro_wb_key(14,8,0);self.lib.dispatch()
        self.assertEqual(self.lib.input(),b'');self.type(b'format.exe test.adf');self.enter();self.assertEqual(self.lib.program(),b'FORMAT.EXE');self.assertEqual(self.lib.argument(),b'test.adf|');self.lib.result(1)
        self.type(b'mkdir Tools');self.enter();self.assertEqual(self.lib.program(),b'MKDIR.EXE');self.assertEqual(self.lib.argument(),b'test.adf|Tools');self.lib.result(1)
        self.type(b'cd Tools');self.enter();self.lib.result(1);self.type(b'dir');self.enter();self.assertEqual(self.lib.argument(),b'test.adf|Tools');self.lib.result(1)
        self.type(b'exit');self.enter();self.assertEqual(self.lib.slot(),-1);self.guards()


def amiga_iso(tamper=False):
    payloads={name:(PE/name).read_bytes() for name in (*AMIGA_APPS,'KERNEL32.DLL','CABINET.DLL')}
    if tamper:payloads['ADIR.EXE']=payloads['AMKDIR.EXE']
    root,amiga,apps,dbase=21,22,23,24;first=25;ext={}
    for name,data in payloads.items():ext[name]=first;first+=(len(data)+BLOCK-1)//BLOCK
    image=bytearray(first*BLOCK)
    def put(lba,data):image[lba*BLOCK:lba*BLOCK+len(data)]=data
    def desc(kind):v=bytearray(BLOCK);v[:7]=bytes([kind])+b'CD001\1';return v
    p=desc(1);p[80:88]=both(first);p[120:124]=both(1,2);p[124:128]=both(1,2);p[128:132]=both(BLOCK,2);p[156:190]=record(b'\0',root,BLOCK,2);p[881]=1
    put(16,p);put(17,desc(255))
    def dr(lba,parent,*entries):put(lba,directory([record(b'\0',lba,BLOCK,2),record(b'\1',parent,BLOCK,2),*entries]))
    dr(root,root,record(b'AMIGA',amiga,BLOCK,2),record(b'DBASE',dbase,BLOCK,2));dr(amiga,root,record(b'APPS',apps,BLOCK,2));dr(apps,amiga,*[record((name+';1').encode(),ext[i],len(payloads[i])) for i,name in AMIGA_APPS.items()]);dr(dbase,root,*[record((n+';1').encode(),ext[n],len(payloads[n])) for n in ('KERNEL32.DLL','CABINET.DLL')])
    for n,data in payloads.items():put(ext[n],data)
    return image

class Pe174(unittest.TestCase):
    @unittest.skipUnless((PE/'AMISHELL.EXE').is_file() and shutil.which('gcc'),'PE build and GCC required')
    def test_real_pe_and_iso_loader(self):
        for n in AMIGA_APPS:
            data=(PE/n).read_bytes();off=struct.unpack_from('<I',data,60)[0];self.assertEqual(data[off:off+4],b'PE\0\0');self.assertEqual(struct.unpack_from('<H',data,off+4)[0],0x14c);self.assertEqual(struct.unpack_from('<H',data,off+24)[0],0x10b)
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);(p/'net_hashes70.h').write_text(header(PE));s=(K/'boot/amiga174.inc').read_text();(p/'amiga_image.inc').write_text(s[s.index('#define AMIGA_DIR174'):s.index('static int boot_amiga174')]);(p/'good.iso').write_bytes(amiga_iso());(p/'bad.iso').write_bytes(amiga_iso(True))
            exe=p/'loader';subprocess.run(['gcc','-DREDE_DOS_HOST','-Wall','-Wextra','-Werror','-I',str(p),'-I',str(K),str(ROOT/'src/tests/amiga174_iso_host.c'),*map(str,sorted(K.glob('*.c'))),str(ROOT/'src/native/fat32.c'),str(ROOT/'src/common/sha25675.c'),'-o',str(exe)],check=True);subprocess.run([str(exe),str(p/'good.iso'),str(p/'bad.iso')],check=True)

if __name__=='__main__':unittest.main()
