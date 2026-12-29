"""Logical VIC pixel alignment and scaled pointer compositing in production code."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import unittest
import test_c64_mouse191 as prior
import test_retro30 as r

class Mouse192(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        prior.Mouse191.setUpClass()
        cls.lib=prior.Mouse191.lib
        cls.lib.mouse192.argtypes=[C.c_int]
        cls.lib.mouse192.restype=C.c_int

    @classmethod
    def tearDownClass(cls):
        prior.Mouse191.tearDownClass()

    def setUp(self):
        prior.Mouse191.setUp(self)

    front=prior.Mouse191.front
    back=prior.Mouse191.back
    move=prior.Mouse191.move

    def coords(self):
        return self.lib.mouse192(0),self.lib.mouse192(1)

    def assert_aligned(self):
        for y in range(100,500,2):
            for x in range(80,720,2):
                i=y*self.stride+x
                self.assertEqual(self.fb[i],self.fb[i+1])
                self.assertEqual(self.fb[i],self.fb[i+self.stride])
                self.assertEqual(self.fb[i],self.fb[i+self.stride+1])
        r.Renderers.guards(self)

    def test_logical_motion_and_clipping(self):
        self.lib.poke186(0xd018,0x18)
        self.lib.poke186(0xd011,0x3b)
        self.assertEqual(self.coords(),(160,100))
        clean=self.back()
        old=self.front(); self.move(1,1); new=self.front()
        self.assertEqual(self.coords(),(161,101))
        self.assertEqual(clean,self.back())
        changed=[(i//2%self.stride,i//2//self.stride) for i in range(0,len(old),2) if old[i:i+2]!=new[i:i+2]]
        self.assertTrue(changed)
        self.assertTrue(all(400<=x<426 and 300<=y<334 for x,y in changed))
        self.assert_aligned()
        self.move(1000000,1000000)
        self.assertEqual(self.coords(),(319,199));self.assert_aligned()
        self.move(-1000000,-1000000)
        self.assertEqual(self.coords(),(0,0));self.assert_aligned()
        self.move(1,1);self.assertEqual(self.coords(),(1,1));self.assert_aligned()
        self.lib.poke186(0xd011,0x1b)
        self.assertTrue(all(self.fb[y*self.stride+x]==self.scene[y*r.W+x] for y in range(100,500) for x in range(80,720)))

    def test_scaled_shape_and_dirty_cell_under_pointer(self):
        self.lib.poke186(0xd018,0x18);self.lib.poke186(0xd011,0x3b)
        # Put a non-black background under the pointer tip and right-hand cell.
        for cell in (12*40+20,12*40+21,13*40+20,13*40+21,14*40+20,14*40+21):
            self.lib.poke186(1024+cell,0x77)
        # The top logical pixel is a black 2x2 block; adjacent pixels remain yellow.
        for y in (300,301):
            for x in (400,401):self.assertEqual(self.fb[y*self.stride+x],0)
            self.assertEqual(self.fb[y*self.stride+402],r.rgb(238,238,119))
        self.assert_aligned()
        # POKE beneath the overlay: underlying scene changes, pointer remains visible.
        self.lib.poke186(1024+12*40+20,0x11)
        self.assertEqual(self.scene[300*r.W+400],65535)
        self.assertEqual(self.fb[300*self.stride+400],0)
        self.move(40,40)
        self.assertEqual(self.fb[300*self.stride+400],65535)
        self.assert_aligned()

    def test_bitmap_mode_preserves_text_color_attributes_and_ram(self):
        p=self.lib.poke186;q=self.lib.peek186
        p(1024,0x21);p(8192,128)
        p(0xd018,24);p(0xd011,59)
        # Real high-resolution VIC semantics: high nibble = set, low = clear.
        self.assertEqual(q(1024),0x21);self.assertEqual(q(8192),128)
        for y in (100,101):
            for x in (80,81):self.assertEqual(self.scene[y*r.W+x],r.rgb(136,0,0))
            for x in (82,83):self.assertEqual(self.scene[y*r.W+x],65535)
        clean=self.back();self.move(-20,17);self.assertEqual(clean,self.back())
        self.assertEqual(q(1024),0x21);self.assertEqual(q(8192),128)
        self.assert_aligned()

if __name__=='__main__':unittest.main()
