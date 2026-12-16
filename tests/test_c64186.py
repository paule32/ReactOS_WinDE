"""Stage 186: native C64 screen, BASIC and real FAT32 integration."""
import ctypes as C
import pathlib, subprocess, tempfile, unittest, shutil
import test_c64185 as base
import test_retro30 as r
ROOT=r.ROOT
@unittest.skipUnless(shutil.which('gcc'),'requires GCC')
class C64Stage186(base.C64Editor185):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory(); dst=pathlib.Path(cls.tmp.name)/'h.so'
        subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-I',str(ROOT),str(ROOT/'src/tests/c64186_host.c'),str(ROOT/'src/native/fat32.c'),str(ROOT/'src/drivers/usb/hid_keyboard.c'),'-o',str(dst)],check=True)
        cls.lib=C.CDLL(str(dst)); cls.lib.retro_c64_draw.argtypes=[C.c_void_p,C.POINTER(C.c_uint16),C.POINTER(C.c_uint16),C.c_uint32]; cls.lib.retro_wb_key.argtypes=[C.c_uint32]*3; cls.lib.retro_wb_exchange174.argtypes=[C.c_uint]; cls.lib.retro_wb_exchange174.restype=C.c_void_p
        cls.lib.num186.restype=C.c_double; cls.lib.diskread186.argtypes=[C.c_char_p,C.c_void_p,C.c_uint]; cls.lib.diskwrite186.argtypes=[C.c_char_p,C.c_void_p,C.c_uint]; cls.lib.str186.argtypes=[C.c_int,C.c_void_p]
    def string(self,i):
        b=C.create_string_buffer(256); n=self.lib.str186(i,b); return b.raw[:n]
    def test_float_integer_string(self):
        self.enter('A=1.25E1/4:A%=7:A$="HELLO"+" WORLD"')
        self.assertAlmostEqual(self.lib.num186(0),3.125)
        self.assertEqual(self.lib.int186(0),7);self.assertEqual(self.string(0),b'HELLO WORLD')
        self.enter('PRINT A;A%;A$');self.assertIn('3.125',self.text());self.assertIn('HELLO WORLD',self.text())
        self.enter('B$=MID$(A$,7,5):C=LEN(B$):D=ASC(B$)')
        self.assertEqual(self.string(1),b'WORLD');self.assertEqual(self.lib.num186(2),5);self.assertEqual(self.lib.num186(3),87)
        self.enter('E$=LEFT$(A$,2)+RIGHT$(A$,2)');self.assertEqual(self.string(4),b'HELD')
        self.enter('F$=CHR$(0)+"X"');self.assertEqual(self.string(5),b'\0X')
        self.enter('PRINT 1E20');self.assertIn('1E+20',self.text())
        self.enter('G=2^3:H=SQR(2):I=9^0.5:J=EXP(LOG(7))');self.assertAlmostEqual(self.lib.num186(6),8);self.assertAlmostEqual(self.lib.num186(7),2**0.5);self.assertAlmostEqual(self.lib.num186(8),3);self.assertAlmostEqual(self.lib.num186(9),7)
    def test_input_and_get(self):
        for l in ['10 INPUT "NAME,VALUE";A$,B','20 GET C$','30 IF C$="" THEN 20','40 PRINT A$;B;C$','50 END']:self.enter(l)
        self.enter('RUN');self.run_ticks(2);self.assertEqual(self.lib.waiting186(),1)
        self.enter('ALICE,2.5');self.assertEqual(self.lib.waiting186(),0);self.run_ticks(3);self.assertEqual(self.lib.running(),1)
        self.key(a=ord('Z'));self.run_ticks();self.assertEqual(self.lib.running(),0);self.assertEqual(self.string(0),b'ALICE');self.assertEqual(self.string(2),b'Z');self.assertAlmostEqual(self.lib.num186(1),2.5)
    def test_prg_real_fat32_roundtrip(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('10 PRINT "HI"');self.enter('20 REM PRINT');self.enter('SAVE "HELLO",8')
        path=b'C64        /HELLO   PRG';b=C.create_string_buffer(12000);n=self.lib.diskread186(path,b,len(b))
        expected=bytes.fromhex('01 08 0c 08 0a 00 99 20 22 48 49 22 00 18 08 14 00 8f 20 50 52 49 4e 54 00 00 00')
        # independently calculated linked record positions, not just round-trip
        self.assertEqual(b.raw[:n],expected)
        self.enter('SAVE "HELLO",8');self.assertIn('FILE EXISTS',self.text())
        self.enter('NEW');self.assertEqual(self.lib.count(),0);self.assertEqual(self.lib.mount186(0),0)
        self.enter('LOAD "HELLO.PRG",8,0');self.assertEqual(self.lib.count(),2);self.enter('RUN');self.run_ticks();self.assertIn('HI',self.text())
        broken=bytearray(expected);broken[2]=0xff
        self.assertEqual(self.lib.diskwrite186(b'C64        /BAD     PRG',bytes(broken),len(broken)),0)
        self.enter('LOAD "BAD",8');self.assertIn('FILE DATA ERROR',self.text());self.assertEqual(self.lib.count(),2)
        self.enter('NEW');self.enter('10 END');self.enter('SAVE "@0:HELLO",8');n=self.lib.diskread186(path,b,len(b));self.assertEqual(n,10)
    def test_vic_bitmap_sprite_and_mirrors(self):
        p=self.lib.poke186;q=self.lib.peek186
        p(0xd060,2);self.assertEqual(q(0xd020),2);self.assertEqual(self.scene[0],r.rgb(136,0,0))
        p(0xd018,0x18);p(0xd011,0x3b);p(1024,0x21);p(8192,128)
        self.assertEqual(self.scene[100*800+80],r.rgb(136,0,0));self.assertEqual(self.scene[100*800+82],65535)
        p(0xd011,0x1b);p(0xd018,0x14);p(2040,32);p(2048,128);p(0xd000,24);p(0xd001,50);p(0xd027,5);p(0xd015,1)
        self.assertEqual(self.scene[100*800+80],r.rgb(0,204,85));p(0xd015,0)
        self.assertEqual(self.lib.peek186(0xd018),0x14)
    def test_cia_timers_matrix_and_sid(self):
        p=self.lib.poke186;q=self.lib.peek186
        p(0xdc04,100);p(0xdc05,0);p(0xdc0d,0x81);p(0xdc0e,0x19);self.run_ticks(1);self.assertEqual(q(0xdc0d),129);self.assertEqual(q(0xdc0d),0);self.assertEqual(q(0xdc0e)&1,0)
        p(0xdc02,255);p(0xdc00,253);self.key(30,65);self.assertEqual(q(0xdc01)&4,0);self.key(30,0,1);self.assertEqual(q(0xdc01)&4,4)
        before=q(0xdc08);self.run_ticks(10);self.assertEqual(q(0xdc08),(before+1)%10)
        p(0xdd0b,0x82);p(0xdd0a,0x34);p(0xdd09,0x56);p(0xdd08,7);self.assertEqual([q(x) for x in (0xdd0b,0xdd0a,0xdd09,0xdd08)],[0x82,0x34,0x56,7]);self.run_ticks(10);self.assertEqual(q(0xdd08),8)
        p(0xd400,0x34);p(0xd401,0x12);p(0xd418,15);p(0xd406,0xf0);p(0xd404,0x21);self.assertGreater(self.lib.audio186(),0);self.run_ticks(1);self.assertIn(self.lib.pcmcount186(),(220,221));self.assertTrue(any(self.lib.pcm186(i) for i in range(self.lib.pcmcount186())));p(0xd404,0x20);self.assertEqual(self.lib.audio186(),0)
        p(0xd40e,1);p(0xd414,0xf0);p(0xd412,0x11);self.run_ticks(5);self.assertGreater(q(0xd41c),0)
if __name__=='__main__':unittest.main()
