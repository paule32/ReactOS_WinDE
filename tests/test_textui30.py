"""Run actual text UI C code on guarded VGA text RAM, and verify ELF32 placement."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C
import os
import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path
from boot_layout import embed_textui, pad_kernel, TEXTUI_BASE, TEXTUI_OFFSET, kernel_bytes
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'src/native/textui/textui.c'

@unittest.skipUnless(shutil.which('gcc'),'GCC host compiler required')
class TextUI(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory()
        so=Path(cls.tmp.name)/('textui.dll' if os.name=='nt' else 'textui.so')
        subprocess.run(['gcc','-std=c99','-Wall','-Wextra','-Werror','-shared','-fPIC','-O2',str(SRC),'-DREDE_DOS_HOST=1',str(SRC.parent.parent/'fat32.c'),'-o',str(so)],check=True)
        cls.lib=C.CDLL(str(so));cls.lib.textui_init.argtypes=[];cls.lib.textui_init.restype=None
        cls.lib.textui_event.argtypes=[C.POINTER(C.c_uint32)];cls.lib.textui_event.restype=C.c_int
        cls.lib.textui_present.argtypes=[C.POINTER(C.c_uint16)];cls.lib.textui_present.restype=C.c_int
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def setUp(self):
        self.mem=(C.c_uint16*2002)();self.mem[0]=0xa55a;self.mem[-1]=0x5aa5
        self.vga=C.cast(C.byref(self.mem,2),C.POINTER(C.c_uint16));self.lib.textui_init()
        self.mx=639;self.my=399;self.caret=self.lib.textui_present(self.vga)
    def tearDown(self):self.assertEqual((self.mem[0],self.mem[-1]),(0xa55a,0x5aa5))
    def event(self,*e):
        result=self.lib.textui_event((C.c_uint32*4)(*e));self.caret=self.lib.textui_present(self.vga);return result
    def key(self,ch=0,scan=0,flags=0):return self.event(1,scan,ord(ch) if isinstance(ch,str) else ch,flags)
    def type(self,text):
        for c in text.encode('cp1252'):self.key(13 if c==10 else c)
    def mouse(self,x,y,buttons=0):
        px=x*8+4;py=y*16+8
        result=self.event(2,px-self.mx,py-self.my,buttons);self.mx=px;self.my=py;return result
    def click(self,x,y):
        result=self.mouse(x,y,1);self.mouse(x,y);return result
    def cell(self,x,y):return self.mem[1+y*80+x]
    def row(self,y):return bytes(self.cell(x,y)&255 for x in range(80)).decode('cp437')
    def new(self):self.assertEqual(self.key(scan=0x3c),1)
    def test_menu_keyboard_and_status(self):
        self.assertIn('File',self.row(0));self.assertNotIn('dBASE 2026',self.row(0));self.assertIn('F2 New',self.row(24));self.assertEqual(self.caret,1)
        self.key(9);self.assertEqual(self.caret,24*80+1)
        self.key(scan=0x4d);self.assertEqual(self.caret,24*80+10)
        self.assertEqual(self.key(13),1);self.assertEqual(self.caret,5*80+13)
        self.key(scan=0x44);self.key(13);self.assertIn('New',self.row(2));self.key(27)
        self.assertEqual(self.caret,5*80+13)
    def test_mouse_file_new_and_umlauts(self):
        self.click(2,0);self.assertIn('New',self.row(2));self.assertEqual(self.click(5,2),1)
        self.type('äöüÄÖÜß');self.assertEqual(self.row(5)[13:20],'äöüÄÖÜß')
        self.assertEqual([self.cell(x,5)>>8 for x in range(13,20)],[0x1e]*7)
        self.assertEqual(self.cell(12,5)>>8,0x1f);self.assertEqual(self.cell(12,4)&255,218)
        self.assertIn('Z:1 Sp:8',self.row(19));self.key(13);self.assertEqual(self.caret,6*80+13)
        self.assertIn('Z:2 Sp:1',self.row(19));self.key(scan=0x48);self.key(scan=0x4f)
        self.assertIn('Z:1 Sp:8',self.row(19));self.key(scan=0x4b);self.key(8);self.key('!');self.assertIn('äöüÄÖ!ß',self.row(5))
        # Key-up events are not inserted.
        self.key('Q',16,1);self.assertNotIn('Q',self.row(5))
    def test_mouse_selection_and_edit_clipboard(self):
        self.new();self.type('abcdef\nghijkl')
        # Backwards selection across a newline, then replacement.
        self.mouse(16,6,1);self.mouse(15,5,1);self.mouse(15,5)
        self.mouse(79,24);self.assertEqual(self.cell(15,5)>>8,0x70);self.assertEqual(self.cell(15,6)>>8,0x70)
        self.key('X');self.assertEqual(self.row(5)[13:19],'abXjkl');self.assertIn('Z:1 Sp:4',self.row(19))
        self.key(1);self.key(3);self.key(24);self.assertEqual(self.row(5)[13:19],' '*6)
        self.key(22);self.assertEqual(self.row(5)[13:19],'abXjkl')
    def test_move_resize_and_clipping(self):
        self.new();self.type('Hallo')
        # Grow at the lower right; the line/column display moves with frame.
        self.mouse(67,19,1);self.mouse(72,21,1);self.mouse(72,21);self.mouse(79,24)
        self.assertEqual(self.cell(72,21)&255,217);self.assertIn('Z:1 Sp:6',self.row(21))
        # Move to the rightmost limit and bottommost limit. 2 cols, 1 row visible.
        self.mouse(20,4,1);self.mouse(79,23,1)
        self.assertEqual(self.cell(71,23)&255,218)
        # Relative packets at the clipped mouse edge still move the window.
        self.event(2,120,100,1);self.mx=639;self.my=399
        self.event(2,0,0,0);self.mouse(79,24);self.assertEqual(self.cell(78,23)&255,218)
        self.assertIn('F2 New',self.row(24));self.assertIn('File',self.row(0));self.assertEqual(self.caret,-1)
        # Drag the remaining visible corner back into the work area.
        self.mouse(78,23,1);self.mouse(10,3,1);self.mouse(10,3);self.assertEqual(self.row(4)[11:16],'Hallo');self.assertIn('Z:1 Sp:6',self.row(20))
        self.key(scan=0x3f);self.key(scan=0x4d);self.key(scan=0x4b);self.key(13)
        self.key(scan=0x40)
        for _ in range(90):self.key(scan=0x4b);self.key(scan=0x48)
        self.key(13);self.assertEqual(self.cell(33,7)&255,217);self.assertIn('Z:1 Sp:6',self.row(7))
    def test_scroll_and_unsaved_document(self):
        self.new();self.type('a'*70);self.assertIn('Z:1 Sp:71',self.row(19));self.key(scan=0x47);self.assertEqual(self.caret,5*80+13)
        self.key(scan=0x4f)
        for _ in range(20):self.key(13)
        self.type('Ende');self.assertIn('Z:21 Sp:5',self.row(19));self.assertEqual(self.row(18)[13:17],'Ende')
        self.key(scan=0x3e);self.assertIn('Unsaved text',self.row(10));self.key('n');self.assertIn('Z:21 Sp:5',self.row(19))
        self.key(scan=0x3e);self.key('y');self.assertNotIn('Editor',self.row(4));self.assertEqual(self.caret,1)
    def test_capacity(self):
        self.new()
        # Batch without rendering (same idle queue model). Exact limit, then delete.
        for _ in range(8200):self.lib.textui_event((C.c_uint32*4)(1,0,ord('x'),0))
        self.caret=self.lib.textui_present(self.vga);self.assertIn('Z:1 Sp:8193',self.row(19));self.key(8);self.assertIn('Z:1 Sp:8192',self.row(19))

    def test_solid_gray_pointer_and_restore(self):
        self.new();self.type('Grüße')
        self.mouse(79,24)
        glyph=self.cell(15,5);menu=self.cell(2,0);back=self.cell(0,1)
        for x,y in [(15,5),(2,0),(0,1),(67,5),(67,19),(79,24)]:
            base=self.cell(x,y)>>8
            self.mouse(x,y);self.assertEqual(self.cell(x,y),(((base&0xf0)|4)<<8|219) if base>>4 in (7,8) else 0x78db)
        self.assertEqual(self.cell(15,5),glyph)
        self.assertEqual(self.cell(2,0),menu)
        self.assertEqual(self.cell(0,1),back)
        self.assertEqual(self.row(5)[13:18],'Grüße')

    def test_vertical_scrollbar_mouse(self):
        self.new();self.type('\n'.join(f'Row {n:02d}' for n in range(45)))
        self.assertEqual(self.row(5)[13:19],'Row 31')
        self.assertIn('Z:45 Sp:7',self.row(19))
        self.assertEqual(self.cell(67,5)&255,24)
        self.assertEqual(self.cell(67,18)&255,25)
        # Arrow, page, thumb. Scrolling must not move the document caret.
        self.click(67,5);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:19],'Row 30')
        self.click(67,6);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:19],'Row 16')
        thumb=next(y for y in range(6,18) if self.cell(67,y)&255==219)
        self.mouse(67,thumb,1);self.mouse(67,6,1);self.mouse(67,6);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:19],'Row 00');self.assertEqual(self.caret,-1)
        self.assertIn('Z:45 Sp:7',self.row(19))
        self.click(67,18);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:19],'Row 01')
        thumb=next(y for y in range(6,18) if self.cell(67,y)&255==219)
        self.mouse(67,thumb,1);self.mouse(67,17,1);self.mouse(67,17);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:19],'Row 31')
        self.assertEqual(self.caret,18*80+19)
        # No document changes; edits bring caret back into view.
        self.click(67,5);self.key('!');self.mouse(79,24)
        self.assertEqual(self.row(18)[13:20],'Row 44!')

    def test_horizontal_scrollbar_mouse_and_selection(self):
        self.new();long=''.join(chr(65+n%26) for n in range(100));self.type(long)
        self.assertIn('Z:1 Sp:101',self.row(19))
        self.assertEqual(self.cell(29,19)&255,27)
        self.assertEqual(self.cell(66,19)&255,26)
        self.assertEqual(self.row(5)[13:66],long[47:])
        self.click(29,19);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:67],long[46:])
        self.click(30,19);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:67],long[:54]);self.assertEqual(self.caret,-1)
        thumb=next(x for x in range(30,66) if self.cell(x,19)&255==219)
        self.mouse(thumb,19,1);self.mouse(65,19,1);self.mouse(65,19);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:66],long[47:])
        self.assertEqual(self.caret,5*80+66)
        self.click(29,19);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:67],long[46:])
        # Selection starts at the scrolled column, not at column zero.
        self.mouse(14,5,1);self.mouse(17,5,1);self.mouse(17,5);self.mouse(79,24)
        self.assertEqual([self.cell(x,5)>>8 for x in range(14,17)],[0x70]*3)
        self.key('!');self.assertIn('Z:1 Sp:49',self.row(19))
        self.key(1);self.key(8);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:67],' '*54)
        self.assertEqual(self.caret,5*80+13)
        self.assertEqual(self.cell(29,19)>>8,0x17)

    def test_shadow_preserves_glyph_and_overlapping_window(self):
        self.new();line='0123456789'*5;line=line[:27]+'ä'+line[28:];self.type((line+'\n')*10);self.mouse(79,24)
        before=[self.cell(x,y) for y in range(25) for x in range(80)]
        # First window has a one-cell shadow over the unchanged shade glyph.
        for x,y in [(68,5),(68,19),(13,20),(68,20)]:
            self.assertEqual(self.cell(x,y),0x07b0)
        self.assertEqual(self.cell(68,4),0x19b0)
        self.assertEqual(self.cell(12,20),0x19b0)
        self.new();self.type('Zweites')
        self.mouse(71,21,1);self.mouse(39,10,1);self.mouse(39,10);self.mouse(79,24)
        for x,y in [(40,7),(40,10),(17,11),(39,11),(40,11)]:
            self.assertEqual(self.cell(x,y),0x0700|(before[y*80+x]&255))
        # Shift the foreground window; every previously shadowed glyph is restored.
        self.mouse(25,6,1);self.mouse(59,9,1);self.mouse(59,9);self.mouse(79,24)
        for x,y in [(40,7),(40,10),(17,11),(39,11),(40,11)]:
            self.assertEqual(self.cell(x,y),before[y*80+x])
        self.assertEqual(self.cell(40,7),0x1e84)
        self.assertEqual(self.cell(74,10),0x07b0)
        self.assertEqual(self.row(10)[51:58],'Zweites')
        # Clicking behind the moved window raises the other document.
        self.click(20,7);self.mouse(79,24)
        self.assertEqual(self.row(10)[51:63],('0123456789'*5)[38:50])
        self.key(scan=0x41);self.assertEqual(self.row(10)[51:58],'Zweites')
        self.key(scan=0x3e);self.key('y');self.assertEqual(self.row(10)[51:63],('0123456789'*5)[38:50])

    def test_three_windows_and_scroll_state(self):
        self.new();self.type('\n'.join(f'First {n:02d}' for n in range(35)))
        self.click(67,5);self.mouse(79,24);self.assertEqual(self.row(5)[13:21],'First 20')
        self.new();self.type('Second');self.new();self.type('Third')
        self.key(scan=0x41);self.assertEqual(self.row(5)[13:21],'First 20');self.assertIn('Z:35 Sp:9',self.row(19))
        # Moving the first window preserves the independently scrolled viewport.
        self.mouse(32,4,1);self.mouse(34,5,1);self.mouse(34,5);self.mouse(79,24)
        self.assertEqual(self.row(6)[15:23],'First 20')
        self.key(scan=0x41);self.assertEqual(self.row(7)[17:23],'Second')
        self.key(scan=0x41);self.assertEqual(self.row(9)[21:26],'Third')
        self.key(scan=0x3e);self.key('n');self.assertEqual(self.row(9)[21:26],'Third')
        self.key(scan=0x3e);self.key('y');self.assertEqual(self.row(7)[17:23],'Second')
        self.new();self.type('Fourth');self.assertIn('Fourth',self.row(9))

    def test_32_independent_editors_and_reuse(self):
        for i in range(32):
            self.new();self.type(f'Window {i+1:02d} ä')
            x,y=13+4*(i%6),5+2*(i%6)
            self.assertEqual(self.row(y)[x:x+11],f'Window {i+1:02d} ä')
        self.assertEqual(self.key(scan=0x3c),0)
        self.assertIn('Maximum of 32 editor windows',self.row(10))
        self.key(13)
        for i in range(32):
            self.key(scan=0x41)
            x,y=13+4*(i%6),5+2*(i%6)
            self.assertEqual(self.row(y)[x:x+11],f'Window {i+1:02d} ä')
        self.key(scan=0x3e);self.key('y');self.new();self.type('Reused slot')
        x,y=13+4*(31%6),5+2*(31%6)
        self.assertEqual(self.row(y)[x:x+11],'Reused slot')
        self.key(scan=0x41);self.assertEqual(self.row(5)[13:24],'Window 01 ä')

    def right_click(self,x,y):
        self.mouse(x,y,2);self.mouse(x,y)

    def test_context_menu_selection_clipboard(self):
        self.new();self.type('Grüße aus Thüringen')
        self.mouse(13,5,1);self.mouse(18,5,1);self.mouse(18,5)
        self.right_click(22,7);self.mouse(79,24)
        for j,label in enumerate(('Cut','Copy','Paste','Select All')):
            self.assertIn(label,self.row(8+j)[22:38])
        self.assertEqual(self.cell(24,10)>>8,0x78) # empty clipboard
        self.click(25,9);self.mouse(79,24) # Copy
        self.assertEqual(self.row(5)[13:32],'Grüße aus Thüringen')
        self.assertEqual(self.cell(13,5)>>8,0x70)
        self.right_click(22,7);self.click(25,8);self.mouse(79,24) # Cut
        self.assertEqual(self.row(5)[13:27],' aus Thüringen')
        self.right_click(22,7);self.click(25,10);self.mouse(79,24) # Paste
        self.assertEqual(self.row(5)[13:32],'Grüße aus Thüringen')
        self.right_click(22,7);self.click(25,11);self.mouse(79,24) # Select All
        self.assertTrue(all(self.cell(x,5)>>8==0x70 for x in range(13,32)))
        self.new();self.right_click(20,8);self.click(23,11);self.mouse(79,24)
        self.assertEqual(self.row(7)[17:22],'Grüße') # shared clipboard, second editor
        self.right_click(71,21);self.mouse(0,0)
        self.assertIn('Select All',self.row(22));self.key(27)
        self.assertNotIn('Select All',self.row(22))

    def test_context_menu_keyboard_and_disabled_actions(self):
        self.new();self.type('abcdef')
        self.right_click(20,7);self.mouse(79,24)
        self.assertEqual(self.cell(22,8)>>8,0x78) # Cut disabled
        self.key(13);self.assertIn('Cut',self.row(8))
        self.key(scan=0x48);self.key(13) # wrap to Select All
        self.assertTrue(all(self.cell(x,5)>>8==0x70 for x in range(13,19)))
        self.right_click(20,7);self.key(13) # Cut
        self.assertEqual(self.row(5)[13:19],' '*6)
        self.right_click(20,7);self.key(scan=0x50);self.key(scan=0x50);self.key(13)
        self.assertEqual(self.row(5)[13:19],'abcdef')

    def test_movable_dialog_halfblock_shadows(self):
        self.new();self.type('text');self.key(scan=0x3e);self.mouse(79,24)
        self.assertEqual(self.cell(16,11)>>8,0x87)
        self.assertEqual(self.cell(31,15)>>8,0x70)
        self.assertEqual(self.cell(39,15),0x80dc)
        self.assertEqual(self.cell(39,16),0x80df)
        self.assertEqual(self.cell(32,16),0x80df)
        self.assertEqual(self.cell(50,15),0x80dc)
        self.assertEqual(self.cell(50,16),0x80df)
        self.assertEqual(self.cell(43,16),0x80df)
        self.assertEqual(self.cell(68,10)>>8,0x07)
        self.mouse(24,8,1);self.mouse(32,5,1);self.mouse(32,5);self.mouse(79,24)
        self.assertIn('Unsaved text',self.row(7));self.assertEqual(self.cell(39,12)>>8,0x70)
        self.assertEqual(self.cell(47,12),0x80dc);self.assertEqual(self.cell(47,13),0x80df);self.assertEqual(self.cell(40,13),0x80df)
        self.click(35,15) # old Yes location, now outside dialog
        self.assertIn('Unsaved text',self.row(7))
        self.click(52,12);self.mouse(79,24) # No at new location
        self.assertEqual(self.row(5)[13:17],'text')
        self.key(scan=0x3e);self.key(9);self.key(13) # default No, Tab -> Yes
        self.assertNotIn('Editor',self.row(4))

    def test_mouse_wheel_scrolls_hovered_window_without_moving_caret(self):
        self.new();self.type('\n'.join(f'Row {n:02d}' for n in range(45)))
        self.mouse(18,8);self.event(2,0,0,1<<8);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:19],'Row 28');self.assertIn('Z:45 Sp:7',self.row(19));self.assertEqual(self.caret,-1)
        self.mouse(18,8);self.event(2,0,0,0xff<<8);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:19],'Row 31')
        self.mouse(18,8);self.event(2,0,0,127<<8);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:19],'Row 00')
        self.new();self.type('Front');self.mouse(14,6);self.event(2,0,0,0xfe<<8);self.mouse(79,24)
        self.assertEqual(self.row(7)[17:22],'Front')
        self.key(scan=0x41);self.assertEqual(self.row(5)[13:19],'Row 06')
        self.mouse(1,24);self.event(2,0,0,127<<8);self.mouse(79,24)
        self.assertEqual(self.row(5)[13:19],'Row 06')

    def test_scrollbar_minimum_geometry_and_screen_clipping(self):
        self.new();self.type('\n'.join(chr(65+i)*80+str(i) for i in range(20)))
        self.key(scan=0x40)
        for _ in range(70):self.key(scan=0x4b);self.key(scan=0x48)
        self.key(13);self.mouse(79,24)
        # Minimum 24x5: scrollbar arrows and the one-cell vertical track fit.
        self.assertEqual(self.cell(35,5)&255,24);self.assertEqual(self.cell(35,6)&255,219);self.assertEqual(self.cell(35,7)&255,25)
        self.assertEqual(self.cell(29,8)&255,27);self.assertEqual(self.cell(34,8)&255,26);self.assertEqual(self.cell(35,8)&255,217)
        self.click(35,5);self.mouse(79,24);old=self.row(5)
        self.mouse(35,6,1);self.mouse(35,5,1);self.mouse(35,5);self.mouse(79,24)
        self.assertNotEqual(self.row(5),old)
        self.assertIn('Z:20 Sp:83',self.row(8));self.assertEqual(self.caret,-1)
        self.key(scan=0x3f)
        for _ in range(90):self.key(scan=0x4d);self.key(scan=0x50)
        self.key(13);self.mouse(79,24)
        self.assertEqual(self.cell(78,23)&255,218)
        self.assertIn('F2 New',self.row(24));self.assertIn('File',self.row(0))

class TextUILayout(unittest.TestCase):
    def test_integration_contract(self):
        k=(ROOT/'src/kernel/kernel.asm').read_text();i=(ROOT/'src/drivers/input/inputtest.asm').read_text();bridge=(ROOT/'src/kernel/wm/textui30.asm').read_text();b=(ROOT/'build.py').read_text()
        self.assertIn('call textui30_init\n jnc idle',k);self.assertIn('%include "textui30.asm"',k)
        self.assertLess(i.index('call textui30_event'),i.index('call wm_menu_key'));self.assertIn('call textui30_present\n jmp .finish',i)
        self.assertIn('mov dx,0x3d4',bridge);self.assertIn('mov al,0x0e',bridge);self.assertIn('mov al,0x0f',bridge)
        self.assertIn('embed_textui(data, tui)',b);self.assertIn('TEXTUI_BASE 0x120000',(ROOT/'src/include/bootlayout.inc').read_text())
    @unittest.skipUnless(all(shutil.which(x) for x in ('gcc','ld','objcopy')) and os.name!='nt','ELF toolchain required')
    def test_native_link_and_payload(self):
        from tools.build_textui import build
        with tempfile.TemporaryDirectory() as d:
            p=build('gcc','ld','objcopy',Path(d));data=p.read_bytes();self.assertEqual(data[:8],b'TUI1\x04\0\0\0');from tools.build_help import compile_po,DEFAULT
            self.assertIn(DEFAULT.read_bytes() if DEFAULT.is_file() else compile_po(DEFAULT.with_suffix('.po')),data)
            elf=(Path(d)/'textui30.elf').read_bytes();self.assertEqual(elf[:5],b'\x7fELF\x01');self.assertEqual(struct.unpack_from('<H',elf,18)[0],3)
            kernel=pad_kernel(embed_textui(b'kernel',data),30);self.assertEqual(len(kernel),kernel_bytes(30));self.assertEqual(kernel[TEXTUI_OFFSET:TEXTUI_OFFSET+len(data)],data)
            self.assertEqual(TEXTUI_BASE,0x120000)
            with self.assertRaises(ValueError):embed_textui(b'X'*(TEXTUI_OFFSET+1),data)
            with self.assertRaises(ValueError):embed_textui(b'kernel',data[:10])
            with self.assertRaises(ValueError):embed_textui(b'kernel',data[:4]+b'\x01\0\0\0'+data[8:])
            # NOLOAD state must not enlarge the on-disk kernel. Inspect the ELF32
            # section table, not a linker-output string.
            shoff=struct.unpack_from('<I',elf,32)[0];entsize,count=struct.unpack_from('<HH',elf,46)
            bss=[struct.unpack_from('<10I',elf,shoff+i*entsize) for i in range(count) if struct.unpack_from('<I',elf,shoff+i*entsize+4)[0]==8]
            self.assertEqual(len(bss),1);self.assertEqual(bss[0][3],0x55000000)
            self.assertGreaterEqual(bss[0][5],32*8192);self.assertLessEqual(bss[0][5],0x64000)

if __name__=='__main__':unittest.main()
