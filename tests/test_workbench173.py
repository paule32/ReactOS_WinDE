"""Exercise Stage 173 through the real renderer and HID event translator."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
from pathlib import Path
import subprocess
import tempfile
import unittest
import shutil
from test_retro30 import Renderers, ROOT, BLACK, WHITE, BLUE, rgb

@unittest.skipUnless(shutil.which('gcc'), 'requires GCC')
class Workbench173(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory()
        p=Path(cls.tmp.name); src=p/'inspect.c'
        src.write_text('''#include "src/native/retro/retro.c"
#include "src/drivers/usb/hid_keyboard.c"
static hid_keyboard test_hid;
int count_windows(void){int n=0;for(int i=0;i<WB_WINDOWS;i++)n+=win[i].open;return n;}
int count_kind(int k){int n=0;for(int i=0;i<WB_WINDOWS;i++)n+=win[i].open&&win[i].kind==k;return n;}
int focus_id(void){return front;}
int window_field(int n,int f){Win *v=win+n;switch(f){case 0:return v->x;case 1:return v->y;case 2:return v->w;case 3:return v->h;case 4:return v->sx;case 5:return v->sy;default:return v->kind;}}
int scrollbar_field(int n,int axis,int f){Scroll g=scroll_geometry(win+n,axis);switch(f){case 0:return g.pos;case 1:return g.len;case 2:return g.thumb;case 3:return g.thumb_len;default:return g.max;}}
int shell_window(void){return shell_slot;}
const char *input_value(void){return shell_input;}
const char *history_line(int i){return i>=0&&i<shell_count?shell_lines[i]:0;}
int history_count(void){return shell_count;}
void reset_hid(void){test_hid=(hid_keyboard){0};}
void usb_key(const u8 *r,u32 now){hid_event e;hid_report(&test_hid,r,now);while(hid_next(&test_hid,now,&e))retro_wb_key(e.scan,e.ascii,e.flags);}
''')
        dst=p/'inspect.so'
        subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-I',str(ROOT),str(src),'-o',str(dst)],check=True)
        cls.lib=C.CDLL(str(dst))
        cls.lib.retro_wb_start.argtypes=[C.POINTER(C.c_uint16),C.POINTER(C.c_uint16),C.c_uint32,C.c_void_p,C.c_void_p,C.c_uint32]
        cls.lib.retro_wb_mouse.argtypes=[C.c_int,C.c_int,C.c_uint32,C.c_uint32]
        cls.lib.retro_wb_key.argtypes=[C.c_uint32]*3
        cls.lib.usb_key.argtypes=[C.c_void_p,C.c_uint32]
        cls.lib.input_value.restype=C.c_char_p
        cls.lib.history_line.restype=C.c_char_p
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    setUp=Renderers.setUp
    start=Renderers.start
    pixel=Renderers.pixel
    move=Renderers.move
    click=Renderers.click
    guards=Renderers.guards
    def drag(self,x,y,X,Y):
        self.move(x,y,1,100);self.move(X,Y,1,101);self.move(X,Y,0,102)
    def field(self,n,f):return self.lib.window_field(n,f)
    def scroll(self,n,a,f):return self.lib.scrollbar_field(n,a,f)
    def shrink(self):
        self.click(238,320,1);self.drag(540,286,300,205)
    def test_arrow_thumb_page_and_resize(self):
        self.start();self.shrink();n=0
        x,y,w,h=[self.field(n,f) for f in range(4)]
        self.assertGreater(self.scroll(n,0,4),0);self.assertGreater(self.scroll(n,1,4),0)
        self.assertLess(self.scroll(n,0,3),self.scroll(n,0,1))
        self.assertLess(self.scroll(n,1,3),self.scroll(n,1,1))
        # Right/down arrows, then left/up.
        self.click(x+w-33,y+h-12,200);self.click(x+w-12,y+h-32,210)
        self.assertGreater(self.field(n,4),0);self.assertGreater(self.field(n,5),0)
        self.click(x+20,y+h-12,220);self.click(x+w-12,y+31,230)
        self.assertEqual((self.field(n,4),self.field(n,5)),(0,0))
        # Page to the right by clicking the track, not the thumb.
        self.click(self.scroll(n,0,0)+self.scroll(n,0,1)-1,y+h-12,240)
        self.assertGreater(self.field(n,4),0)
        # Drag both thumbs to their respective end stops.
        for a in (0,1):
            pos=self.scroll(n,a,2)+2;end=self.scroll(n,a,0)+self.scroll(n,a,1)-1
            if a:self.drag(x+w-12,pos,x+w-12,end)
            else:self.drag(pos,y+h-12,end,y+h-12)
            self.assertEqual(self.field(n,4+a),self.scroll(n,a,4))
        # Both scroll values return to zero when all icons fit again.
        self.drag(x+w-3,y+h-3,540,286)
        self.assertEqual((self.field(n,4),self.field(n,5)),(0,0));self.guards()
    def test_minimum_window_thumb_can_move(self):
        self.start();self.click(238,320,1);self.drag(540,286,70,94)
        n=0;x,y,w,h=[self.field(n,f) for f in range(4)]
        self.assertEqual((w,h),(150,90))
        self.assertLess(self.scroll(n,1,3),self.scroll(n,1,1))
        pos=self.scroll(n,1,2);end=self.scroll(n,1,0)+self.scroll(n,1,1)-1
        self.drag(x+w-12,pos,x+w-12,end)
        self.assertEqual(self.field(n,5),self.scroll(n,1,4));self.guards()
    def test_markers_and_arrows(self):
        self.start();x,y,w,h=[self.field(0,f) for f in range(4)]
        for yy in (y+23,y+h-39):
            self.assertEqual(self.pixel(x+5,yy),BLACK)
            self.assertTrue(any(self.pixel(xx,ry)==WHITE for xx in range(x+7,x+12) for ry in range(yy+1,yy+15)))
        self.assertEqual(self.pixel(x+6,y+45),rgb(255,136,0))
        for cx,cy in ((x+20,y+h-12),(x+w-32,y+h-12),(x+w-12,y+33),(x+w-12,y+h-32)):
            self.assertTrue(any(self.pixel(xx,yy)==BLACK for xx in range(cx-3,cx+4) for yy in range(cy-3,cy+4)))
        self.guards()
    def test_independent_drawers_and_scrolled_hit_testing(self):
        self.start();self.click(238,320,1)
        self.click(130,140,10);self.click(130,140,20)
        self.assertEqual(self.lib.count_kind(2),1);self.assertEqual(self.lib.count_windows(),2)
        # Open another Workbench from its desktop disk while first is alive.
        self.click(720,145,30);self.click(720,145,40)
        self.assertEqual(self.lib.count_kind(1),2);self.assertEqual(self.lib.count_kind(2),1)
        n=self.lib.focus_id();x,y,w,h=[self.field(n,f) for f in range(4)]
        self.drag(x+w-3,y+h-3,x+220,y+115)
        w,h=self.field(n,2),self.field(n,3)
        self.click(x+w-33,y+h-12,200)
        self.assertGreater(self.field(n,4),0);self.assertEqual(self.field(0,4),0)
        # Utilities remains clickable at its translated position.
        self.click(x+40-self.field(n,4),y+40,220);self.click(x+40-self.field(n,4),y+40,230)
        self.assertEqual(self.lib.count_kind(2),2);self.guards()
    def key(self,usage,shift=0,t=0):
        self.lib.usb_key(bytes([shift,0,usage,0,0,0,0,0]),t)
        self.lib.usb_key(bytes(8),t+1)
    def test_shell_usb_prompt_edit_execute_focus(self):
        self.start();self.lib.reset_hid();self.click(130,200,10)
        n=self.lib.shell_window();self.assertGreaterEqual(n,0)
        x,y=[self.field(n,f) for f in range(2)]
        self.assertEqual(self.pixel(x+17+56,y+25),rgb(238,71,29))
        # USB QWERTZ usage codes: e c h o, space, x, backspace, a, enter.
        for i,k in enumerate([8,6,11,18,44,27,42,4]):self.key(k,t=20+i*3)
        self.assertEqual(self.lib.input_value(),b'echo a')
        self.key(40,t=60)
        self.assertEqual(self.lib.history_line(0),b'1.SYS:> echo a');self.assertEqual(self.lib.history_line(1),b'a')
        self.assertEqual(self.lib.input_value(),b'')
        # Other window in focus -> do not send its keystrokes to the shell.
        self.click(180,102,70);self.key(4,t=80);self.assertEqual(self.lib.input_value(),b'')
        self.click(x+80,y+10,90);self.key(4,t=100);self.assertEqual(self.lib.input_value(),b'a');self.guards()
    def test_shell_history_scroll_and_exit(self):
        self.start();self.click(130,200,10);n=self.lib.shell_window()
        for _ in range(40):
            for k in b'echo test':self.lib.retro_wb_key(0,k,0)
            self.lib.retro_wb_key(28,13,0)
        self.assertEqual(self.lib.history_count(),32)
        self.assertGreater(self.field(n,5),0)
        x,y,w,h=[self.field(n,f) for f in range(4)]
        self.click(x+w-12,y+31,100);self.assertLess(self.field(n,5),self.scroll(n,1,4))
        for k in b'exit':self.lib.retro_wb_key(0,k,0)
        self.lib.retro_wb_key(28,13,0);self.assertEqual(self.lib.shell_window(),-1);self.guards()
    def test_keyboard_guest_wiring(self):
        src=(ROOT/'src/drivers/input/inputtest.asm').read_text();bridge=(ROOT/'src/kernel/wm/retro30.asm').read_text();usb=(ROOT/'src/kernel/wm/usb30.asm').read_text()
        self.assertIn('call retro_wb_key173',src);self.assertIn('call [RETRO_WB_KEY]',bridge)
        self.assertIn('call input_push',usb)

if __name__=='__main__':unittest.main()
