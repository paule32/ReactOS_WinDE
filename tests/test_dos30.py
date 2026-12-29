"""Exercise the actual text UI command parser and formatter against raw images.
No test touches the user's disk. Sector I/O is injected at the ATA boundary.
"""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import shutil
import struct
import tempfile
import unittest
from pathlib import Path
import test_textui30 as tui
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
    def test_errorlevel_condition_and_display(self):
        self.open()
        self.cmd('IF ERRORLEVEL 1 (ECHO wrong) ELSE (ECHO initial-zero)')
        self.assertIn('initial-zero', [self.row(y).strip() for y in range(25)])
        self.cmd('MISSING.EXE')
        self.cmd('IF ERRORLEVEL 1 ECHO classic')
        self.cmd('IF NOT ERRORLEVEL 2 ECHO inverted')
        self.cmd('IF ERRORLEVEL > 0 (ECHO comparison) ELSE (ECHO wrong)')
        self.cmd('ECHO %errorlevel%')
        self.cmd('ERRORLEVEL')
        rows=[self.row(y).strip() for y in range(25)]
        for expected in ('classic','inverted','comparison'):
            self.assertIn(expected, rows)
        self.assertNotIn('wrong', rows)
        self.assertEqual(rows.count('1'), 2)
        self.cmd('IF ERRORLEVEL 4294967296 ECHO out-of-range')
        self.assertIn('Usage: IF', self.screen())

    def test_batch_echo_if_and_goto(self):
        self.open()
        self.format()
        source=Path(self.temp.name)/'check.bat'
        source.write_bytes(b'@ECHO OFF\r\n'
                           b'IF ERRORLEVEL > 0 ( GOTO ERROR ) ELSE ( GOTO OK )\r\n'
                           b'GOTO MISSING\r\n'
                           b':ERROR\r\nECHO failure-%ERRORLEVEL%\r\nGOTO END\r\n'
                           b':OK\r\nECHO success-%ERRORLEVEL%\r\n'
                           b':END\r\nECHO ON\r\nECHO visible-line\r\n'
                           b'@ECHO OFF\r\n\tECHO hidden-line\r\nEXIT /B\r\nECHO unreachable')
        import_root(self.path, source, 'CHECK.BAT')
        self.cmd('cls')
        self.cmd('C:/CHECK.BAT')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertIn('success-0', rows)
        self.assertIn('C:\\>ECHO visible-line', rows)
        self.assertIn('visible-line', rows)
        self.assertIn('hidden-line', rows)
        self.assertNotIn('C:\\>ECHO hidden-line', rows)
        self.assertNotIn('C:\\>@ECHO OFF', rows)
        self.assertNotIn('unreachable', self.screen())
        self.assertNotIn('label not found', self.screen())

        self.cmd('cls')
        self.cmd('MISSING.EXE')
        self.cmd('check.bat')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertIn('failure-1', rows)
        self.assertNotIn('success-0', rows)
        self.cmd('ERRORLEVEL')
        self.assertEqual(self.row(self.caret//80-1).strip(), '1')

    def test_batch_call_arguments_and_exit_code(self):
        self.open()
        self.format()
        scripts={
            'MAIN.BAT': ('@ECHO OFF\r\n'
                         'ECHO parent=%1\r\n'
                         'CALL "C:/CHILD.BAT" 1 2 3 4 5 6 7 8 %2\r\n'
                         'IF ERRORLEVEL = 16 ECHO child-code=%ERRORLEVEL%\r\n'
                         'ECHO parent-after=%1\r\n'
                         'EXIT /B'),
            'CHILD.BAT': ('ECHO args=%1,%2,%3,%4,%5,%6,%7,%8,%9\n'
                          'CALL LEAF.BAT %9\n'
                          'ECHO leaf-code=%ERRORLEVEL%\n'
                          'ECHO child-after=%1\n'
                          'EXIT /B 16 && ECHO unreachable'),
            'LEAF.BAT': ('ECHO leaf=[%1],[%2]\nEXIT /B 7'),
        }
        for name, script in scripts.items():
            source=Path(self.temp.name)/name
            source.write_bytes(script.encode('ascii'))
            import_root(self.path, source, name)

        self.cmd('cls')
        self.cmd('CALL MAIN.BAT outer "two words"')
        rows=[self.row(y).strip() for y in range(25)]
        for expected in ('parent=outer','args=1,2,3,4,5,6,7,8,"two words"',
                         'leaf=["two words"],[]','leaf-code=7','child-after=1',
                         'child-code=16','parent-after=outer'):
            self.assertIn(expected, rows)
        self.assertNotIn('unreachable', self.screen())
        self.cmd('ERRORLEVEL')
        self.assertEqual(self.row(self.caret//80-1).strip(), '16')

        self.cmd('cls')
        self.cmd('main.bat direct "next value"')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertIn('parent-after=direct', rows)
        self.assertIn('leaf=["next value"],[]', rows)

    def test_batch_call_failures_resume_caller(self):
        self.open()
        self.format()
        scripts={
            'CHECK.BAT': ('@ECHO OFF\nCALL ABSENT.BAT\nECHO missing=%ERRORLEVEL%\n'
                          'CALL LOOP.BAT\nECHO depth=%ERRORLEVEL%\n'
                          'CALL BADCODE.BAT\nECHO returned=%ERRORLEVEL%'),
            'LOOP.BAT': 'CALL LOOP.BAT',
            'BADCODE.BAT': 'EXIT /B 4294967296\nECHO invalid=%ERRORLEVEL%\nEXIT /B 255',
        }
        for name, script in scripts.items():
            source=Path(self.temp.name)/name
            source.write_bytes(script.encode('ascii'))
            import_root(self.path, source, name)

        self.cmd('cls')
        self.cmd('CHECK.BAT')
        rows=[self.row(y).strip() for y in range(25)]
        for expected in ('missing=2','Batch CALL nesting limit reached.','depth=1',
                         'Usage: EXIT /B [code]','invalid=1','returned=255'):
            self.assertIn(expected, rows)
        self.cmd('ERRORLEVEL')
        self.assertEqual(self.row(self.caret//80-1).strip(), '255')

    def test_batch_shift_refills_and_empties_slots(self):
        self.open()
        self.format()
        source=Path(self.temp.name)/'shift.bat'
        script=['@ECHO OFF', 'ECHO initial=[%1],[%9]',
                'SHIFT', 'ECHO shifted=[%1],[%9]',
                'SHIFT', 'ECHO twice=[%1],[%9]']
        script+=['SHIFT']*8
        script+=['ECHO last=[%1],[%9]', 'SHIFT', 'ECHO empty=[%1],[%9]',
                 'SHIFT', 'ECHO still-empty=[%1],[%9]']
        source.write_bytes('\r\n'.join(script).encode('ascii'))
        import_root(self.path, source, 'SHIFT.BAT')

        self.cmd('cls')
        self.cmd('SHIFT.BAT A B C D E F G H I "J value" K')
        rows=[self.row(y).strip() for y in range(25)]
        for expected in ('initial=[A],[I]', 'shifted=[B],["J value"]',
                         'twice=[C],[K]', 'last=[K],[]', 'empty=[],[]',
                         'still-empty=[],[]'):
            self.assertIn(expected, rows)

    def test_batch_shift_is_local_to_each_call(self):
        self.open()
        self.format()
        scripts={
            'OUTER.BAT': ('@ECHO OFF\nSHIFT\nCALL INNER.BAT 1 2 3 4 5 6 7 8 9 %9\n'
                          'ECHO restored=[%1],[%9]\nSHIFT\n'
                          'ECHO parent-next=[%1],[%9] return=%ERRORLEVEL%\nEXIT /B'),
            'INNER.BAT': ('SHIFT\nECHO child-next=[%1],[%9]\n'
                          'SHIFT\nECHO child-end=[%9]\nEXIT /B 16'),
        }
        for name, script in scripts.items():
            source=Path(self.temp.name)/name
            source.write_bytes(script.encode('ascii'))
            import_root(self.path, source, name)

        self.cmd('cls')
        self.cmd('CALL OUTER.BAT A B C D E F G H I "J value" K')
        rows=[self.row(y).strip() for y in range(25)]
        for expected in ('child-next=[2],["J value"]', 'child-end=[]',
                         'restored=[B],["J value"]', 'parent-next=[C],[K] return=16'):
            self.assertIn(expected, rows)

    def test_shift_loop_with_string_comparison(self):
        self.open()
        self.format()
        source=Path(self.temp.name)/'iterate.bat'
        source.write_bytes(b'@ECHO OFF\n:WEITER\nIF "%1"=="" GOTO ENDE\n'
                           b'ECHO item=[%1]\nSHIFT\nGOTO WEITER\n'
                           b':ENDE\nIF NOT "a"=="A" ECHO case-sensitive\nEXIT /B 22')
        import_root(self.path,source,'ITERATE.BAT')
        self.cmd('cls')
        self.cmd('CALL ITERATE.BAT A B C D E F G H I "J value" K')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('item=')],
                         [f'item=[{x}]' for x in [*'ABCDEFGHI','"J value"','K']])
        self.assertIn('case-sensitive',rows)
        self.cmd('ERRORLEVEL')
        self.assertEqual(self.row(self.caret//80-1).strip(),'22')

    def test_set_cd_path_and_undefined_variables(self):
        self.open()
        self.format()
        self.cmd('mkdir TURBO')
        self.cmd('mkdir TURBO/BIN')
        self.cmd('cd TURBO/BIN')
        self.cmd('SET fromcd=%CD%')
        self.cmd('ECHO ECHO path-hit > CHECK.BAT')
        self.cmd('cd C:/')
        self.cmd('cls')
        self.cmd('SET var1=E:\\MIL')
        self.cmd('SET var2=D:\\EMIL')
        self.cmd('SET PATH=C:\\TEST')
        self.cmd('SET PATH=%PATH%;%var1%;%var2%')
        self.cmd('ECHO %PATH%')
        self.assertEqual(self.row(self.caret//80-1).strip(),'C:\\TEST;E:\\MIL;D:\\EMIL')
        self.cmd('SET PATH=%PATH%;%fromcd%')
        self.cmd('CALL CHECK.BAT')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertIn('path-hit',rows)
        self.cmd('SET PATH=Z:\\INVALID')
        self.assertIn('Invalid PATH entry.',self.screen())
        self.cmd('CALL CHECK.BAT')
        self.assertEqual(self.row(self.caret//80-1).strip(),'path-hit')
        self.cmd('SET var="voll"')
        self.cmd('ECHO %VAR%')
        self.assertEqual(self.row(self.caret//80-1).strip(),'"voll"')
        self.cmd('SET var=')
        self.cmd('ECHO %var%')
        self.assertEqual(self.row(self.caret//80-1).strip(),'')
        self.cmd('ECHO %CD%')
        self.assertEqual(self.row(self.caret//80-1).strip(),'C:\\')
        self.cmd('SET PATH=')
        self.cmd('CALL CHECK.BAT')
        self.assertIn('Batch file not found',self.screen())
        self.cmd('ERRORLEVEL')
        self.assertEqual(self.row(self.caret//80-1).strip(),'2')

    def test_for_prompt_and_batch(self):
        self.open()
        self.format()
        self.cmd('cls')
        self.cmd('SET ITEMS=one "two words"')
        self.cmd('FOR %i IN (%ITEMS%) DO ECHO item=[%i]')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('item=')],
                         ['item=[one]','item=["two words"]'])
        source=Path(self.temp.name)/'for.bat'
        source.write_bytes(b'@ECHO OFF\nFOR %%i IN (A B) DO FOR %%j IN (1 2) DO ECHO pair=%%i%%j\n'
                           b'FOR %%i IN (A B) DO PAUSE >nul:\nECHO loop-finished')
        import_root(self.path,source,'FOR.BAT')
        self.cmd('cls')
        self.cmd('FOR.BAT')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('pair=')],
                         ['pair=A1','pair=A2','pair=B1','pair=B2'])
        self.assertNotIn('loop-finished',self.screen())
        self.assertNotIn('press any key',self.screen())
        self.key('x')
        self.assertNotIn('loop-finished',self.screen())
        self.key('y')
        self.assertIn('loop-finished',self.screen())
        self.assertEqual(self.prompt_row().strip(),'C:\\>')

    def test_for_path_modifiers_in_batch_with_quotes_and_relative_paths(self):
        self.open()
        self.format()
        self.cmd('mkdir WORK')
        self.cmd('mkdir WORK\\SUB')
        self.cmd('cd WORK\\SUB')
        script=Path(self.temp.name)/'mods.bat'
        script.write_bytes(
            b'@ECHO OFF\n'
            b'FOR %%A IN ("Berichte\\Umsatz Q4.TXT" "..\\LOG\\Ausgabe.log" c:/DATEN/./ONE.TXT) DO ECHO full=[%%~fA]\n'
            b'FOR %%A IN ("Berichte\\Umsatz Q4.TXT" ..\\LOG\\Ausgabe.log \\README.TXT) DO ECHO path=[%%~dpA]\n'
            b'FOR %%A IN ("Berichte\\Umsatz Q4.TXT" "..\\LOG\\Ausgabe.log" \\README) DO ECHO name=[%%~nxA]\n')
        import_root(self.path,script,'MODS.BAT')
        self.cmd('cls')
        self.cmd('C:\\MODS.BAT')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('full=')],
                         ['full=[C:\\WORK\\SUB\\Berichte\\Umsatz Q4.TXT]',
                          'full=[C:\\WORK\\LOG\\Ausgabe.log]', 'full=[C:\\DATEN\\ONE.TXT]'])
        self.assertEqual([row for row in rows if row.startswith('path=')],
                         ['path=[C:\\WORK\\SUB\\Berichte\\]', 'path=[C:\\WORK\\LOG\\]', 'path=[C:\\]'])
        self.assertEqual([row for row in rows if row.startswith('name=')],
                         ['name=[Umsatz Q4.TXT]', 'name=[Ausgabe.log]', 'name=[README]'])

    def test_for_path_modifiers_with_recursive_directories_and_for_f_tokens(self):
        self.open()
        self.format()
        self.cmd('mkdir ARCHIV')
        self.cmd('mkdir ARCHIV\\DATEN1')
        self.cmd('cd ARCHIV')
        self.cmd('cls')
        self.cmd('FOR /D /R %A IN (DATEN*) DO ECHO dir=[%~DPA] name=[%~nxA]')
        self.cmd('FOR /F "tokens=1,2 delims=," %A IN ("label,.\\logs\\notes.txt") DO ECHO token=[%~nxB]')
        self.cmd('FOR %A IN (C:ABS.TXT) DO ECHO drive=[%~FA]')
        self.cmd('FOR %A IN (..\\ "") DO ECHO parent=[%~fA] leaf=[%~nxA]')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertIn('dir=[C:\\ARCHIV\\] name=[DATEN1]',rows)
        self.assertIn('token=[notes.txt]',rows)
        self.assertIn('drive=[C:\\ARCHIV\\ABS.TXT]',rows)
        self.assertEqual([row for row in rows if row.startswith('parent=')],
                         ['parent=[C:\\] leaf=[]', 'parent=[] leaf=[]'])

    def test_for_metadata_modifiers_in_batch_read_fat_entries(self):
        self.open()
        self.format()
        self.cmd('mkdir ARCHIV')
        self.cmd('echo DATA > TEST.TXT')
        self.cmd('ATTRIB +H +R +S TEST.TXT')
        self.lib.textui_dos_set_date(0)
        self.cmd('echo OLD > OLD.TXT')
        geometry=Geometry.read(self.disk)
        root=bytearray(self.block(geometry.data))
        date=(2026-1980)<<9 | 12<<5 | 29
        clock=14<<11 | 37<<5 | 28//2
        stamped=set()
        for offset in range(0,len(root),32):
            name=bytes(root[offset:offset+11])
            if name in (b'TEST    TXT', b'ARCHIV     '):
                struct.pack_into('<HH',root,offset+22,clock,date)
                stamped.add(name)
        self.assertEqual(stamped,{b'TEST    TXT', b'ARCHIV     '})
        self.put(geometry.data,root)
        script=Path(self.temp.name)/'stats.bat'
        script.write_bytes(b'@ECHO OFF\nFOR %%A IN ("TEST.TXT" ARCHIV OLD.TXT MISSING.TXT) DO '
                           b'ECHO %%~nxA [%%~zA] [%%~tA] [%%~aA]\n'
                           b'FOR %%A IN ("TEST.TXT" ARCHIV OLD.TXT MISSING.TXT) DO '
                           b'ECHO combined=[%%~ftzaA]\n'
                           b'FOR /F "tokens=1,2 delims=," %%Y IN ("unrelated,TEST.TXT") DO '
                           b'ECHO tokens=[%%~aZZ] path=[%%~DPnxZ]\n')
        import_root(self.path,script,'STATS.BAT')
        self.cmd('cls')
        self.writes.clear()
        self.cmd('STATS.BAT')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertIn('TEST.TXT [6] [2026-12-29 14:37:28] [-rahs]',rows)
        self.assertIn('ARCHIV [0] [2026-12-29 14:37:28] [d-a--]',rows)
        self.assertIn('OLD.TXT [5] [] [--a--]',rows)
        self.assertIn('MISSING.TXT [] [] []',rows)
        self.assertIn('combined=[C:\\TEST.TXT 2026-12-29 14:37:28 6 -rahs]',rows)
        self.assertIn('combined=[C:\\ARCHIV 2026-12-29 14:37:28 0 d-a--]',rows)
        self.assertIn('combined=[C:\\OLD.TXT 5 --a--]',rows)
        self.assertIn('combined=[C:\\MISSING.TXT]',rows)
        self.assertIn('tokens=[-rahs 6] path=[C:\\ TEST.TXT]',rows)
        self.assertEqual(self.writes,[])

    def test_for_metadata_modifiers_at_prompt_cover_root_and_unmounted_volume(self):
        self.open()
        self.cmd('cls')
        self.cmd('FOR %A IN (C:\\MISSING.TXT) DO ECHO unmounted=[%~zA/%~tA/%~aA]')
        self.cmd('FOR %A IN (C:\\MISSING.TXT) DO ECHO combined=[%~TZafA]')
        self.assertIn('unmounted=[//]',self.screen())
        self.assertIn('combined=[C:\\MISSING.TXT]',self.screen())
        self.assertNotIn('not mounted',self.screen())
        self.format()
        self.cmd('cls')
        self.cmd('FOR %A IN (C:\\) DO ECHO root=[%~ZA] [%~TA] [%~AA]')
        self.assertIn('root=[0] [] [d----]',self.screen())

    def test_for_l_ranges_and_integer_boundaries(self):
        self.open()
        self.cmd('SET LIMIT=10')
        cases=[
            ('1,1,%LIMIT%', list(range(1,11))),
            ('10, -2, 2', [10,8,6,4,2]),
            ('-2,+3,6', [-2,1,4]),
            ('4,2,1', []),
            ('-1,-1,3', []),
            ('7,-3,7', [7]),
            ('2147483646,1,2147483647', [2147483646,2147483647]),
            ('-2147483647,-1,-2147483648', [-2147483647,-2147483648]),
            ('-2147483648,2147483647,2147483647', [-2147483648,-1,2147483646]),
            ('2147483647,-2147483648,-2147483648', [2147483647,-1]),
        ]
        for bounds, expected in cases:
            with self.subTest(bounds=bounds):
                self.cmd('cls')
                self.cmd(f'FOR /l %i IN ({bounds}) DO ECHO number=%i')
                rows=[self.row(y).strip() for y in range(25)]
                self.assertEqual([row for row in rows if row.startswith('number=')],
                                 [f'number={value}' for value in expected])

    def test_for_l_invalid_range_and_iteration_limit(self):
        self.open()
        for bounds in ('1,0,10','1,1','1,1,10,20','1,,10','1,no,10',
                       '2147483648,1,10','1,-2147483649,10','1,2,+'):
            with self.subTest(bounds=bounds):
                self.cmd('cls')
                self.cmd(f'FOR /L %i IN ({bounds}) DO ECHO unexpected')
                rows=[self.row(y).strip() for y in range(25)]
                self.assertNotIn('unexpected',rows)
                self.assertIn('FOR /L needs (start,step,end)',self.screen())
                self.cmd('ERRORLEVEL')
                self.assertEqual(self.row(self.caret//80-1).strip(),'1')
        self.cmd('cls')
        self.cmd('FOR /L %i IN (1,1,2147483647) DO SET LAST=%i')
        self.assertIn('FOR execution limit reached.',self.screen())
        self.cmd('ECHO %LAST%')
        self.assertEqual(self.row(self.caret//80-1).strip(),'1024')

    def test_for_l_batch_arguments_call_and_pause(self):
        self.open()
        self.format()
        scripts={
            'RANGE.BAT': ('@ECHO OFF\nFOR /L %%i IN (%1,1,%2) DO CALL NUM.BAT %%i\n'
                          'ECHO range-complete'),
            'NUM.BAT': ('ECHO number=%1\nIF "%1"=="3" PAUSE >nul:\nEXIT /B 0'),
        }
        for name, script in scripts.items():
            source=Path(self.temp.name)/name
            source.write_bytes(script.encode('ascii'))
            import_root(self.path,source,name)
        self.cmd('cls')
        self.cmd('CALL RANGE.BAT 2 4')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('number=')],
                         ['number=2','number=3'])
        self.assertNotIn('range-complete',rows)
        self.key('x')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('number=')],
                         ['number=2','number=3','number=4'])
        self.assertIn('range-complete',rows)

    def test_for_f_tokens_ranges_and_delimiters(self):
        self.open()
        self.format()
        files={
            'DATA.CSV': (b';comment\r\n\r\n'
                         b'zero,one,two,three,remaining text,and commas\r\n'
                         b'only,second\nignored'),
            'READ.BAT': (b'@ECHO OFF\n'
                         b'FOR /F "tokens=2,4 delims=," %%A IN (C:\\DATA.CSV) DO ECHO pair=[%%A],[%%B]\n'
                         b'FOR /F "delims=, tokens=1,3-4,*" %%a IN (DATA.CSV) DO ECHO selected=[%%a],[%%b],[%%c],[%%d]'),
        }
        for name, data in files.items():
            source=Path(self.temp.name)/name
            source.write_bytes(data)
            import_root(self.path,source,name)
        self.cmd('cls')
        self.cmd('READ.BAT')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('pair=')],
                         ['pair=[one],[three]','pair=[second],[]'])
        self.assertEqual([row for row in rows if row.startswith('selected=')],
                         ['selected=[zero],[two],[three],[remaining text,and commas]',
                          'selected=[only],[],[],[]','selected=[ignored],[],[],[]'])
        self.cmd('FOR /F "delims=," %i IN (DATA.CSV) DO ECHO first=[%i]')
        self.assertIn('first=[zero]',self.screen())

    def test_for_f_whole_lines_and_streaming(self):
        self.open()
        self.format()
        records=[b'x'*505+b',alpha']+[b'x'*500+b','+f'row{i}'.encode('ascii') for i in range(1,45)]
        files={
            'STREAM.TXT': b'\r\n'.join(records),
            'WHOLE.TXT': b'\r\n  two words  \r\nfirst second\nlast',
            'SPLIT.TXT': b'\t  alpha ;; beta tail\r\n;comment\n',
            'LEFT.TXT': b'left\x1aignored',
            'RIGHT.TXT': b'right',
        }
        self.assertGreater(len(files['STREAM.TXT']),16*1024)
        for name, data in files.items():
            source=Path(self.temp.name)/name
            source.write_bytes(data)
            import_root(self.path,source,name)
        self.cmd('cls')
        self.cmd('FOR /F "usebackq delims=" %i IN ("WHOLE.TXT") DO ECHO line=[%i]')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('line=')],
                         ['line=[  two words  ]','line=[first second]','line=[last]'])
        self.cmd('FOR /F %i IN (SPLIT.TXT) DO ECHO default=[%i]')
        self.assertIn('default=[alpha]',self.screen())
        self.cmd('FOR /F "tokens=*" %i IN (SPLIT.TXT) DO ECHO rest=[%i]')
        self.assertIn('rest=[alpha ;; beta tail]',self.screen())
        self.cmd('FOR /F "tokens=2 delims=," %i IN (STREAM.TXT) DO IF "%i"=="alpha" ECHO boundary-ok')
        self.assertIn('boundary-ok',[self.row(y).strip() for y in range(25)])
        self.cmd('FOR /F "tokens=2 delims=," %i IN (STREAM.TXT) DO SET LAST=%i')
        self.cmd('ECHO %LAST%')
        self.assertEqual(self.row(self.caret//80-1).strip(),'row44')
        self.cmd('FOR /F %i IN (LEFT.TXT RIGHT.TXT) DO ECHO file=[%i]')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('file=')],
                         ['file=[left]','file=[right]'])

    def test_for_f_batch_pause_and_errors(self):
        self.open()
        self.format()
        files={
            'PAUSE.TXT': b'a|first\nb|second',
            'LONG.TXT': b'x'*512,
            'READER.BAT': (b'@ECHO OFF\n'
                           b'FOR /F "tokens=1,2 delims=|" %%a IN (%1) DO CALL ITEM.BAT %%a %%b\n'
                           b'ECHO done'),
            'ITEM.BAT': b'ECHO item=%1/%2\nPAUSE >nul:',
        }
        for name, data in files.items():
            source=Path(self.temp.name)/name
            source.write_bytes(data)
            import_root(self.path,source,name)
        self.cmd('cls')
        self.cmd('READER.BAT PAUSE.TXT')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertIn('item=a/first',rows)
        self.assertNotIn('item=b/second',rows)
        self.key('x')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertIn('item=b/second',rows)
        self.assertNotIn('done',rows)
        self.key('y')
        self.assertIn('done',[self.row(y).strip() for y in range(25)])

        self.cmd('cls')
        self.cmd('FOR /F "tokens=3-2" %i IN (PAUSE.TXT) DO ECHO wrong')
        self.assertIn('Invalid FOR /F options',self.screen())
        self.cmd('FOR /F "tokens=1,2" %z IN (PAUSE.TXT) DO ECHO wrong')
        self.assertEqual(self.screen().count('Invalid FOR /F options'),2)
        self.cmd('FOR /F %i IN (MISSING.TXT) DO ECHO wrong')
        self.assertIn('FOR /F cannot open file: MISSING.TXT',self.screen())
        self.cmd('ERRORLEVEL')
        self.assertEqual(self.row(self.caret//80-1).strip(),'2')
        self.cmd('FOR /F %i IN (LONG.TXT) DO ECHO wrong')
        self.assertIn('FOR /F input line exceeds 511 bytes.',self.screen())
        self.assertNotIn('wrong',[self.row(y).strip() for y in range(25)])

    def test_for_f_skip_and_eol_per_file(self):
        self.open()
        self.format()
        files={
            'ONE.TXT': (b'#'+b'x'*510+b'\r\n\r\n,#custom comment\r\n'
                        b';ordinary,one\ninline#marker,two'),
            'TWO.TXT': b'header one\n#header two\nsecond,three',
            'READ.BAT': (b'@ECHO OFF\n'
                         b'FOR /F "delims=, skip=2 eol=# tokens=1,2" %%A IN (ONE.TXT TWO.TXT) DO ECHO data=[%%A],[%%B]'),
        }
        for name, data in files.items():
            source=Path(self.temp.name)/name
            source.write_bytes(data)
            import_root(self.path,source,name)
        self.cmd('cls')
        self.cmd('READ.BAT')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('data=')],
                         ['data=[;ordinary],[one]','data=[inline#marker],[two]',
                          'data=[second],[three]'])

    def test_for_f_skip_eol_validation_and_empty_delims(self):
        self.open()
        self.format()
        source=Path(self.temp.name)/'options.txt'
        source.write_bytes(b';comment\r\nheader with spaces\r\n|secondary\nfinal value')
        import_root(self.path,source,'OPTIONS.TXT')
        self.cmd('cls')
        self.cmd('FOR /F "SKIP=0" %i IN (OPTIONS.TXT) DO ECHO default=[%i]')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('default=')],
                         ['default=[header]','default=[|secondary]','default=[final]'])
        self.cmd('FOR /F "eol=| delims= skip=1" %i IN (OPTIONS.TXT) DO ECHO whole=[%i]')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('whole=')],
                         ['whole=[header with spaces]','whole=[final value]'])
        self.cmd('FOR /F "skip=4294967295" %i IN (OPTIONS.TXT) DO ECHO unexpected')
        self.cmd('ERRORLEVEL')
        self.assertEqual(self.row(self.caret//80-1).strip(),'0')

        for options in ('skip=','skip=-1','skip=4294967296','skip=1x','eol=','eol=##','eol= skip=1'):
            with self.subTest(options=options):
                self.cmd('cls')
                self.cmd(f'FOR /F "{options}" %i IN (OPTIONS.TXT) DO ECHO unexpected')
                rows=[self.row(y).strip() for y in range(25)]
                self.assertNotIn('unexpected',rows)
                self.assertIn('Invalid FOR /F options',self.screen())
                self.cmd('ERRORLEVEL')
                self.assertEqual(self.row(self.caret//80-1).strip(),'1')

    def test_for_f_literal_in_batch_with_tokens_and_arguments(self):
        self.open()
        self.format()
        source=Path(self.temp.name)/'split.bat'
        source.write_bytes(b'@ECHO OFF\n'
                           b'FOR /F "tokens=1,2 delims=," %%A IN ("eins,zwei") DO ECHO %%A %%B\n'
                           b'FOR /F "tokens=1,2 delims=," %%i IN ("%1,%2") DO ECHO args=[%%i],[%%j]\n')
        import_root(self.path,source,'SPLIT.BAT')
        self.cmd('cls')
        self.cmd('CALL SPLIT.BAT first second')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertIn('eins zwei',rows)
        self.assertIn('args=[first],[second]',rows)

    def test_for_f_literal_uses_line_options_and_preserves_whitespace(self):
        self.open()
        self.cmd('cls')
        self.cmd('SET WORDS=eins,zwei')
        self.cmd('FOR /F "tokens=1,2 delims=," %i IN ("%WORDS%") DO ECHO pair=[%i],[%j]')
        self.cmd('FOR /F "delims=" %i IN ("  a | b && c (d)  ") DO ECHO data=[%i]')
        self.cmd('FOR /F "delims=" %i IN ("") DO ECHO unexpected')
        self.cmd('FOR /F "skip=1 delims=" %i IN ("one") DO ECHO unexpected')
        self.cmd('FOR /F "eol=# delims=" %i IN ("#auslassen") DO ECHO unexpected')
        self.cmd('ERRORLEVEL')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertIn('pair=[eins],[zwei]',rows)
        self.assertIn('data=[  a | b && c (d)  ]',rows)
        self.assertNotIn('unexpected',rows)
        self.assertEqual(self.row(self.caret//80-1).strip(),'0')

    def test_for_f_literal_and_quoted_file_with_usebackq(self):
        self.open()
        self.format()
        source=Path(self.temp.name)/'words.txt'
        source.write_bytes(b'content from file')
        import_root(self.path,source,'WORDS.TXT')
        self.cmd('cls')
        self.cmd('FOR /F "delims=" %i IN ("WORDS.TXT") DO ECHO literal=[%i]')
        self.cmd('FOR /F "usebackq delims=" %i IN ("WORDS.TXT") DO ECHO file=[%i]')
        self.cmd("""FOR /F "usebackq tokens=1,2 delims=," %i IN ('eins,zwei') DO ECHO pair=[%i],[%j]""")
        rows=[self.row(y).strip() for y in range(25)]
        self.assertIn('literal=[WORDS.TXT]',rows)
        self.assertIn('file=[content from file]',rows)
        self.assertIn('pair=[eins],[zwei]',rows)

    def test_for_f_dir_command_in_batch(self):
        self.open()
        self.format()
        scripts={
            'FROMDIR.BAT': (b'@ECHO OFF\n'
                            b'''FOR /F "delims=" %%A IN ('DIR') DO ECHO line=[%%A]\n'''
                            b'ECHO done'),
            'DATA.TXT': b'example',
        }
        for name, data in scripts.items():
            source=Path(self.temp.name)/name
            source.write_bytes(data)
            import_root(self.path,source,name)
        self.cmd('cls')
        self.cmd('FROMDIR.BAT')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertIn('done',rows)
        listing=[row for row in rows if row.startswith('line=[')]
        for expected in ('DATA.TXT','FROMDIR.BAT','Directory used:','Disk free:'):
            self.assertEqual(sum(expected in row for row in listing),1)
            self.assertFalse(any(expected in row for row in rows if not row.startswith('line=[')
                                 and row != 'C:\\>FROMDIR.BAT'))

    def test_for_f_wildcards_multiple_sources_and_per_file_skip(self):
        self.open()
        self.format()
        self.cmd('mkdir DATA')
        self.cmd('mkdir C:\\DATA\\DIR.TXT')
        self.cmd('cd DATA')
        self.cmd('echo eins > A1.TXT')
        self.cmd('echo zwei > A2.TXT')
        self.cmd('echo auslassen > A12.TXT')
        self.cmd('echo auslassen > A3.CSV')
        self.cmd('cd ..')
        for name, data in {
            'HEAD1.TXT': b'header\nred,green\n',
            'HEAD2.TXT': b'header\r\nblue,white',
            'END.TXT': b'header\nlast,entry',
        }.items():
            source=Path(self.temp.name)/name
            source.write_bytes(data)
            import_root(self.path,source,name)
        self.cmd('cls')
        self.cmd('FOR /F %A IN (C:\\DATA\\a?.txt) DO ECHO record=[%A]')
        self.cmd('FOR /F "skip=1 tokens=1,2 delims=," %A IN (NO*.TXT head*.txt END.TXT) DO ECHO record=[%A],[%B]')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('record=')],
                         ['record=[eins]', 'record=[zwei]', 'record=[red],[green]',
                          'record=[blue],[white]', 'record=[last],[entry]'])
        self.assertNotIn('cannot',self.screen())

    def test_for_f_wildcard_snapshot_survives_pause_and_directory_change(self):
        self.open()
        self.format()
        self.cmd('mkdir DATA')
        self.cmd('cd DATA')
        self.cmd('echo eins > A.TXT')
        self.cmd('echo zwei > B.TXT')
        script=Path(self.temp.name)/'read.bat'
        script.write_bytes(b'@ECHO OFF\nFOR /F %%A IN (*.TXT) DO CALL C:\\LINE.BAT %%A')
        import_root(self.path,script,'READ.BAT')
        script.write_bytes(b'@ECHO OFF\nCD C:\\\nECHO record=[%1]\nPAUSE >nul:')
        import_root(self.path,script,'LINE.BAT')
        self.cmd('cls')
        self.cmd('C:\\READ.BAT')
        self.assertIn('record=[eins]',self.screen())
        self.assertNotIn('record=[zwei]',self.screen())
        self.key(ord('x'))
        self.assertIn('record=[zwei]',self.screen())
        self.key(ord('x'))
        self.assertEqual(self.prompt_row().strip(),'C:\\>')

    def test_for_f_wildcard_no_match_and_invalid_directory_mask(self):
        self.open()
        self.format()
        self.cmd('cls')
        self.cmd('FOR /F %A IN (*.TXT) DO ECHO unexpected')
        self.cmd('ERRORLEVEL')
        self.assertEqual(self.row(self.caret//80-1).strip(),'0')
        self.cmd('FOR /F %A IN (C:\\*\\FILE.TXT) DO ECHO unexpected')
        self.assertIn('FOR /F cannot expand file pattern:',self.screen())
        self.cmd('ERRORLEVEL')
        self.assertEqual(self.row(self.caret//80-1).strip(),'3')
        self.assertNotIn('unexpected',[self.row(y).strip() for y in range(25)])

    def test_for_r_batch_matches_root_and_nested_directories(self):
        self.open()
        self.format()
        for directory in ('DATEN', 'DATEN\\SUB', 'DATEN\\SUB\\DEEP', 'OTHER', 'DATEN\\EMPTY.TXT'):
            self.cmd(f'mkdir C:\\{directory}')
        for name in ('DATEN\\FIRST.TXT', 'DATEN\\SUB\\SECOND.TXT', 'DATEN\\SUB\\DEEP\\THIRD.TXT',
                     'DATEN\\SUB\\DEEP\\END.LOG', 'OTHER\\OUT.TXT'):
            self.cmd(f'echo test > C:\\{name}')
        source=Path(self.temp.name)/'walk.bat'
        source.write_bytes(b'@ECHO OFF\nFOR /R %1 %%A IN (*.TXT) DO ECHO match=[%%A]\n')
        import_root(self.path,source,'WALK.BAT')
        self.cmd('cls')
        self.cmd('CALL WALK.BAT C:\\DATEN')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('match=')],
                         ['match=[C:\\DATEN\\FIRST.TXT]', 'match=[C:\\DATEN\\SUB\\SECOND.TXT]',
                          'match=[C:\\DATEN\\SUB\\DEEP\\THIRD.TXT]'])

    def test_for_r_current_directory_multiple_masks_and_subdirectory_list(self):
        self.open()
        self.format()
        self.cmd('mkdir A')
        self.cmd('mkdir A\\B')
        self.cmd('cd A')
        self.cmd('echo text > B\\T1.TXT')
        self.cmd('echo text > B\\T2.CSV')
        self.cmd('cls')
        self.cmd('FOR /R %A IN (*.TXT t?.txt T2.CSV) DO ECHO file=[%A]')
        self.cmd('FOR /R %A IN (.) DO ECHO dir=[%A]')
        self.cmd('FOR /R %A IN (*.LOG) DO ECHO unexpected')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('file=')],
                         ['file=[C:\\A\\B\\T1.TXT]', 'file=[C:\\A\\B\\T2.CSV]'])
        self.assertEqual([row for row in rows if row.startswith('dir=')],['dir=[C:\\A]', 'dir=[C:\\A\\B]'])
        self.assertNotIn('unexpected',rows)

    def test_for_d_batch_expands_absolute_pattern_to_directories_only(self):
        self.open()
        self.format()
        for directory in ('DATEN1', 'DATEN2', 'DATEN1\\DATEN3', 'OTHER'):
            self.cmd(f'mkdir C:\\{directory}')
        self.cmd('echo text > C:\\DATEN.TXT')
        source=Path(self.temp.name)/'folders.bat'
        source.write_bytes(b'@ECHO OFF\nFOR /D %%A IN (C:\\DATEN*) DO ECHO %%A\n')
        import_root(self.path,source,'FOLDERS.BAT')
        self.cmd('cls')
        self.cmd('FOLDERS.BAT')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('C:\\DATEN')],
                         ['C:\\DATEN1', 'C:\\DATEN2'])

    def test_for_d_relative_wildcards_and_literal_directories(self):
        self.open()
        self.format()
        self.cmd('mkdir WORK')
        self.cmd('cd WORK')
        for directory in ('SUB', 'GRAS', 'GRAU', 'SUB\\DR1'):
            self.cmd(f'mkdir {directory}')
        self.cmd('echo text > GRAF')
        self.cmd('echo text > SUB\\DR2')
        self.cmd('cls')
        self.cmd('FOR /d %A IN (no* gra? GRAF SUB\\DR? sub) DO ECHO dir=[%A]')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('dir=')],
                         ['dir=[GRAS]', 'dir=[GRAU]', 'dir=[SUB\\DR1]', 'dir=[sub]'])
        self.cmd('FOR /D %A IN (*\\DR?) DO ECHO unexpected')
        self.assertIn('FOR /D cannot expand directory pattern:',self.screen())
        self.assertNotIn('unexpected',[self.row(y).strip() for y in range(25)])

    def test_for_d_r_batch_finds_matching_directories_at_all_levels(self):
        self.open()
        self.format()
        for directory in ('DATEN1', 'DATEN1\\DATEN4', 'ARCHIV', 'ARCHIV\\DATEN2',
                          'ARCHIV\\ALT', 'ARCHIV\\ALT\\DATEN3'):
            self.cmd(f'mkdir C:\\{directory}')
        self.cmd('echo text > C:\\DATEN.TXT')
        self.cmd('echo text > C:\\ARCHIV\\DATEN9')
        source=Path(self.temp.name)/'folders.bat'
        source.write_bytes(b'@ECHO OFF\nFOR /D /R C:\\ %%A IN (DATEN*) DO ECHO %%A\n')
        import_root(self.path,source,'FOLDERS.BAT')
        self.cmd('cd C:\\ARCHIV')
        self.cmd('cls')
        self.cmd('C:\\FOLDERS.BAT')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertCountEqual([row for row in rows if row.startswith('C:\\') and '\\DATEN' in row],
                              ['C:\\DATEN1', 'C:\\DATEN1\\DATEN4', 'C:\\ARCHIV\\DATEN2',
                               'C:\\ARCHIV\\ALT\\DATEN3'])

    def test_for_r_d_uses_current_directory_and_multiple_patterns(self):
        self.open()
        self.format()
        for directory in ('DATEN3', 'SCOPE', 'SCOPE\\OTHER', 'SCOPE\\OTHER\\DATEN2', 'SCOPE\\ARCHIV'):
            self.cmd(f'mkdir C:\\{directory}')
        self.cmd('cd C:\\SCOPE')
        self.cmd('cls')
        self.cmd('FOR /r /d %A IN (daten? DATEN2 ARCHIV) DO ECHO dir=[%A]')
        self.cmd('FOR /D /R %A IN (NO*) DO ECHO unexpected')
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('dir=')],
                         ['dir=[C:\\SCOPE\\ARCHIV]', 'dir=[C:\\SCOPE\\OTHER\\DATEN2]'])
        self.assertNotIn('unexpected',rows)

    def test_for_f_command_options_pipes_and_backquotes(self):
        self.open()
        self.cmd('cls')
        self.cmd("""FOR /F "skip=1 eol=# tokens=1,2 delims=," %A IN ('ECHO hdr,col && ECHO #comment,line && ECHO first,second | CAT') DO ECHO item=[%A],[%B]""")
        rows=[self.row(y).strip() for y in range(25)]
        self.assertEqual([row for row in rows if row.startswith('item=')],['item=[first],[second]'])
        marker=chr(96)
        self.cmd(f'FOR /F "usebackq delims=" %i IN ({marker}ECHO (quoted tree){marker}) DO ECHO value=[%i]')
        self.assertIn('value=[(quoted tree)]',[self.row(y).strip() for y in range(25)])
        self.cmd('''FOR /F "delims=" %i IN ('ECHO "pipe | text"') DO ECHO value=[%i]''')
        self.assertIn('value=["pipe | text"]',[self.row(y).strip() for y in range(25)])

    def test_for_f_command_capture_grows_and_can_call(self):
        self.open()
        self.format()
        source=Path(self.temp.name)/'output.bat'
        source.write_bytes(b'@ECHO OFF\nECHO a row from the batch file\nEXIT /B 16')
        import_root(self.path,source,'OUTPUT.BAT')
        self.cmd('cls')
        self.cmd('''FOR /F "delims=" %i IN ('CALL OUTPUT.BAT') DO ECHO result=[%i]''')
        self.assertIn('result=[a row from the batch file]',
                      [self.row(y).strip() for y in range(25)])
        self.cmd('ERRORLEVEL')
        self.assertEqual(self.row(self.caret//80-1).strip(),'16')
        self.cmd("""FOR /F "skip=199 tokens=1" %i IN ('FOR /L %n IN (1,1,200) DO ECHO %n 12345678901234567890123456789012345678901234567890') DO ECHO ending=%i""")
        self.assertIn('ending=200',[self.row(y).strip() for y in range(25)])

    def test_for_f_command_capture_overflow(self):
        self.open()
        self.format()
        source=Path(self.temp.name)/'large.txt'
        source.write_bytes((b'x'*63+b'\n')*1024)
        import_root(self.path,source,'LARGE.TXT')
        self.cmd('cls')
        self.cmd("""FOR /F "delims=" %i IN ('TYPE LARGE.TXT | CAT') DO SET DIDRUN=1""")
        self.assertIn('FOR /F command pipe exceeds 8 KiB.',self.screen())
        self.cmd("""FOR /F "delims=" %i IN ('FOR /L %n IN (1,1,9) DO TYPE LARGE.TXT') DO SET DIDRUN=1""")
        self.assertIn('FOR /F command output exceeds 512 KiB.',self.screen())
        self.cmd('ECHO body=[%DIDRUN%]')
        self.assertEqual(self.row(self.caret//80-1).strip(),'body=[]')
        self.cmd('ECHO prompt-ok')
        self.assertEqual(self.row(self.caret//80-1).strip(),'prompt-ok')

    def test_for_f_command_rejects_interactive_source(self):
        self.open()
        self.cmd('cls')
        for command in ('PAUSE','EXIT','FORMAT C:'):
            with self.subTest(command=command):
                self.cmd(f'''FOR /F "delims=" %i IN ('{command}') DO ECHO unexpected''')
                rows=[self.row(y).strip() for y in range(25)]
                self.assertNotIn('unexpected',rows)
                self.assertIn('FOR /F cannot capture this interactive or batch-control command.',
                              rows)
                self.assertEqual(self.prompt_row().strip(),'C:\\>')
        self.assertFalse(self.writes)

    def test_pause_resume_chain_and_called_batch(self):
        self.open()
        self.format()
        scripts={
            'MAIN.BAT': ('@ECHO OFF\nCALL CHILD.BAT "kept value" && ECHO caller=%ERRORLEVEL%\n'),
            'CHILD.BAT': ('ECHO before-pause\nPAUSE && ECHO after=[%1]\n'
                          'PAUSE >nul:\nEXIT /B 16'),
        }
        for name, script in scripts.items():
            source=Path(self.temp.name)/name
            source.write_bytes(script.encode('ascii'))
            import_root(self.path,source,name)
        self.cmd('cls')
        self.cmd('MAIN.BAT')
        self.assertIn('before-pause',self.screen())
        self.assertIn('press any key ...',self.screen())
        self.assertNotIn('after=[',self.screen())
        self.assertNotIn('caller=',self.screen())
        self.key(scan=0x3b)
        self.assertIn('after=["kept value"]',self.screen())
        self.assertNotIn('caller=',self.screen())
        self.assertEqual(self.screen().count('press any key ...'),1)
        self.key('y')
        self.assertIn('caller=16',self.screen())
        self.assertEqual(self.prompt_row().strip(),'C:\\>')
        self.cmd('PAUSE >')
        self.assertIn('Usage: PAUSE',self.screen())
        self.assertEqual(self.prompt_row().strip(),'C:\\>')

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
        dos=(tui.ROOT/'src/native/textui/dos.inc').read_text();self.assertRegex(dos, r'\(ata_disk\)\s*\{\s*0x1f0,\s*0x3f6,\s*1,\s*1,\s*0\s*\}')
