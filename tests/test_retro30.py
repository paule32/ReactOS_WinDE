"""Real C renderers / input logic on guarded host RAM. No BIOS or USB hardware."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import ctypes as C
import re
import shutil
import struct
import subprocess
import tempfile
import unittest
from array import array
from boot_layout import c64_rom_lba, C64_ROM_BYTES, C64_ROM_SECTORS, SECTOR_BYTES, AMIGA_PNG_MAX, AMIGA_PNG_BASE, AMIGA_PNG_END
from c64_asset import load_rom, pack_rom

ROOT=Path(__file__).resolve().parents[1]
W,H=800,600
ROM=ROOT/'src/apps/c64/chargen-901225-01.bin'

def rgb(r,g,b):return ((r>>3)<<11)|((g>>2)<<5)|(b>>3)
BLUE=rgb(0,86,173)
BACKDROP=rgb(0,40,85)
BLACK=0
WHITE=65535
SENTINEL=0xa55a

def kernel_font():
    font=(ROOT/'src/drivers/video/gfx.asm').read_text()
    extra=re.search(r'db ([0-9,]+) ; printable ASCII additions',font)[1]
    german=re.search(r'db ([0-9a-fx,]+) ; CP1252 German glyphs',font)[1]
    chars=b'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!eact'+bytes(map(int,extra.split(',')))+bytes(int(v,0) for v in german.split(','))+b'\0'
    rows=bytes(int(v) for row in re.findall(r'^ db (\d+(?:,\d+){6})',font.split('gfx_font_rows:',1)[1],re.M) for v in row.split(','))
    assert len(chars)==103 and len(rows)==102*7
    return chars,rows

class Assets(unittest.TestCase):
    def test_exact_rom_boot_slot(self):
        path,packed=load_rom(ROOT)
        self.assertEqual(path,ROM)
        self.assertEqual(len(path.read_bytes()),4096)
        self.assertEqual(packed[:8],b'C64R'+struct.pack('<I',4096))
        self.assertEqual(packed[8:4104],path.read_bytes())
        self.assertEqual(len(packed),C64_ROM_SECTORS*SECTOR_BYTES)
        self.assertEqual(c64_rom_lba(30),1137)
        self.assertEqual((c64_rom_lba(30)-881)*512,AMIGA_PNG_END-AMIGA_PNG_BASE)
        self.assertEqual(AMIGA_PNG_MAX+8,AMIGA_PNG_END-AMIGA_PNG_BASE)
        self.assertLess((c64_rom_lba(30)+C64_ROM_SECTORS)*512,1474560)
        for bad in (b'',bytes(4095),bytes(4097)):
            with self.assertRaises(ValueError):pack_rom(bad)
    def test_guest_wiring(self):
        k=(ROOT/'src/kernel/kernel.asm').read_text();loader=(ROOT/'src/loader.asm').read_text();bridge=(ROOT/'src/kernel/wm/retro30.asm').read_text();native=(ROOT/'src/native/kernel_native.c').read_text();input_=(ROOT/'src/drivers/input/inputtest.asm').read_text()
        self.assertIn('call load_c64_rom',loader.split('c64_mode:',1)[1].split('amiga_mode:',1)[0])
        self.assertIn('mov word [amiga_lba],C64_ROM_LBA',loader)
        self.assertIn('mov ax,0x4f02',loader)
        self.assertIn('mov bx,0x4114',loader)
        self.assertIn('mov eax,BOOT_TARGET_C64\n call retro_boot',k)
        self.assertIn('call wb_wait_splash\n%ifdef NATIVE28\n mov eax,BOOT_TARGET_AMIGA\n call retro_boot\n jnc .gfx_checked',k)
        self.assertRegex(native, r'0x31544552u,\s*retro_c64_draw,\s*retro_wb_start,\s*retro_wb_mouse')
        self.assertIn('push dword C64_ROM_BASE+8',bridge)
        self.assertIn('push dword [pmm_free]',bridge)
        self.assertIn('call [RETRO_WB_MOUSE]',bridge)
        self.assertIn('call retro_wb_event',input_)
        self.assertIn('je .amiga_mouse',input_)
        self.assertIn('!/src/apps/c64/chargen-901225-01.bin',(ROOT/'.gitignore').read_text())

@unittest.skipUnless(shutil.which('gcc'),'requires GCC host compiler')
class Renderers(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory()
        dst=Path(cls.tmp.name)/'retro.so'
        subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror',str(ROOT/'src/native/retro/retro.c'),str(ROOT/'src/drivers/usb/hid_keyboard.c'),'-o',str(dst)],check=True)
        cls.lib=C.CDLL(str(dst))
        cls.lib.retro_c64_draw.argtypes=[C.c_void_p,C.POINTER(C.c_uint16),C.POINTER(C.c_uint16),C.c_uint32];cls.lib.retro_c64_draw.restype=C.c_int
        cls.lib.retro_wb_start.argtypes=[C.POINTER(C.c_uint16),C.POINTER(C.c_uint16),C.c_uint32,C.c_void_p,C.c_void_p,C.c_uint32]
        cls.lib.retro_wb_mouse.argtypes=[C.c_int,C.c_int,C.c_uint32,C.c_uint32];cls.lib.retro_wb_mouse.restype=None
        cls.lib.hid_mouse_report.argtypes=[C.c_void_p,C.c_uint32,C.POINTER(C.c_uint8),C.POINTER(C.c_uint32)]
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def test_every_c64_pixel(self):
        rom=ROM.read_bytes();buf=(C.c_uint16*(W*H+2))();buf[0]=buf[-1]=SENTINEL
        out=C.cast(C.byref(buf,2),C.POINTER(C.c_uint16))
        self.assertEqual(self.lib.retro_c64_draw(rom,out,self.fb,self.stride*2),0)
        border,bg,fg=rgb(160,160,255),rgb(64,58,215),rgb(160,160,255)
        cells=bytearray(b" "*1000)
        for row,col,t in [(1,4,b"**** COMMODORE 64 BASIC V2 ****"),(3,1,b"64K RAM SYSTEM  38911 BASIC BYTES FREE"),(5,0,b"READY.")]:
            cells[row*40+col:row*40+col+len(t)]=bytes(c-64 if 64<=c<=95 else c for c in t)
        cells[6*40]=160
        ref=array('H',[border])*(W*H)
        for row in range(25):
            for gy in range(8):
                line=array('H')
                for col in range(40):
                    bits=rom[cells[row*40+col]*8+gy]
                    for gx in range(8):line.extend([fg if bits&(128>>gx) else bg]*2)
                for sy in range(2):
                    start=(100+row*16+gy*2+sy)*W+80
                    ref[start:start+640]=line
        self.assertEqual(C.string_at(out,W*H*2),ref.tobytes())
        self.assertEqual((buf[0],buf[-1]),(SENTINEL,SENTINEL))
    def setUp(self):
        self.stride=816
        self.buf=(C.c_uint16*(W*H+2))();self.buf[0]=self.buf[-1]=SENTINEL
        self.scene=C.cast(C.byref(self.buf,2),C.POINTER(C.c_uint16))
        self.fb_buf=(C.c_uint16*(self.stride*H+2))(*([SENTINEL]*(self.stride*H+2)))
        self.fb=C.cast(C.byref(self.fb_buf,2),C.POINTER(C.c_uint16))
        self.chars,self.rows=kernel_font() # retained: renderer stores pointers
        self.mx,self.my=664,236
    def start(self):
        self.assertEqual(self.lib.retro_wb_start(self.scene,self.fb,self.stride*2,self.chars,self.rows,20480),0)
    def pixel(self,x,y):return self.scene[y*W+x]
    def move(self,x,y,buttons=0,ticks=0):
        self.lib.retro_wb_mouse(x-self.mx,y-self.my,buttons,ticks);self.mx,self.my=x,y
    def click(self,x,y,ticks):
        self.move(x,y,1,ticks);self.move(x,y,0,ticks+1)
    def guards(self):
        self.assertEqual((self.buf[0],self.buf[-1],self.fb_buf[0],self.fb_buf[-1]),(SENTINEL,)*4)
        for y in range(H):self.assertEqual(self.fb[y*self.stride+W:(y+1)*self.stride],[SENTINEL]*(self.stride-W))
    def test_workbench_motion_and_usb_report(self):
        self.start();original=C.string_at(self.scene,W*H*2)
        self.assertEqual(self.pixel(0,0),BACKDROP);self.assertEqual(self.pixel(66,90),BLACK);self.assertEqual(self.pixel(228,310),BLACK)
        self.assertEqual(self.fb[236*self.stride+664],BLACK)
        buttons=C.c_uint8(0);event=(C.c_uint32*4)()
        self.assertEqual(self.lib.hid_mouse_report(bytes([0,24,0xfb]),3,C.byref(buttons),event),1)
        self.assertEqual((event[0],event[1],C.c_int32(event[2]).value,event[3]),(2,24,-5,0))
        self.move(self.mx+C.c_int32(event[1]).value,self.my+C.c_int32(event[2]).value,event[3],10)
        self.assertEqual(C.string_at(self.scene,W*H*2),original)
        self.assertEqual(self.fb[236*self.stride+664],self.pixel(664,236))
        self.move(763,563,0,11);self.assertEqual(self.fb[563*self.stride+763],BLACK)
        self.move(36,36,0,12);self.assertEqual(self.fb[563*self.stride+763],BLUE)
        self.assertEqual(C.string_at(self.scene,W*H*2),original);self.guards()
    def test_workbench_close_open_drag_and_menu(self):
        self.start()
        self.click(77,102,10);self.assertEqual(self.pixel(66,90),BLUE)
        self.click(720,145,20);self.click(720,145,30);self.assertEqual(self.pixel(66,90),BLACK)
        self.move(155,102,1,50);self.move(175,132,1,51);self.move(175,132,0,52)
        self.assertEqual(self.pixel(66,90),BLUE);self.assertEqual(self.pixel(86,120),BLACK)
        # Right-button hold selects Workbench -> Close. Release executes.
        self.move(60,44,2,60);self.move(75,90,2,61);self.move(75,90,0,62)
        self.assertEqual(self.pixel(86,120),BLUE)
        # Special -> Reset Layout restores both windows and original positions.
        self.move(280,44,2,70);self.move(300,90,2,71);self.move(300,90,0,72)
        self.assertEqual(self.pixel(66,90),BLACK);self.assertEqual(self.pixel(228,310),BLACK)
        self.click(238,320,80);self.assertEqual(self.pixel(228,310),BLUE)
        self.click(240,200,90);self.click(240,200,100);self.assertEqual(self.pixel(228,310),BLACK)
        self.guards()

if __name__=='__main__':unittest.main()
