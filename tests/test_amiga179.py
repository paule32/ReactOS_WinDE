"""Stage 179: per-drive CWD, command history, real wheel reports and progress."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import pathlib, shutil, subprocess, tempfile, unittest
from test_amiga176 import Cursor176
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Shell179(Cursor176):
    def command(self,s):self.type(s);self.enter()
    def test_drive_switch_remembers_paths(self):
        self.open_shell()
        for name in (b'one.adf',b'two.adf'):
            self.command(b'format '+name);self.lib.result(1)
        self.command(b'cd DF1:/test');self.lib.result(1)
        self.command(b'DF0:');self.assertEqual(self.lib.active_drive179(),0);self.assertEqual(self.lib.argument(),b'one.adf|');self.lib.result(1)
        self.command(b'cd first');self.lib.result(1)
        self.command(b'DF1:');self.assertEqual(self.lib.active_drive179(),1);self.assertEqual(self.lib.argument(),b'two.adf|test');self.lib.result(1)
        self.command(b'mkdir child');self.assertEqual(self.lib.argument(),b'two.adf|test/child');self.lib.result(1)
        self.command(b'DF0:');self.assertEqual(self.lib.argument(),b'one.adf|first');self.lib.result(1)
        self.command(b'DF9:');self.assertEqual(self.lib.active_drive179(),0);self.assertIn(b'not mounted',self.lib.line(self.lib.count()-1))
    def test_virtual_image_namespace297(self):
        self.open_shell()
        self.command(b'format DF0:');self.assertEqual(self.lib.argument(),b'DF0.ADF|');self.lib.result(1)
        self.command(b'format HD0: 16 FFS');self.assertEqual(self.lib.argument(),b'HD0.HDF|16 FFS');self.lib.result(1)
        self.assertEqual(self.lib.active_drive179(),10)
        self.command(b'format DF0: ERASE');self.assertEqual(self.lib.argument(),b'DF0.ADF|ERASE');self.lib.result(1)
        self.command(b'mount /AMIGA/ADF/other.hdf');self.assertEqual(self.lib.argument(),b'other.hdf|:MOUNT');self.lib.result(1)
        self.assertEqual(self.lib.active_drive179(),11)
        self.command(b'format C:');self.assertEqual(self.lib.program(),b'')
        self.command(b'format ../bad.adf');self.assertEqual(self.lib.program(),b'')
        self.command(b'import C:\\INPUT.BIN DF0:/Hello');self.assertEqual(self.lib.argument(),b'DF0.ADF|IHello\x1fC:\\INPUT.BIN');self.lib.result(1)
        self.command(b'export DF0:/Hello C:\\OUT.BIN');self.assertEqual(self.lib.argument(),b'DF0.ADF|EHello\x1fC:\\OUT.BIN');self.lib.result(1)
    def test_history_and_draft(self):
        self.open_shell();self.command(b'echo First');self.command(b'echo second');self.type(b'draft')
        self.key(0x48);self.assertEqual(self.lib.input(),b'echo second');self.key(0x48);self.assertEqual(self.lib.input(),b'echo First')
        self.key(0x50);self.assertEqual(self.lib.input(),b'echo second');self.key(0x50);self.assertEqual(self.lib.input(),b'draft')
    def test_real_wheel_and_progress_frames(self):
        self.open_shell();n=self.lib.slot()
        for i in range(25):self.command(b'echo line')
        x,y,w,h=[self.lib.state(n,i) for i in range(4)];self.move(x+50,y+50)
        end=self.lib.state(n,5);self.assertGreater(end,0);self.lib.wheel179(1);self.assertLess(self.lib.state(n,5),end);self.lib.wheel179(-1);self.assertEqual(self.lib.state(n,5),end)
        self.command(b'format test.adf');self.lib.progress_result179(0);self.assertEqual(self.lib.progress179(),1);self.assertTrue(self.lib.continuation179())
        before=C.string_at(self.scene,800*600*2);self.lib.progress_result179(55);self.assertEqual(self.lib.progress179(),56);self.assertNotEqual(before,C.string_at(self.scene,800*600*2));self.lib.progress_result179(100);self.assertEqual(self.lib.progress179(),101)
        self.lib.result(1);self.assertEqual(self.lib.progress179(),0);self.assertFalse(self.lib.continuation179());self.guards()
@unittest.skipUnless(shutil.which('gcc'),'GCC required')
class Format179(unittest.TestCase):
    def test_sector_counts_and_progress(self):
        with tempfile.TemporaryDirectory() as d:
            exe=pathlib.Path(d)/'format179';k=ROOT/'src/kernel/userland';a=ROOT/'src/userland/amiga'
            subprocess.run(['gcc','-DREDE_DOS_HOST','-O2','-Wall','-Wextra','-Werror',str(ROOT/'src/tests/amiga179_host.c'),*map(str,sorted(k.glob('*.c'))),str(ROOT/'src/native/fat32.c'),str(a/'adf.c'),str(a/'tools.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True,timeout=60)
