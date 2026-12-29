"""Stage 183: icon-drag damage, scrollbar invalidation, framebuffer equality."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import pathlib, shutil, subprocess, tempfile, unittest
import test_retro30 as retro
ROOT, W, H = retro.ROOT, retro.W, retro.H
A = ROOT/'src/userland/amiga'

@unittest.skipUnless(shutil.which('gcc'), 'requires GCC')
class IconDrag183(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory(); p=pathlib.Path(cls.tmp.name)
        (p/'h.c').write_text('''#include "src/native/retro/retro.c"
extern int amiga_entry(amiga174*);
int dispatch(void){amiga174*r=retro_wb_exchange174(1);if(!r)return -1;amiga_entry(r);int d=r->wm.dirty;retro_wb_exchange174(2);return d;}
void activate(void){retro_wb_exchange174(0);dispatch();}
void repaint(void){publish();}
int state(int n,int f){Win*v=win+n;switch(f){case 0:return v->x;case 1:return v->y;case 2:return v->w;case 3:return v->h;case 4:return v->sx;case 5:return v->sy;default:return v->kind;}}
int find(int kind){for(int i=0;i<WB_WINDOWS;i++)if(win[i].open&&win[i].kind==kind)return i;return -1;}
int offset(int n,int i,int axis){return axis?request174.offsets[n][i].y:request174.offsets[n][i].x;}
int entrypos(int n,int i,int axis){return axis?request174.drawers[n].item[i].y:request174.drawers[n].item[i].x;}
int starterpos(int i,int axis){return axis?request174.starters[i].y:request174.starters[i].x;}
unsigned tracks(void){return request174.icon_tracks;}
int damagearea(void){amiga_rect183*a=request174.icon_damage;return (a[0].r-a[0].l)*(a[0].b-a[0].t)+(a[1].r-a[1].l)*(a[1].b-a[1].t);}
void result(const char*s){request174.op=A174_RESULT;request174.success=1;int i=0;while((request174.output[i]=s[i]))i++;amiga_entry(&request174);pending174=1;retro_wb_exchange174(2);}
''')
        dst=p/'h.so'
        subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-I',str(ROOT),str(p/'h.c'),str(A/'shell.c'),str(A/'wdm.c'),'-o',str(dst)],check=True)
        cls.lib=C.CDLL(str(dst));cls.lib.retro_wb_start.argtypes=[C.POINTER(C.c_uint16),C.POINTER(C.c_uint16),C.c_uint32,C.c_void_p,C.c_void_p,C.c_uint32];cls.lib.retro_wb_mouse.argtypes=[C.c_int,C.c_int,C.c_uint32,C.c_uint32];cls.lib.retro_wb_key.argtypes=[C.c_uint32]*3;cls.lib.result.argtypes=[C.c_char_p]
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    setUp=retro.Renderers.setUp;start=retro.Renderers.start;guards=retro.Renderers.guards
    def move(self,x,y,b=0,t=0):
        self.lib.retro_wb_mouse(x-self.mx,y-self.my,b,t);self.mx,self.my=x,y;return self.lib.dispatch()
    def click(self,x,y,t):self.move(x,y,1,t);self.move(x,y,0,t+1)
    def equal_full(self):
        scene=C.string_at(self.scene,W*H*2);fb=C.string_at(self.fb,self.stride*H*2)
        self.lib.repaint();self.assertEqual(scene,C.string_at(self.scene,W*H*2));self.assertEqual(fb,C.string_at(self.fb,self.stride*H*2));self.guards()
    def command(self,s):
        for k in s:self.lib.retro_wb_key(0,k,0);self.lib.dispatch()
        self.lib.retro_wb_key(28,13,0);self.lib.dispatch()
    def test_static_drag_repeat_overlap_return_and_no_full_copy(self):
        self.start();self.lib.activate();self.move(130,140,1,100)
        for i in range(100):
            x,y=130+10+i%6*15,140+5+i%4*10
            self.fb[10*self.stride+10]=0x1234 # outside all damage and cursor
            self.assertEqual(self.move(x,y,1,101+i),5)
            self.assertEqual(self.fb[10*self.stride+10],0x1234)
            self.fb[10*self.stride+10]=self.scene[10*W+10]
            self.assertLess(self.lib.damagearea(),W*H//10)
            if i%10==0:self.equal_full()
        self.assertEqual(self.move(self.mx,self.my,1,220),0)
        self.assertEqual(self.move(130,140,1,221),5)
        self.assertEqual(self.lib.offset(0,2,0),0);self.assertEqual(self.lib.offset(0,2,1),0)
        self.assertEqual(self.move(130,140,0,222),0);self.equal_full()
    def test_adf_drawer_file_long_label_clipping_and_tracks(self):
        self.start();self.lib.activate();self.click(130,200,10);self.command(b'format test.adf');self.lib.result(b'')
        self.click(575,80,100);self.click(575,80,110);self.lib.result(b'S1754/1756\nDFOO\nFabcdefghijklmnopqrstuvwxyz1234\n')
        n=self.lib.find(16);self.assertGreaterEqual(n,0)
        x,y,w,h=[self.lib.state(n,i) for i in range(4)]
        for i in (0,1):
            px=x+self.lib.entrypos(n,i,0)+30;py=y+self.lib.entrypos(n,i,1)+15
            self.move(px,py,1,200+i*50)
            dest=(x+w-30,y+h-30)
            self.assertEqual(self.move(*dest,1,201+i*50),5)
            self.assertNotEqual(self.lib.tracks(),0);self.equal_full()
            self.assertEqual(self.move(*dest,0,202+i*50),0);self.equal_full()
        self.assertGreater(self.lib.entrypos(n,1,0),250)
    def test_starter_drag_and_release_inside_drawer(self):
        self.start();self.lib.activate();self.click(130,140,10);self.click(130,140,20)
        n=self.lib.find(2);self.assertGreaterEqual(n,0);x,y=[self.lib.state(n,i) for i in (0,1)]
        self.move(x+60,y+55,1,80)
        self.assertEqual(self.move(x+90,y+85,1,81),5);self.equal_full()
        self.assertEqual(self.move(x+90,y+85,0,82),0);self.equal_full()
        self.assertEqual(self.lib.starterpos(0,0),58)

if __name__=='__main__':unittest.main()
