"""Exercise the actual text UI command parser and formatter against raw images.
No test touches the user's disk. Sector I/O is injected at the ATA boundary.
"""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C
import shutil
import struct
import tempfile
import unittest
from pathlib import Path
from tests import test_textui30 as tui
from tools.import_file import import_root
from tools.repair_fat import Geometry, read_mirrors, inspect

IO=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_uint32,C.c_void_p)

@unittest.skipUnless(shutil.which('gcc'),'GCC host compiler required')
class DosUI(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        tui.TextUI.setUpClass();cls.lib=tui.TextUI.lib
        cls.lib.textui_dos_attach.argtypes=[C.c_void_p,IO,IO,C.c_uint32]
        cls.lib.textui_dos_attach.restype=None
        cls.lib.textui_dos_set_date.argtypes=[C.c_uint16];cls.lib.textui_dos_set_date.restype=None
    @classmethod
    def tearDownClass(cls):tui.TextUI.tearDownClass()
    event=tui.TextUI.event
    key=tui.TextUI.key
    type=tui.TextUI.type
    mouse=tui.TextUI.mouse
    click=tui.TextUI.click
    cell=tui.TextUI.cell
    row=tui.TextUI.row
    new=tui.TextUI.new
    def setUp(self):
        tui.TextUI.setUp(self)
        self.temp=tempfile.TemporaryDirectory();self.addCleanup(self.temp.cleanup)
        self.path=Path(self.temp.name)/'disk.img'
        self.disk=self.path.open('w+b',buffering=0);self.addCleanup(self.disk.close)
        self.writes=[];self.fail=None;self.corrupt=None;self.capacity=1048576
        self.read_counts={};self.read_fail=None
        self.lib.textui_dos_set_date((2026-1980)*512+12*32+1)
        self.disk.truncate(self.capacity*512)
        @IO
        def read(_,l,b):
            self.read_counts[l]=self.read_counts.get(l,0)+1
            if l>=self.capacity or (self.read_fail and self.read_fail(l)):return -1
            self.disk.seek(l*512);data=self.disk.read(512)
            if len(data)!=512:return -1
            C.memmove(b,data,512);return 0
        @IO
        def write(_,l,b):
            if l>=self.capacity:return -1
            self.writes.append(l)
            if l==self.fail:return -1
            self.disk.seek(l*512);data=C.string_at(b,512)
            if l==self.corrupt:data=bytes([data[0]^1])+data[1:]
            self.disk.write(data);return 0
        self.read_cb,self.write_cb=read,write
        self.attach(self.capacity)
    def tearDown(self):tui.TextUI.tearDown(self)
    def attach(self,n):self.lib.textui_dos_attach(None,self.read_cb,self.write_cb,n)
    def block(self,l):self.disk.seek(l*512);return self.disk.read(512)
    def put(self,l,b):self.disk.seek(l*512);self.disk.write(b)
    def screen(self):return '\n'.join(self.row(y) for y in range(25))
    def open(self):self.key(scan=0x42);self.mouse(79,24);self.assertIn('MS-DOS Prompt',self.row(1))
    def prompt_row(self):return self.row(self.caret//80)
    def cmd(self,text):self.type(text);self.key(13)
    def format(self):self.cmd('format C:');self.assertIn('Confirm>',self.prompt_row());self.cmd('JA');self.assertIn('FORMAT complete',self.screen())
    def verify(self):
        b=self.block(0);self.assertEqual(b,self.block(6));self.assertEqual(b[510:],b'\x55\xaa');self.assertEqual(self.block(1),self.block(7))
        self.assertEqual(struct.unpack_from('<I',self.block(1),488)[0],0xffffffff)
        g=Geometry.read(self.disk);fats=read_mirrors(self.disk,g);self.assertEqual(fats[0],fats[1]);self.assertTrue(inspect(self.disk,g,fats[0],1).valid)
        self.assertEqual(self.writes[-1],0)
        return g
    def test_ui_menu_and_editor_preserved(self):
        self.new();self.type('Grüße');self.click(2,0);self.assertIn('DOS Prompt',self.row(5));self.click(6,5);self.assertIn('MS-DOS Prompt',self.row(1));self.cmd('echo Grüße');self.assertIn('Grüße',self.screen());self.key(27);self.assertIn('MS-DOS Prompt',self.row(1));self.cmd('exit');self.assertIn('Grüße',self.row(5))
    def test_console_inline_prompt_and_clear(self):
        self.open();self.cmd('cls');self.assertEqual(self.row(2).strip(),'C:\\>');self.assertEqual(self.caret,2*80+5)
        self.assertTrue(all(not self.row(y).strip() for y in range(3,24)))
        self.type('echo OK');self.key(13);self.assertEqual(self.row(2).strip(),'C:\\>echo OK');self.assertEqual(self.row(3).strip(),'OK');self.assertEqual(self.row(4).strip(),'C:\\>');self.assertEqual(self.caret,4*80+5)
        self.type('unfinished');self.key(scan=0x4b);self.key(27);self.assertEqual(self.row(4).strip(),'C:\\>');self.assertEqual(self.caret,4*80+5);self.assertEqual(self.row(3).strip(),'OK')
        self.cmd('cls');self.assertEqual(self.row(2).strip(),'C:\\>');self.assertTrue(all(not self.row(y).strip() for y in range(3,24)))
        self.key(scan=0x49);self.assertEqual(self.caret,2*80+5)
        self.key(scan=0x48);self.assertEqual(self.row(2).strip(),'C:\\>cls');self.key(scan=0x48);self.assertEqual(self.row(2).strip(),'C:\\>echo OK');self.key(scan=1);self.assertEqual(self.row(2).strip(),'C:\\>')
        self.click(46,1);self.assertNotIn('MS-DOS Prompt',self.row(1));self.open();self.assertEqual(self.row(2).strip(),'C:\\>')
    def test_console_32_command_history(self):
        self.open();self.cmd('cls')
        for i in range(35):self.cmd(f'echo H{i:02}')
        self.type('draft')
        for i in range(34,2,-1):
            self.key(scan=0x48);self.assertTrue(self.prompt_row().strip().endswith(f'echo H{i:02}'))
        self.key(scan=0x48);self.assertTrue(self.prompt_row().strip().endswith('echo H03'))
        for i in range(4,35):
            self.key(scan=0x50);self.assertTrue(self.prompt_row().strip().endswith(f'echo H{i:02}'))
        self.key(scan=0x50);self.assertTrue(self.prompt_row().strip().endswith('draft'))
        self.key(27);self.assertEqual(self.prompt_row().strip(),'C:\\>')
    def test_console_32_screen_lines(self):
        self.open();self.cmd('cls')
        for i in range(20):self.cmd(f'echo L{i:02}')
        self.assertEqual(self.row(23).strip(),'C:\\>');self.assertEqual(self.row(22).strip(),'L19')
        self.key(scan=0x49);self.assertEqual(self.caret,-1);self.assertEqual(self.row(2).strip(),'C:\\>echo L04');self.assertNotIn('L03',self.screen())
        self.key(scan=0x51);self.assertEqual(self.row(23).strip(),'C:\\>')
        self.key(scan=0x49);self.type('x');self.assertEqual(self.row(23).strip(),'C:\\>x')
    def test_multiline_word_wrap_and_cursor(self):
        self.open();self.cmd('cls')
        first='echo '+('a'*64)+' ';self.type(first+'hello world')
        self.assertIn('C:\\>echo',self.row(2));self.assertIn('hello world',self.row(3))
        self.assertEqual(self.caret//80,3)
        self.key(scan=0x47);self.assertEqual(self.caret,2*80+5)
        self.key(scan=0x4f);self.assertEqual(self.caret//80,3)
        self.key(27);self.assertEqual(self.row(2).strip(),'C:\\>');self.assertFalse(self.row(3).strip())
        self.type('echo '+('x'*300));self.key(13)
        self.assertEqual(self.screen().count('x'),600)
    def test_caret_continuation_and_history(self):
        self.open();self.cmd('cls');self.cmd('echo hallo ^')
        self.assertTrue(self.row(2).strip().endswith('^'));self.assertEqual(self.caret,3*80+1)
        self.cmd('welt');self.assertEqual(self.row(4).strip(),'hallo welt')
        self.key(scan=0x48);self.assertTrue(self.row(5).strip().endswith('^'));self.assertIn('welt',self.row(6));self.key(27)
        self.cmd('echo never ^');self.key(27);self.assertNotIn('never',self.screen())
    def test_sequential_chain(self):
        self.open();self.cmd('cls');self.cmd('echo first && echo second')
        self.assertEqual([self.row(i).strip() for i in range(2,7)],['C:\\>echo first','first','C:\\>echo second','second','C:\\>'])
        self.cmd('echo "a && b"');self.assertIn('"a && b"',self.screen())
        self.cmd('echo never && && echo later');self.assertIn('Invalid command chain',self.screen());self.assertNotIn('never',self.screen())
        self.cmd('cls && echo clean');self.assertEqual(self.row(2).strip(),'C:\\>echo clean')
        self.cmd('format C: && echo unsafe');self.assertIn('Confirm>',self.prompt_row());self.assertNotIn('unsafe',self.screen());self.assertFalse(self.writes);self.key(27)
    def test_dir_echo_chain_real_volume(self):
        self.open();self.format();self.cmd('echo abc > TEST.TXT');self.cmd('cls')
        self.cmd('dir && echo hallo')
        screen=self.screen();self.assertIn('TEST.TXT',screen);self.assertLess(screen.index('Disk free:'),screen.index('C:\\>echo hallo'));self.assertIn('hallo',self.row(self.caret//80-1))
    def test_pipe_passthrough_and_echo(self):
        self.open();self.cmd('cls');self.cmd('echo first | cat | type')
        self.assertEqual([self.row(i).strip() for i in range(2,5)],['C:\\>echo first | cat | type','first','C:\\>'])
        self.cmd('cls');self.cmd('echo first | echo test | cat && echo last')
        self.assertEqual([self.row(i).strip() for i in range(2,7)],['C:\\>echo first | echo test | cat','test','C:\\>echo last','last','C:\\>'])
        self.cmd('echo "a | b" | cat');self.assertIn('"a | b"',self.row(self.caret//80-1))
    def test_pipe_validation_and_format_safety(self):
        self.open();self.cmd('cls');self.cmd('echo never | | cat');self.assertIn('Invalid command chain',self.screen());self.assertNotIn('never',self.screen())
        self.cmd('echo never | format C:');self.assertIn('cannot be piped',self.screen());self.assertNotIn('Confirm>',self.screen());self.assertFalse(self.writes)
    def test_pipe_dir_real_volume(self):
        self.open();self.format();self.cmd('echo abc > TEST.TXT');self.cmd('cls');self.cmd('dir | cat | type')
        self.assertIn('TEST.TXT',self.screen());self.assertIn('Directory used:',self.screen());self.assertIn('Disk free:',self.screen())
        self.cmd('cls');self.cmd('dir | echo test | cat');self.assertNotIn('TEST.TXT',self.screen());self.assertEqual(self.row(3).strip(),'test')
    def test_pipe_overflow_and_reset(self):
        self.open();self.format()
        src=Path(self.temp.name)/'big.txt';src.write_bytes(b'X'*10000)
        import_root(self.path,src,'BIG.TXT');self.cmd('cls')
        self.cmd('type BIG.TXT | cat && echo never')
        self.assertIn('Pipe buffer overflow',self.screen())
        self.assertNotIn('X'*10,self.screen());self.assertNotEqual(self.row(self.caret//80-1).strip(),'never')
        self.cmd('echo recovered | cat');self.assertEqual(self.row(self.caret//80-1).strip(),'recovered')
    def test_pipe_continuation(self):
        self.open();self.cmd('cls');self.cmd('echo one | ^');self.cmd('cat | type')
        self.assertEqual(self.row(self.caret//80-1).strip(),'one')
    def test_chain_across_continuation(self):
        self.open();self.cmd('cls');self.cmd('echo one && ^');self.cmd('echo two')
        self.assertEqual(self.row(3).strip(),'one');self.assertEqual(self.row(5).strip(),'two')
    def test_format_explicit_confirm_and_cancel(self):
        self.open();self.cmd('format c:');self.assertIn('ALL FILES',self.screen());self.assertEqual(self.writes,[]);self.cmd('N');self.assertIn('cancelled',self.screen());self.assertEqual(self.writes,[])
        self.cmd('FORMAT C:');self.key(27);self.assertEqual(self.writes,[]);self.assertIn('cancelled',self.screen())
        self.cmd('FORMAT C:');self.key(13);self.assertEqual(self.writes,[])
    def test_format_raw_and_import_roundtrip(self):
        self.open();self.put(32,b'X'*512);self.put(1000,b'Y'*512);self.put(50000,b'Z'*512)
        self.format();g=self.verify();self.assertEqual(g.spc,8);self.assertEqual(self.block(g.data),bytes(512));self.assertEqual(self.block(50000),b'Z'*512)
        src=Path(self.temp.name)/'hello.txt';src.write_bytes('Grüße aus Thüringen\r\n'.encode('cp1252'))
        import_root(self.path,src,'HELLO.TXT');self.cmd('dir');self.assertIn('HELLO.TXT',self.screen());self.cmd('type hello.txt');self.assertIn('Grüße aus Thüringen',self.screen())
    def test_small_volume_and_file_commands(self):
        self.capacity=131072;self.disk.truncate(self.capacity*512);self.attach(self.capacity);self.open();self.format();g=self.verify();self.assertEqual(g.spc,1)
        self.cmd('mkdir C:\\TEST');self.cmd('echo Grüße > C:\\TEST\\A.TXT');self.cmd('dir C:\\TEST');self.assertIn('A.TXT',self.screen());self.cmd('type C:\\TEST\\A.TXT');self.assertIn('Grüße',self.screen())
        self.cmd('attrib +r C:\\TEST\\A.TXT');self.assertIn('AR--',self.screen());self.cmd('del C:\\TEST\\A.TXT');self.assertIn('operation failed',self.screen());self.cmd('rmdir TEST');self.assertIn('operation failed',self.screen())
        self.cmd('attrib -r TEST\\A.TXT');self.cmd('echo other > TEST\\A.TXT');self.assertIn('Cannot create',self.screen());self.cmd('del TEST\\A.TXT');self.cmd('rmdir TEST');self.cmd('dir');self.assertIn('Directory is empty',self.screen())
    def test_refuse_wrong_drive_partitioned_and_missing(self):
        self.open();self.cmd('format A:');self.cmd('format D:');self.cmd('format C: /Q');self.assertEqual(self.writes,[])
        b=bytearray(512);b[446]=0x80;b[450]=0x0c;b[510:]=b'\x55\xaa';self.put(0,b);self.cmd('format C:');self.assertIn('FORMAT refused',self.screen());self.assertEqual(self.writes,[])
        self.attach(0);self.cmd('format C:');self.assertEqual(self.writes,[])
    def test_recheck_disk_after_confirmation(self):
        self.open();self.cmd('format C:');self.put(0,b'X'*512);self.cmd('YES');self.assertIn('FORMAT FAILED',self.screen());self.assertIn('Phase: Confirmation recheck',self.screen());self.assertIn('Operation: COMPARE',self.screen());self.assertEqual(self.writes,[])
    def test_interrupted_format_not_published_and_retry(self):
        self.open();self.fail=33;self.cmd('format C:');self.cmd('YES');self.assertIn('FORMAT FAILED',self.screen());self.assertIn('Phase: FAT tables',self.screen());self.assertIn('Operation: WRITE',self.screen());self.assertIn('LBA: 33',self.screen());self.assertEqual(self.block(0),bytes(512));self.cmd('dir');self.assertIn('not mounted',self.screen())
        self.fail=None;self.format();self.verify()
    def test_readback_failure_not_success(self):
        self.open();self.corrupt=32;self.cmd('format C:');self.cmd('YES');self.assertIn('FORMAT FAILED',self.screen());self.assertIn('Operation: COMPARE',self.screen());self.assertIn('LBA: 32',self.screen());self.assertEqual(self.block(0),bytes(512))
    def test_reformat_existing_and_history(self):
        self.open();self.format();self.cmd('echo old > OLD.TXT');self.writes.clear();self.cmd('format C:');self.assertEqual(self.writes,[]);self.cmd('yes');self.verify();self.cmd('dir');self.assertIn('Directory is empty',self.screen());self.key(scan=0x48);self.assertIn('C:\\>dir',self.prompt_row())
    def fresh_dir(self,command='dir'):
        self.cmd('cls');self.writes.clear();self.cmd(command);self.assertEqual(self.writes,[]);return self.screen()
    @staticmethod
    def grouped(n):return f'{n:,}'.replace(',','.')+' Bytes'
    def test_dir_metadata_and_space(self):
        import os, datetime
        self.open();self.format();g=Geometry.read(self.disk)
        src=Path(self.temp.name)/'sample.bin';src.write_bytes(b'X'*1234)
        ts=datetime.datetime(2026,12,1,12,0).timestamp();os.utime(src,(ts,ts))
        import_root(self.path,src,'TEST.TXT');self.cmd('mkdir TEST')
        out=self.fresh_dir();self.assertRegex(out,r'2026-12-01  A +TEST\.TXT +1\.234 Bytes');self.assertRegex(out,r'2026-12-01  A +TEST +<DIR>')
        self.assertIn('Directory used: 1.234 Bytes',out);self.assertIn('Disk free:      '+self.grouped((g.count-3)*g.cb),out)
        self.cmd('attrib +r +h +s TEST.TXT');out=self.fresh_dir();self.assertNotIn('TEST.TXT',out)
        out=self.fresh_dir('dir /a');self.assertIn('2026-12-01  ARHS TEST.TXT',out)
        out=self.fresh_dir('dir C:\\ /a');self.assertIn('2026-12-01  ARHS TEST.TXT',out)
        self.cmd('attrib -r -h -s -a TEST.TXT');out=self.fresh_dir();self.assertRegex(out,r'2026-12-01 {7}TEST\.TXT')
        self.cmd('del TEST.TXT');out=self.fresh_dir();self.assertIn('Directory used: 0 Bytes',out);self.assertIn('Disk free:      '+self.grouped((g.count-2)*g.cb),out)
    def test_dir_current_relative_paths(self):
        self.open();self.format();self.cmd('mkdir TEST');self.cmd('cd test');self.assertIn('C:\\TEST>',self.prompt_row())
        self.cmd('echo Hallo > A.TXT');self.cmd('mkdir INNER');out=self.fresh_dir();self.assertRegex(out,r'2026-12-01  A +A\.TXT +7 Bytes');self.assertIn('Directory used: 7 Bytes',out)
        self.cmd('cd INNER');self.assertIn('C:\\TEST\\INNER>',self.prompt_row());self.cmd('echo X > B.TXT');out=self.fresh_dir();self.assertIn('B.TXT',out);self.assertNotIn('A.TXT',out);self.assertIn('Directory used: 3 Bytes',out)
        out=self.fresh_dir('dir ..');self.assertIn('A.TXT',out);self.assertNotIn('B.TXT',out)
        out=self.fresh_dir('dir C:\\');self.assertRegex(out,r'2026-12-01  A +TEST +<DIR>');self.assertIn('Directory used: 0 Bytes',out)
        self.cmd('cd..');self.assertIn('C:\\TEST>',self.prompt_row());self.cmd('cd A.TXT');self.assertIn('Directory not found',self.screen());self.assertIn('C:\\TEST>',self.prompt_row())
        self.cmd('rmdir .');self.assertIn('Cannot remove current directory',self.screen());self.cmd('cd\\');self.assertIn('C:\\>',self.prompt_row())
        self.cmd('cd TEST\\INNER');self.format();self.assertIn('C:\\>',self.prompt_row());self.assertIn('Directory is empty',self.fresh_dir())
    def test_dir_wildcards(self):
        self.open();self.format()
        for name in ('ABC.TXT','ADC.TXT','ABCD.EXE','README'):
            self.cmd('echo X > '+name)
        self.cmd('mkdir TEST')
        out=self.fresh_dir('dir a?c.txt');self.assertIn('ABC.TXT',out);self.assertIn('ADC.TXT',out);self.assertNotIn('ABCD.EXE',out);self.assertIn('Directory used: 6 Bytes',out)
        out=self.fresh_dir('dir *.*');self.assertIn('README',out);self.assertIn('<DIR>',out);self.assertIn('Directory used: 12 Bytes',out)
        out=self.fresh_dir('dir *.exe | cat');self.assertIn('ABCD.EXE',out);self.assertNotIn('ABC.TXT',out);self.assertIn('Directory used: 3 Bytes',out)
        out=self.fresh_dir('dir Z*');self.assertIn('No matching files',out);self.assertIn('Directory used: 0 Bytes',out)
        self.cmd('cd TEST');self.cmd('echo X > INNER.TXT')
        out=self.fresh_dir('dir ..\\*.txt');self.assertIn('ABC.TXT',out);self.assertNotIn('INNER.TXT',out)
        out=self.fresh_dir('dir C:\\TEST\\*.txt');self.assertIn('INNER.TXT',out);self.assertNotIn('ABC.TXT',out)
        out=self.fresh_dir('dir C:\\*\\*.txt');self.assertIn('Invalid C: path',out)
        self.cmd('del *.TXT');self.assertIn('Invalid C: path',self.screen())

    def test_dir_unknown_date_and_stale_fsinfo(self):
        self.open();self.format();g=Geometry.read(self.disk);self.lib.textui_dos_set_date(0)
        self.cmd('echo X > OLD.TXT');b=bytearray(self.block(1));struct.pack_into('<I',b,488,0);self.put(1,b);self.put(7,b)
        # A bad cluster is not available; the reserved high nibble of a free entry is ignored.
        for l in (g.reserved,g.reserved+g.spf):
            b=bytearray(self.block(l));struct.pack_into('<II',b,4*4,0x0ffffff7,0xf0000000);self.put(l,b)
        out=self.fresh_dir();self.assertRegex(out,r'----------  A +OLD\.TXT +3 Bytes');self.assertIn('Directory used: 3 Bytes',out);self.assertIn('Disk free:      '+self.grouped((g.count-3)*g.cb),out)
    def test_dir_free_space_over_4g(self):
        self.capacity=16777216;self.disk.truncate(self.capacity*512);self.attach(self.capacity);self.open();self.format();g=Geometry.read(self.disk)
        expected=(g.count-1)*g.cb;self.assertGreater(expected,2**32);out=self.fresh_dir();self.assertIn('Directory used: 0 Bytes',out);self.assertIn('Disk free:      '+self.grouped(expected),out)
    def test_dir_io_errors(self):
        self.open();self.format();g=Geometry.read(self.disk)
        self.read_fail=lambda l:l==g.data
        out=self.fresh_dir();self.assertIn('Directory or disk read error; total unavailable.',out);self.assertNotIn('Directory used:',out)
        self.read_counts.clear();self.read_fail=lambda l:l==g.reserved and self.read_counts[l]>=2
        out=self.fresh_dir();self.assertIn('Directory used: 0 Bytes',out);self.assertIn('Disk free:      unavailable (FAT read error).',out)
    def test_dir_long_chain_complete_total(self):
        self.capacity=131072;self.disk.truncate(self.capacity*512);self.attach(self.capacity);self.open();self.format();g=Geometry.read(self.disk)
        src=Path(self.temp.name)/'sample.bin';src.write_bytes(b'X'*1234);import_root(self.path,src,'FIRST.TXT')
        # 2051 live entries (including FIRST.TXT), spanning 129 directory clusters.
        # The old 2048-entry cutoff must not truncate the directory total.
        chain=[2]+list(range(6,134));fats=read_mirrors(self.disk,g);fat=bytearray(fats[0])
        for i,c in enumerate(chain):struct.pack_into('<I',fat,c*4,chain[i+1] if i+1<len(chain) else 0xfffffff)
        for k in (1,2):self.disk.seek(g.fat_offset(k));self.disk.write(fat)
        first=self.block(g.data)[:32];ordinal=0
        for c in chain:
            block=bytearray(512)
            for i in range(16):
                if ordinal==0:block[i*32:(i+1)*32]=first
                elif ordinal<=2050:
                    e=bytearray(32);e[:11]=f'F{ordinal:07d}TXT'.encode('ascii');e[11]=32;block[i*32:(i+1)*32]=e
                ordinal+=1
            self.put(g.data+(c-2)*g.spc,block)
        out=self.fresh_dir();self.assertIn('F0002050.TXT',out);self.assertIn('Directory used: 1.234 Bytes',out);self.assertIn('Long listing:',out)
        self.assertIn('Disk free:      '+self.grouped((g.count-len(chain)-3)*g.cb),out)
    def test_dir_corrupt_cycle(self):
        self.capacity=131072;self.disk.truncate(self.capacity*512);self.attach(self.capacity);self.open();self.format();g=Geometry.read(self.disk)
        b=bytearray(512)
        for i in range(16):b[i*32:i*32+11]=f'F{i:07d}TXT'.encode();b[i*32+11]=32
        self.put(g.data,b)
        for l in (g.reserved,g.reserved+g.spf):
            b=bytearray(self.block(l));struct.pack_into('<I',b,8,2);self.put(l,b)
        out=self.fresh_dir();self.assertIn('total unavailable',out);self.assertNotIn('Directory used:',out)
    def test_registry_exclusion_and_target(self):
        src=(tui.ROOT/'src/kernel/wm/nativebridge.asm').read_text();boot=src[src.index('native_boot:'):src.index('native_save:')];self.assertLess(boot.index('rep stosd'),boot.index('cmp dword [BI+BI_TARGET],BOOT_TARGET_TEXTUI'));self.assertLess(boot.index('je .done'),boot.index('call [NATIVE_BASE+8]'))
        dos=(tui.ROOT/'src/native/textui/dos.inc').read_text();self.assertIn('(ata_disk){0x1f0,0x3f6,1,1,0}',dos)
