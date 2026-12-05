"""Exercise the actual MO reader, help viewer and button capture through VGA RAM."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes as C
import gettext
import io
import struct
import shutil
import unittest
from pathlib import Path
from tests import test_textui30 as tui
from tools.build_help import make_mo, compile_po, DEFAULT, embed

# Reuse host bridge without inheriting/discovering the older test methods.
@unittest.skipUnless(shutil.which("gcc"),"GCC host compiler required")
class HelpUI(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        tui.TextUI.setUpClass();cls.lib=tui.TextUI.lib
        cls.lib.textui_set_catalog.argtypes=[C.POINTER(C.c_uint8),C.c_uint32]
        cls.lib.textui_set_catalog.restype=C.c_int
    @classmethod
    def tearDownClass(cls):tui.TextUI.tearDownClass()
    setUp=tui.TextUI.setUp
    tearDown=tui.TextUI.tearDown
    event=tui.TextUI.event
    key=tui.TextUI.key
    type=tui.TextUI.type
    mouse=tui.TextUI.mouse
    click=tui.TextUI.click
    cell=tui.TextUI.cell
    row=tui.TextUI.row
    new=tui.TextUI.new
    def catalog(self, data, valid=True):
        self.catalog_bytes=(C.c_uint8*len(data)).from_buffer_copy(data)
        self.assertEqual(self.lib.textui_set_catalog(self.catalog_bytes,len(data)),int(valid))
    def screen(self):return '\n'.join(self.row(y) for y in range(25))
    def open(self):self.key(scan=0x3b);self.mouse(79,24)
    def test_default_catalog_and_keyboard_navigation(self):
        self.new();self.type('Unverändert');self.open()
        self.assertIn('Turbo Vision - dBASE Hilfe',self.row(3));self.assertEqual(self.cell(7,3)>>8,0x3f)
        self.assertIn('Willkommen',self.row(5));self.assertEqual(self.cell(7,5)>>8,0x30)
        self.assertIn('navigation #verweise',self.row(8));self.assertEqual(self.cell(7,7)>>8,0x31)
        self.key(9);self.assertEqual(self.caret,7*80+7);self.key(13)
        self.assertIn('Wähle einen Link',self.screen());self.assertNotIn('<anchor',self.screen())
        self.key(8);self.assertIn('Willkommen',self.screen())
        self.key(27);self.assertIn('Unverändert',self.screen())
    def test_mouse_links_and_anchor_with_hash(self):
        for anchor in ('verweise','#verweise'):
            with self.subTest(anchor=anchor):
                self.catalog(make_mo({'index':"<ref>'navigation' #verweise</ref>\n<link>'missing'</link>", 'navigation':'\n'.join('Before %02d'%i for i in range(40))+f'\n<anchor id="{anchor}"></anchor><b>ANKERZIEL</b>\n'+'\n'.join('After %02d'%i for i in range(30))+'\n<link>\'index\'</link>'}))
                self.open();self.click(10,3);self.mouse(79,24)
                self.assertIn('ANKERZIEL',self.row(3));self.assertNotIn('Before 00',self.screen())
                self.key(8);self.assertIn('navigation #verweise',self.row(3))
                self.click(9,4);self.mouse(79,24);self.assertIn('Topic not found',self.row(2));self.assertIn('missing',self.row(4));self.key(27)
    def test_big_endian_and_broken_catalog(self):
        data=make_mo({'index':'<b>Ä Ö Ü ä ö ü ß</b>\n<link>\'index\'</link>'},'>')
        self.catalog(data);self.open();self.assertIn('Ä Ö Ü ä ö ü ß',self.row(3));self.key(27)
        little=make_mo({'index':'x'})
        for bad in (b'',little[:27],little[:4]+struct.pack('<I',1)+little[8:],little[:8]+struct.pack('<I',0xffffffff)+little[12:],little[:12]+struct.pack('<I',0xffffffff)+little[16:],little[:-1],little[:-1]+b'x'):
            with self.subTest(bad=bad[:12]):self.catalog(bad,False);self.open();self.assertIn('Invalid GNU MO catalog',self.screen());self.key(27)
    def test_bad_markup_and_anchor_preserve_topic(self):
        self.catalog(make_mo({'index':"<ref>'other' #absent</ref>\n<link>'bad'</link>",'other':'other text','bad':"<link>'broken"}))
        self.open();self.click(10,3);self.mouse(79,24);self.assertIn('Anchor not found',self.screen());self.assertIn('bad',self.row(4))
        self.click(9,4);self.mouse(79,24);self.assertIn('Invalid / oversized topic',self.screen());self.assertIn('bad',self.row(4))
        self.key(27);self.catalog(make_mo({'index':'a'*8193}));self.open();self.assertIn('Invalid / oversized topic',self.screen())
    def test_scroll_resize_and_move(self):
        self.catalog(make_mo({'index':'\n'.join(f'{i:02d} '+('0123456789'*12) for i in range(50))}))
        self.open();self.assertIn('00 012345',self.row(3));self.click(73,21);self.mouse(79,24);self.assertIn('01 012345',self.row(3))
        self.click(72,22);self.mouse(79,24);self.assertIn('1 012345',self.row(3));self.assertEqual(self.cell(7,22)&255,27)
        self.mouse(15,9);self.event(2,0,0,0xff<<8);self.mouse(79,24);self.assertIn('4 012345',self.row(3))
        self.mouse(73,22,1);self.mouse(57,17,1);self.mouse(57,17);self.mouse(79,24)
        self.assertEqual(self.cell(57,17)&255,217);self.assertEqual(self.cell(57,3)&255,24)
        self.mouse(12,2,1);self.mouse(15,4,1);self.mouse(15,4);self.mouse(79,24)
        self.assertEqual(self.cell(9,4)&255,218);self.assertEqual(self.cell(60,19)&255,217)
        # Drag both scrollbar thumbs to the maximum; actual cells remain bounded.
        thumb=next(x for x in range(11,59) if self.cell(x,19)&255==219)
        self.mouse(thumb,19,1);self.mouse(59,19,1);self.mouse(59,19);self.mouse(79,24)
        self.assertNotIn('4 012345',self.row(5))
        thumb=next(y for y in range(6,18) if self.cell(60,y)&255==219)
        self.mouse(60,thumb,1);self.mouse(60,18,1);self.mouse(60,18);self.mouse(79,24)
        self.assertIn('9',self.row(15))
    def test_dialog_press_hold_cancel_and_release(self):
        self.new();self.type('keep');self.key(scan=0x3e);self.mouse(79,24)
        self.assertEqual(self.cell(39,15),0x80dc);self.assertEqual(self.cell(39,16),0x80df);self.assertEqual(self.cell(32,16),0x80df)
        self.mouse(34,15,1);self.assertEqual(self.cell(31,15)>>8,0x87);self.assertEqual(self.cell(32,16)>>8,0x70);self.assertIn('Unsaved text',self.screen())
        self.mouse(35,15,1);self.assertEqual(self.cell(32,16)>>8,0x70)
        self.mouse(20,14,1);self.assertEqual(self.cell(31,15)>>8,0x70);self.assertEqual(self.cell(39,16),0x80df)
        self.mouse(34,15,1);self.mouse(34,15);self.assertIn('Unsaved text',self.screen())
        self.mouse(34,15,1);self.assertIn('Unsaved text',self.screen());self.mouse(34,15);self.assertNotIn('Editor',self.screen())
    def test_button_shadow_exact_geometry(self):
        def check(x,y,w,bg,base):
            self.assertEqual(self.cell(x+w,y),bg*256+0xdc)
            self.assertEqual([self.cell(x+i,y+1) for i in range(1,w+1)], [bg*256+0xdf]*w)
            self.assertEqual(self.cell(x,y+1),base)
            self.assertEqual(self.cell(x+w+1,y+1),base)
        self.new();self.type('keep');self.key(scan=0x3e);self.mouse(79,24)
        check(31,15,8,0x80,0x8720);check(42,15,8,0x80,0x8720)
        self.mouse(34,15,1)
        self.assertEqual(self.cell(39,15),0x8720) # old upper-right shadow removed
        self.assertEqual(self.cell(31,16),0x8720)
        self.assertEqual(self.cell(39,16)>>8,0x70) # shifted face, not a shadow
        self.mouse(20,14,1);self.mouse(20,14)
        check(31,15,8,0x80,0x8720)
        self.key(27);self.open()
        check(8,20,9,0x30,0x3020)
        self.key(9);self.key(13);self.mouse(79,24)
        check(19,20,8,0x30,0x3020) # Back after visiting another topic

    def test_help_button_capture(self):
        self.open();self.assertEqual(self.cell(17,20),0x30dc);self.assertEqual(self.cell(17,21),0x30df)
        self.mouse(10,20,1);self.assertEqual(self.cell(9,21)>>8,0x70);self.assertIn('Turbo Vision',self.screen())
        self.mouse(20,19,1);self.mouse(10,20,1);self.mouse(10,20);self.assertIn('Turbo Vision',self.screen());self.assertEqual(self.cell(17,21),0x30df)
        self.click(10,20);self.assertNotIn('Turbo Vision',self.screen())

class CatalogBuild(unittest.TestCase):
    def test_po_mo_and_python_gettext_compatibility(self):
        data=compile_po(DEFAULT.with_suffix('.po'))
        tr=gettext.GNUTranslations(io.BytesIO(data));self.assertIn("<ref>'navigation' #verweise</ref>",tr.gettext('index'));self.assertIn('Wähle',tr.gettext('navigation'))
    def test_default_header_matches_mo(self):
        import tempfile
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/'data.inc';embed(DEFAULT,p);self.assertEqual(p.read_bytes(),(tui.ROOT/'src/native/textui/help_default.inc').read_bytes())

if __name__=='__main__':unittest.main()
