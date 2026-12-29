"""Exercise the actual native editor/interpreter and framebuffer, not a Python model."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import pathlib, subprocess, tempfile, unittest, shutil
import test_retro30 as r
ROOT=r.ROOT
@unittest.skipUnless(shutil.which('gcc'),'requires GCC')
class C64Editor185(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory();p=pathlib.Path(cls.tmp.name)
        (p/'h.c').write_text('''#include "src/native/retro/retro.c"
int cell(int x,int y){return c64_cells[y*40+x];}
int ink(int x,int y){return c64_colors[y*40+x];}
int pos(int axis){return axis?c64_cy:c64_cx;}
int running(void){return basic_running;}
int count(void){return basic_count;}
int var(int i){return basic_vars[i*37];}
int cont(int i){return c64_cont[i];}
int bank(void){return c64_bank;}
#include "src/drivers/usb/hid_keyboard.h"
void usb_key(unsigned mod,unsigned usage){static hid_keyboard k;static unsigned tick;u8 r[8]={(u8)mod,0,(u8)usage};hid_event e;hid_report(&k,r,++tick);while(hid_next(&k,tick,&e))retro_wb_key(e.scan,e.ascii,e.flags);}
int map(unsigned p){return c64_petscii_screen(p);}
void put(unsigned p){c64_mark(c64_cx,c64_cy);c64_putc(p);c64_mark(c64_cx,c64_cy);c64_present();}
''')
        dst=p/'h.so'
        subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-I',str(ROOT),str(p/'h.c'),str(ROOT/'src/drivers/usb/hid_keyboard.c'),'-o',str(dst)],check=True)
        cls.lib=C.CDLL(str(dst));cls.lib.retro_c64_draw.argtypes=[C.c_void_p,C.POINTER(C.c_uint16),C.POINTER(C.c_uint16),C.c_uint32];cls.lib.retro_wb_key.argtypes=[C.c_uint32]*3;cls.lib.retro_wb_exchange174.argtypes=[C.c_uint];cls.lib.retro_wb_exchange174.restype=C.c_void_p
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def setUp(self):
        r.Renderers.setUp(self)
        # The BASIC and input tests inspect screen codes. The user's character
        # ROM is only needed for the real-glyph rendering and boot tests.
        if r.ROM.is_file():
            self.rom=r.ROM.read_bytes()
        else:
            glyphs=bytearray(4096)
            glyphs[160*8:161*8]=bytes([255])*8  # Filled reverse space for the blinking cursor.
            self.rom=bytes(glyphs)
        self.assertEqual(self.lib.retro_c64_draw(self.rom,self.scene,self.fb,self.stride*2),0)
    def key(self,s=0,a=0,f=0):self.lib.retro_wb_key(s,a,f)
    def type(self,t):
        for a in t.encode('ascii'):self.key(a=a)
    def enter(self,t):self.type(t);self.key(28,13)
    def run_ticks(self,n=100):
        for _ in range(n):self.lib.retro_wb_exchange174(6)
    def lines(self):
        return [''.join(chr((c+64) if c<32 else c) for c in (self.lib.cell(x,y)&127 for x in range(40))) for y in range(25)]
    def text(self):return '\n'.join(self.lines())
    def test_boot_and_blink_dirty(self):
        self.assertIn('COMMODORE 64 BASIC V2',self.text());self.assertEqual((self.lib.pos(0),self.lib.pos(1)),(0,6))
        self.fb[0]=0x1234;before=self.fb[196*self.stride+80];self.lib.retro_wb_exchange174(5);self.assertNotEqual(before,self.fb[196*self.stride+80]);self.assertEqual(self.fb[0],0x1234);r.Renderers.guards(self)
    def test_screen_codes_and_color(self):
        self.assertEqual([self.lib.map(p) for p in (65,90,32,48,96,160,192,255,5)],[1,26,32,48,64,96,64,94,-1]);self.key(29);self.key(4,ord('3'));self.key(29,0,1);self.type('a');self.assertEqual((self.lib.cell(0,6),self.lib.ink(0,6)),(1,2));self.lib.put(18);self.type('B');self.assertEqual(self.lib.cell(1,6),130);self.lib.put(146);self.lib.put(14);self.assertEqual(self.lib.bank(),1)
    def test_editor_wrap_insert_delete_scroll(self):
        self.type('A'*41);self.assertEqual(self.lib.cont(7),1);self.assertEqual(self.lib.cell(0,7),1);self.key(0x4b,0,2);self.key(0x52,0,2);self.type('Z');self.assertEqual(self.lib.cell(0,7),26);self.key(14,8);self.assertEqual(self.lib.cell(0,7),1)
        self.key(0x47,0,2);self.lib.put(28);self.type('X');self.key(0x47,0,2);self.type('Y');self.key(0x50,0,2);self.lib.put(30);self.type('Z');
        for _ in range(24):self.key(0x50,0,2)
        self.assertEqual(self.lib.pos(1),24);self.assertEqual(self.lib.ink(1,0),5);r.Renderers.guards(self)
    def test_direct_and_program(self):
        self.enter('PRINT 2+3*4');self.assertIn(' 14 ',self.text());self.enter('30 END');self.enter('10 FOR I=1 TO 3');self.enter('20 PRINT I;:NEXT I');self.enter('RUN');self.run_ticks();self.assertEqual(self.lib.running(),0);self.assertIn(' 1  2  3 ',self.text());self.enter('20');self.assertEqual(self.lib.count(),2);self.enter('LIST');self.assertIn('10 FOR I=1 TO 3',self.text());self.enter('NEW');self.assertEqual(self.lib.count(),0)
    def test_goto_if_gosub_and_stop(self):
        for l in ['10 A=1','20 GOSUB 100','30 IF A<4 THEN 20','40 END','100 A=A+1:RETURN']:self.enter(l)
        self.enter('RUN');self.run_ticks();self.assertEqual(self.lib.var(0),4);self.assertEqual(self.lib.running(),0);self.enter('NEW');self.enter('10 GOTO 10');self.enter('RUN');self.run_ticks(3);self.assertEqual(self.lib.running(),1);self.key(1,27);self.assertEqual(self.lib.running(),0);self.assertIn('BREAK',self.text())
    def test_poke_peek_chr_and_error(self):
        self.enter('POKE 1024,1:POKE 55296,2');self.assertEqual((self.lib.cell(0,0),self.lib.ink(0,0)),(1,2));self.enter('PRINT PEEK(1024)');self.assertIn(' 1 ',self.text());self.enter('PRINT CHR$(30);"GREEN"');self.assertIn('GREEN',self.text());self.enter('PRINT 1/0');self.assertIn('DIVISION BY ZERO',self.text())
    def test_wrapped_basic_line_and_exact80(self):
        cmd='10 REM '+'A'*73;self.assertEqual(len(cmd),80);self.enter(cmd);self.assertEqual(self.lib.count(),1);self.enter('20 PRINT "'+('X'*45)+'"');self.enter('RUN');self.run_ticks();self.assertIn('X'*40,self.text())
    def test_usb_hid_report(self):
        def usb(mod,usage):self.lib.usb_key(mod,usage)
        usb(0,4);usb(0,0);usb(0,80);usb(0,0);usb(1,32);usb(0,0);usb(0,5);usb(0,0)
        self.assertEqual((self.lib.cell(0,6),self.lib.ink(0,6)),(2,2))
        usb(0,98);usb(0,0);self.assertEqual(self.lib.cell(1,6),48)
        usb(0,40);usb(0,0);self.assertIn('SYNTAX ERROR',self.text())
    def test_wiring(self):
        s=(ROOT/'src/drivers/input/inputtest.asm').read_text();self.assertIn('BOOT_TARGET_C64\n jne .desktop_finish\n.retro_finish185:',s);t=(ROOT/'src/kernel/wm/retro30.asm').read_text();self.assertIn('push dword 6',t);self.assertIn('imul eax,eax,3',t);self.assertIn('mov ecx,100',t)
if __name__=='__main__':unittest.main()
