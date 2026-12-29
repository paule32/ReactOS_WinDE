"""Stage 181: utility PE logic, starter lifetimes, RTC, clipping, SYS mapping."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
from pathlib import Path
import shutil, subprocess, tempfile, unittest
from test_retro30 import Renderers, ROOT, W, H
A=ROOT/'src/userland/amiga'

@unittest.skipUnless(shutil.which('gcc'),'requires GCC')
class Utilities181(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory(); p=Path(cls.tmp.name)
        (p/'h.c').write_text('''#include "src/native/retro/retro.c"
extern int amiga_entry(amiga174*);
extern int amiga_utility_entry(amiga_util181*);
static unsigned rtc_value=12*3600+1;
void time181(unsigned t){rtc_value=t;}
int dispatch(void){amiga174*r=retro_wb_exchange174(1);if(!r)return 0;int tick=r->op==A181_TICK;if(tick){r->wm.dirty=0;r->wm.dirty_slot=-1;}else amiga_entry(r);
 for(int i=0;i<A174_WINDOWS;i++)if(r->wm.win[i].open&&((tick&&r->wm.win[i].kind==A181_CLOCK)||i==r->utility_slot)){amiga_util181*u=&r->utilities[i];u->key=r->wm.win[i].kind==A181_CLOCK?-1:r->utility_key;u->rtc=rtc_value;amiga_utility_entry(u);if(tick){r->wm.dirty=2;r->wm.dirty_slot=i;}}
 r->utility_slot=-1;int dirty=r->wm.dirty;retro_wb_exchange174(2);return dirty;}
void activate(void){retro_wb_exchange174(0);dispatch();}
void tick181(void){retro_wb_exchange174(4);dispatch();}
void repaint(void){publish();}
int state(int n,int f){Win*v=win+n;switch(f){case 0:return v->x;case 1:return v->y;case 2:return v->w;case 3:return v->h;case 4:return v->open;default:return v->kind;}}
int find181(int kind){for(int i=0;i<WB_WINDOWS;i++)if(win[i].open&&win[i].kind==kind)return i;return -1;}
const char*display181(int n){return request174.utilities[n].display;}
int starter181(int i,int f){amiga_starter181*t=&request174.starters[i];return f==0?t->parent:f==1?t->x:f==2?t->y:t->visible;}
int hand181(int n,int i){amiga_util181*u=&request174.utilities[n];switch(i){case 0:return u->hx;case 1:return u->hy;case 2:return u->mx;case 3:return u->my;case 4:return u->sx;case 5:return u->sy;default:return u->pm;}}
const char*program(void){return request174.program;}const char*argument(void){return request174.argument;}int active181(void){return request174.active_drive;}
int calc_test181(const char*s,char*out){amiga_util181 u={0};for(;*s;s++){u.key=*s;amiga_utility_entry(&u);}for(int i=0;i<24;i++)out[i]=u.display[i];return u.error;}
''')
        dst=p/'h.so'; subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-I',str(ROOT),str(p/'h.c'),str(A/'shell.c'),str(A/'wdm.c'),str(A/'util181.c'),'-o',str(dst)],check=True)
        cls.lib=C.CDLL(str(dst));cls.lib.retro_wb_start.argtypes=[C.POINTER(C.c_uint16),C.POINTER(C.c_uint16),C.c_uint32,C.c_void_p,C.c_void_p,C.c_uint32];cls.lib.retro_wb_mouse.argtypes=[C.c_int,C.c_int,C.c_uint32,C.c_uint32];cls.lib.retro_wb_key.argtypes=[C.c_uint32]*3
        for name in ('display181','program','argument'):getattr(cls.lib,name).restype=C.c_char_p
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    setUp=Renderers.setUp;start=Renderers.start;guards=Renderers.guards
    def move(self,x,y,b=0,t=0):
        self.lib.retro_wb_mouse(x-self.mx,y-self.my,b,t);self.mx,self.my=x,y;return self.lib.dispatch()
    def click(self,x,y,t):self.move(x,y,1,t);self.move(x,y,0,t+1)
    def key(self,a,scan=0,flags=0):self.lib.retro_wb_key(scan,a,flags);self.lib.dispatch()
    def command(self,s):
        for k in s:self.key(k)
        self.key(13,28)
    def utilities(self):
        self.start();self.lib.activate();self.click(130,140,10);self.click(130,140,20);n=self.lib.find181(2);self.assertGreaterEqual(n,0);return n
    def loc(self,n):return [self.lib.state(n,i) for i in range(4)]
    def test_calc_arithmetic(self):
        for expr,expected in [(b'12+34=',b'46'),(b'3.5*2=',b'7'),(b'1/8=',b'0.125'),(b'10-12=',b'-2'),(b'1/0=',b'Error'),(b'999999*9=',b'Error')]:
            b=C.create_string_buffer(24);self.lib.calc_test181(expr,b);self.assertEqual(b.value,expected)
    def test_clock_starter_and_tick(self):
        n=self.utilities();x,y,_,_=self.loc(n);self.click(x+60,y+55,80);self.click(x+60,y+55,90)
        c=self.lib.find181(17);self.assertGreaterEqual(c,0);self.assertEqual(self.lib.hand181(c,1),-52)
        self.lib.time181(15*3600+15*60+30+1);self.lib.tick181();self.assertGreater(self.lib.hand181(c,0),0);self.assertEqual(self.lib.hand181(c,2),76);self.assertEqual(self.lib.hand181(c,5),82)
        partial=C.string_at(self.scene,W*H*2);fb=C.string_at(self.fb,self.stride*H*2);self.lib.repaint();self.assertEqual(partial,C.string_at(self.scene,W*H*2));self.assertEqual(fb,C.string_at(self.fb,self.stride*H*2));self.guards()
    def test_calc_mouse_and_keyboard(self):
        n=self.utilities();x,y,_,_=self.loc(n);self.click(x+180,y+55,80);self.click(x+180,y+55,90);c=self.lib.find181(18);self.assertGreaterEqual(c,0)
        self.key(ord('2'));self.key(ord('+'));self.key(ord('3'));self.key(13,28);self.assertEqual(self.lib.display181(c),b'5')
        x,y,w,h=self.loc(c)
        def button(row,col,t):self.click(x+5+(2*col+1)*(w-10)//10,y+52+(2*row+1)*(h-75)//8,t)
        button(0,3,200);button(0,1,210);button(1,3,220);button(2,1,230);button(3,4,240);self.assertEqual(self.lib.display181(c),b'16');self.guards()
    def test_starter_move_delete_without_program_removal(self):
        n=self.utilities();x,y,_,_=self.loc(n)
        self.move(x+60,y+55,1,80);self.move(620,80,1,81);self.move(620,80,0,82);self.assertEqual(self.lib.starter181(0,0),-1)
        xx=self.lib.starter181(0,1);yy=self.lib.starter181(0,2);self.click(xx+25,yy+20,150);self.key(0,0x53,2);self.assertEqual(self.lib.starter181(0,3),0)
        self.click(x+10,y+10,190);self.click(130,200,200);self.command(b'SYS:CLOCK.EXE');self.assertGreaterEqual(self.lib.find181(17),0);self.guards()
    def test_starter_moves_between_drawers(self):
        n=self.utilities();x,y,_,_=self.loc(n)
        self.move(x+60,y+55,1,80);self.move(x+80,y+85,1,81);self.move(x+80,y+85,0,82)
        self.assertEqual(self.lib.starter181(0,0),2);self.assertEqual(self.lib.starter181(0,1),48)
        self.move(x+75,y+85,1,180);self.move(300,410,1,181);self.move(300,410,0,182)
        self.assertEqual(self.lib.starter181(0,0),7);self.assertEqual(self.lib.starter181(0,3),1);self.guards()
    def test_sys_mapping(self):
        self.start();self.lib.activate();self.click(130,200,10);self.command(b'SYS:');self.assertEqual(self.lib.active181(),-1);self.assertEqual(self.lib.program(),b'DIR.EXE');self.assertEqual(self.lib.argument(),b':SYS')
        self.command(b'DIR SYS:');self.assertEqual(self.lib.argument(),b':SYS');self.command(b'SYS:CALC.EXE');self.assertGreaterEqual(self.lib.find181(18),0);self.guards()
