"""Stage 176: cursor navigation, explicit mount, real FAT32 and OFS driver."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import pathlib
import shutil
import subprocess
import tempfile
import unittest
import test_amiga174 as old
ROOT=pathlib.Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('gcc'),'GCC required')
class FatAdf176(unittest.TestCase):
    def test_real_supervisor_and_adf(self):
        with tempfile.TemporaryDirectory() as d:
            exe=pathlib.Path(d)/'amiga176';k=ROOT/'src/kernel/userland';n=ROOT/'src/native';a=ROOT/'src/userland/amiga'
            subprocess.run(['gcc','-DREDE_DOS_HOST','-O2','-Wall','-Wextra','-Werror',str(ROOT/'src/tests/amiga176_fat_host.c'),*map(str,sorted(k.glob('*.c'))),str(n/'fat32.c'),str(a/'adf.c'),str(a/'tools.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=60)

class Cursor176(old.Workbench174):
    def key(self,scan,ascii=0,flags=2):
        self.lib.retro_wb_key(scan,ascii,flags);self.lib.dispatch()
    def open_shell(self):
        self.start();self.lib.activate();self.click(130,200,10);self.assertGreaterEqual(self.lib.slot(),0)
    def test_caret_insert_delete_home_end_and_keypad(self):
        self.open_shell();self.type(b'abcde');self.assertEqual(self.lib.caret(),5)
        self.key(0x4b);self.key(0x4b);self.type(b'X');self.assertEqual(self.lib.input(),b'abcXde');self.assertEqual(self.lib.caret(),4)
        self.key(0x53);self.assertEqual(self.lib.input(),b'abcXe');self.key(14,8,0);self.assertEqual(self.lib.input(),b'abce')
        self.key(0x47);self.assertEqual(self.lib.caret(),0);self.key(0x4b);self.assertEqual(self.lib.caret(),0)
        self.key(0x4f);self.assertEqual(self.lib.caret(),4);self.key(0x4f,ord('1'),0);self.assertEqual(self.lib.input(),b'abce1');self.key(0x4d);self.assertEqual(self.lib.caret(),5)
        self.key(0x4b,0,3);self.assertEqual(self.lib.caret(),5);self.guards()
    def test_wrapped_input_navigation(self):
        self.open_shell();cols=self.lib.cols();self.type(b'x'*(cols*2));self.assertEqual(self.lib.caret(),cols*2)
        self.key(0x48);self.assertEqual(self.lib.caret(),cols);self.key(0x50);self.assertEqual(self.lib.caret(),cols*2)
        self.key(0x47);self.assertEqual(self.lib.caret(),0);self.key(0x50);self.assertEqual(self.lib.caret(),cols)
        self.key(0x4f);self.assertEqual(self.lib.caret(),cols*2);self.assertEqual(len(self.lib.input()),cols*2);self.guards()
    def test_usb_navigation_and_viewport_follows_caret(self):
        self.open_shell();n=self.lib.slot();self.lib.reset_hid();self.lib.usb_key.argtypes=[C.c_void_p,C.c_uint32]
        x,y,w,h=[self.lib.state(n,i) for i in range(4)]
        self.move(x+w-10,y+h-10,1,100);self.move(x+170,y+100,1,101);self.move(x+170,y+100,0,102)
        cols=self.lib.cols();self.assertLess(cols,30)
        self.type(b'x'*200);end=self.lib.state(n,5);self.assertGreater(end,0)
        def usb(usage,t):
            self.lib.usb_key(bytes([0,0,usage,0,0,0,0,0]),t);self.lib.usb_key(bytes(8),t+1)
        usb(80,200);self.assertEqual(self.lib.caret(),199)
        usb(82,210);self.assertEqual(self.lib.caret(),199-cols)
        usb(74,220);self.assertEqual(self.lib.caret(),0);self.assertEqual(self.lib.state(n,5),0)
        usb(77,230);self.assertEqual(self.lib.caret(),200);self.assertEqual(self.lib.state(n,5),end)
        usb(75,240);self.assertLess(self.lib.state(n,5),end);usb(78,250);self.assertEqual(self.lib.state(n,5),end)
        self.guards()
    def test_mount_state_and_drive_paths(self):
        self.open_shell();self.type(b'mkdir Tools');self.enter();self.assertEqual(self.lib.program(),b'');self.assertIn(b'SYS: is read-only',self.lib.line(self.lib.count()-1))
        self.type(b'format C:\\test.adf');self.enter();self.assertEqual(self.lib.argument(),b'test.adf|');self.lib.result(1)
        self.type(b'cd DF0:Tools');self.enter();self.assertEqual(self.lib.argument(),b'test.adf|:CD/Tools');self.lib.result(1)
        self.type(b'mount bad.adf');self.enter();self.assertEqual(self.lib.argument(),b'bad.adf|:MOUNT');self.lib.result(0)
        self.type(b'mkdir Graphics');self.enter();self.assertEqual(self.lib.argument(),b'test.adf|Tools/Graphics');self.lib.result(1)
        self.type(b'dir DF0:');self.enter();self.assertEqual(self.lib.argument(),b'test.adf|');self.lib.result(1)
        self.type(b'unmount');self.enter();self.type(b'dir');self.enter();self.assertEqual(self.lib.program(),b'DIR.EXE');self.assertEqual(self.lib.argument(),b':SYS');self.lib.result(1)
