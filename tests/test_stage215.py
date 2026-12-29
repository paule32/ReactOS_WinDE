"""Syntax printing and graphical rich document regression."""
import _repo  # Set up project imports for direct test execution.
import shutil, subprocess, tempfile, unittest
from pathlib import Path
from tools.richprint214 import parse, colorref
ROOT=Path(__file__).resolve().parents[1]
class Stage215(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'),'gcc required')
    def test_document(self):
        with tempfile.TemporaryDirectory() as d:
            exe=Path(d)/'rich'
            subprocess.run(['gcc','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-DREDE_SHELL54=1','-DREDE_TEXTUI_MODULE=1',str(ROOT/'src/tests/rich215_host.c'),'-o',str(exe)],check=True)
            result=subprocess.check_output([str(exe)])
            parts=result.split(b'</print>')
            code=parse(parts[0]+b'</print>');self.assertTrue(any(t=='CLASS' and s.bold for t,s in code));self.assertTrue(any(t=='// ENDCLASS' and s.color==colorref('#404040') for t,s in code))
            rich=parse(parts[1].lstrip()+b'</print>');s=rich[0][1];self.assertTrue(s.bold and s.italic and s.underline and s.strike and s.script==1);self.assertEqual(s.color,colorref('#0000FF'))
    def test_menu(self):
        s=(ROOT/'src/kernel/wm/menubar30.asm').read_text();self.assertIn('mi_print215,47',s);self.assertIn('menu_format_group215',s);self.assertIn('menu_color_group215',s)
if __name__=='__main__':unittest.main()
