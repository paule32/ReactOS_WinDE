"""Exercise the actual C renderer with framebuffer guards and mouse events."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import unittest
from test_retro30 import Renderers, W, H, BLUE, WHITE, BLACK, BACKDROP, rgb

class Workbench172(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        Renderers.setUpClass(); cls.lib=Renderers.lib
    @classmethod
    def tearDownClass(cls): Renderers.tearDownClass()
    setUp=Renderers.setUp
    start=Renderers.start
    pixel=Renderers.pixel
    click=Renderers.click
    guards=Renderers.guards
    def move(self,x,y,buttons=0,ticks=0):
        self.lib.retro_wb_mouse(x-self.mx,y-self.my,buttons,ticks)
        self.mx,self.my=x,y
    def drag(self,x,y,X,Y):
        self.move(x,y,1,100);self.move(X,Y,1,101);self.move(X,Y,0,102)
    def assert_frame(self):
        for y in range(H):
            for x in range(W):
                if x<36 or x>=764 or y<36 or y>=564:
                    self.assertEqual(self.pixel(x,y),BACKDROP)
                    self.assertEqual(self.fb[y*self.stride+x],BACKDROP)
        self.guards()
    def test_equal_margins_and_cursor_extremes(self):
        self.start();self.assert_frame()
        self.lib.retro_wb_mouse(-800,-600,0,1)
        self.assertEqual(self.fb[36*self.stride+36],BLACK)
        self.lib.retro_wb_mouse(800,600,0,2)
        self.assertEqual(self.fb[563*self.stride+763],BLACK)
        self.assert_frame()
    def test_screen_drag_offsets_and_bottom_limit(self):
        self.start();self.drag(400,45,400,145)
        self.assertEqual(self.pixel(36,36),BACKDROP)
        self.assertEqual(self.pixel(36,136),BLACK)
        self.assertEqual(self.pixel(66,190),BLACK)
        self.assertEqual(self.pixel(66,90),BACKDROP)
        self.drag(400,145,400,563)
        self.assertEqual(self.pixel(36,540),BACKDROP)
        self.assertEqual(self.pixel(36,541),BLACK)
        self.assertEqual(self.pixel(36,563),BLACK)
        self.assertEqual(self.pixel(500,500),BACKDROP)
        self.assert_frame()
        # Drag with original hotspot offset to restore exactly.
        self.drag(400,550,400,36)
        self.assertEqual(self.pixel(36,36),BLACK)
        self.assertEqual(self.pixel(66,90),BLACK)
        self.assert_frame()
    def test_resize_all_edges_and_corner(self):
        self.start()
        # Close front window so its overlap cannot intercept the corner.
        self.click(238,320,1)
        self.drag(540,286,600,306) # bottom right, +60/+20
        self.assertEqual(self.pixel(603,309),BLACK)
        self.assertEqual(self.pixel(543,250),BLUE)
        self.drag(66,160,46,160) # left -20
        self.assertEqual(self.pixel(46,160),BLACK)
        self.drag(400,90,400,75) # top -15
        self.assertEqual(self.pixel(400,75),BLACK)
        self.drag(603,180,630,180) # right +27
        self.assertEqual(self.pixel(630,180),BLACK)
        self.drag(300,309,300,340) # bottom +31
        self.assertEqual(self.pixel(300,340),BLACK)
        self.assert_frame()
    def test_resize_minimum_and_client_clipping(self):
        self.start();self.click(238,320,1)
        self.drag(540,286,70,94)
        self.assertEqual(self.pixel(215,179),BLACK) # 150 x 90 minimum
        self.assertEqual(self.pixel(216,179),BLUE)
        self.assertEqual(self.pixel(215,180),BLUE)
        # Drawer icons must not leak outside the smaller window.
        for y in range(90,290):
            for x in range(216,544):
                self.assertEqual(self.pixel(x,y),BLUE)
        self.assert_frame()
    def test_partial_window_clip_and_title_priority(self):
        self.start();self.click(238,320,1)
        # Drag title into the top-left beyond the workbench viewport.
        self.drag(200,100,36,36)
        self.assertEqual(self.pixel(36,36),BLACK)
        self.assertEqual(self.pixel(36,60),WHITE)
        self.assertEqual(self.pixel(379,100),BLACK)
        self.assert_frame()
        # Six pixels of title remain visible, allowing recovery.
        self.drag(100,62,264,109)
        self.assertEqual(self.pixel(66,90),BLACK)
        # Move past the right and bottom edges; clipping must hold.
        self.drag(200,100,763,563)
        self.assertEqual(self.pixel(740,550),WHITE)
        self.assert_frame()
    def test_floppy_label_position_and_pixel_art(self):
        self.start()
        # Label starts at computed glyph width (7*n-2) and icon lies centered.
        for x,y,w,h,name in [(654,68,100,58,'RAM DISK'),(638,127,116,60,'Workbench1.3')]:
            tw=len(name)*7-2;tx=x+(w-tw)//2;m=tx+tw//2
            self.assertEqual(self.pixel(m-24,y),BLACK)
            self.assertEqual(self.pixel(m-25,y),BLUE)
            self.assertTrue(any(self.pixel(i,y+h-15+j)==WHITE for i in range(tx,tx+tw) for j in range(14)))
        self.assert_frame()

if __name__=='__main__':unittest.main()
