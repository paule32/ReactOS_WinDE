"""Stage 191 host tests: real C64 renderer and UHCI register/DMA model."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import pathlib, shutil, subprocess, tempfile, unittest
import test_c64186 as c64
import test_retro30 as r
ROOT=pathlib.Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('gcc'),'requires GCC')
class Mouse191(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        c64.C64Stage186.setUpClass(); cls.lib=c64.C64Stage186.lib
        cls.lib.retro_wb_mouse.argtypes=[C.c_int,C.c_int,C.c_uint32,C.c_uint32]
    @classmethod
    def tearDownClass(cls):c64.C64Stage186.tearDownClass()
    def setUp(self):
        r.Renderers.setUp(self); self.rom=r.ROM.read_bytes()
        self.assertEqual(self.lib.retro_c64_draw(self.rom,self.scene,self.fb,self.stride*2),0)
    def pos(self):return self.lib.pos(0),self.lib.pos(1)
    def move(self,x,y):self.lib.retro_wb_mouse(x,y,0,0)
    def front(self):return C.string_at(self.fb,self.stride*r.H*2)
    def back(self):return C.string_at(self.scene,r.W*r.H*2)
    def test_text_cells_remainder_clamp_and_blink(self):
        self.assertEqual(self.pos(),(0,6));self.fb[0]=0x1234;before=self.front()
        self.move(15,0);self.assertEqual(self.pos(),(0,6));self.assertEqual(self.front(),before)
        self.move(1,16);self.assertEqual(self.pos(),(1,7));self.assertEqual(self.fb[0],0x1234)
        self.move(-7,-8);self.assertEqual(self.pos(),(1,7));self.move(-9,-8);self.assertEqual(self.pos(),(0,6))
        self.move(1000,1000);self.assertEqual(self.pos(),(39,24));self.move(-16,-16);self.assertEqual(self.pos(),(38,23))
        before=self.front();self.lib.retro_wb_exchange174(5);self.assertNotEqual(before,self.front());self.assertEqual(self.fb[0],0x1234);r.Renderers.guards(self)
    def test_bitmap_pixel_motion_and_dirty_rectangles(self):
        self.lib.poke186(0xd011,0x3b);self.lib.poke186(0xd018,0x18)
        old=self.front();back=self.back();self.move(1,0);new=self.front();self.assertEqual(back,self.back())
        changed=[(i//2%self.stride,i//2//self.stride) for i in range(0,len(old),2) if old[i:i+2]!=new[i:i+2]]
        self.assertTrue(changed);self.assertTrue(all(400<=x<426 and 300<=y<332 for x,y in changed))
        self.move(20,0)
        for y in range(300,332):
            for x in range(400,426):self.assertEqual(self.fb[y*self.stride+x],self.scene[y*r.W+x])
        # Redraw underlying cell without destroying the front-buffer pointer.
        self.lib.poke186(0xd020,2);self.assertNotEqual(self.front(),new)
        self.lib.poke186(2023,0x11) # white bitmap background at bottom right
        self.move(1000,1000);self.assertNotEqual(self.fb[499*self.stride+719],self.scene[499*r.W+719])
        self.move(-1000,-1000);self.assertEqual(self.fb[499*self.stride+719],self.scene[499*r.W+719]);r.Renderers.guards(self)
        self.lib.poke186(0xd011,0x1b)
        for y in range(100,132):
            for x in range(80,104):self.assertEqual(self.fb[y*self.stride+x],self.scene[y*r.W+x])
        r.Renderers.guards(self)
    def test_hid_eight_endpoints(self):
        with tempfile.TemporaryDirectory() as d:
            exe=pathlib.Path(d)/'hid191'
            subprocess.run(['gcc','-DREDE_USB_MOCK','-O2','-Wall','-Wextra','-Werror',str(ROOT/'src/drivers/usb/uhci.c'),str(ROOT/'src/drivers/usb/hid_keyboard.c'),str(ROOT/'src/tests/uhci191_host.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=10)
if __name__=='__main__':unittest.main()
