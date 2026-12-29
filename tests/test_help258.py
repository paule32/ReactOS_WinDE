"""Integration tests for the topic editor, the two viewers and index.toc."""
import _repo  # Set up project imports for direct test execution.
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import shutil
import subprocess

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
ROOT = Path(__file__).resolve().parents[1]
PROJECT = (ROOT / 'tools/help_editor.py').exists()
if PROJECT:
    from tools import help_editor as he
    DATA = ROOT / 'data/help'
else:
    import help_editor as he
    DATA = ROOT
SAMPLE = DATA / 'help258.po'
TOPIC = '<subsectionb31>{Sub-Sektion B3 1}'


class Fixture(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.po = self.root / 'help.po'
        self.po.write_bytes(SAMPLE.read_bytes())
        self.mo = self.root / 'help.mo'


class Topics(Fixture):
    def test_roundtrip(self):
        records = he.read_po(self.po)
        self.assertEqual(he.split_id(TOPIC), ('subsectionb31', 'Sub-Sektion B3 1'))
        self.assertEqual(he.toc_rows(records)[5], (3, 'Sub-Sektion B3 1', 'subsectionb31', TOPIC))
        for mode in (False, True):
            he.compile_po(self.po, self.mo, mode)
            self.assertEqual(he.read_mo(self.mo), records)
        self.assertEqual(he.resolve_id(records, TOPIC, '/paint.html'), '</paint.html>{Paint}')
        self.assertEqual(he.resolve_id(records, TOPIC, 'index'), '<index>{Inhalt}')

    def test_index_html_and_alias(self):
        entries = {'<index.html>{Startseite}': 'Hallo', '<index.toc>': 'Inhalt<index>\r\n  Seite</foo/index.html>',
                   '</foo/index.html>{Dies ist der Index}': 'Inhalt', '</foo/p.png>{Bild}': 'image'}
        self.mo.write_bytes(he.mo_bytes(entries, True))
        read = he.read_mo(self.mo)
        self.assertEqual(he.home_id(read), '<index.html>{Startseite}')
        self.assertEqual(he.toc_rows(read)[0][3], he.home_id(read))
        self.assertEqual(he.resolve_id(read, he.toc_rows(read)[1][3], 'p.png'), '</foo/p.png>{Bild}')

    def test_invalid_toc(self):
        for line in ['  Kind<index>', 'Inhalt<index>\n   Kind<index>', 'A<index>\n    B<index>',
                     'Thema<missing>', 'Inhalt<index>\n\tTab<index>', 'Ohne Name']:
            with self.assertRaises(ValueError):
                he.mo_bytes({'index':'<p>Text</p>', '<index.toc>':line})
        with self.assertRaises(ValueError):
            he.mo_bytes({'index':'A', '<index>{Titel}':'B'})

    @unittest.skipUnless(PROJECT and shutil.which('gcc') and os.name == 'posix', 'C guest test in project')
    def test_guest(self):
        binary = self.root / 'help258'
        subprocess.run(['gcc', '-O1', '-no-pie', '-Wall', '-Wextra', '-Werror', '-Wno-unused-variable',
                        '-Wno-unused-function', '-DREDE_DOS_HOST', 'src/tests/help258_host.c',
                        '-o', binary, '-lm'], check=True, cwd=ROOT)
        for sample in (SAMPLE, DATA / 'help254.po'):
            for mode in (False, True):
                he.compile_po(sample, self.mo, mode)
                subprocess.run([binary, self.mo], check=True, timeout=10)


try:
    from PyQt5 import QtCore as C, QtWidgets as Q
    from PyQt5.QtTest import QTest
    if PROJECT:
        from tools.help_viewer import Viewer
    else:
        from help_viewer import Viewer
except ModuleNotFoundError as e:
    if e.name != 'PyQt5':
        raise
    Q = None


@unittest.skipIf(Q is None, 'Requires PyQt5')
class Widgets(Fixture):
    @classmethod
    def setUpClass(cls):
        cls.app = Q.QApplication.instance() or Q.QApplication([])
        cls.editor = he.editor_class()

    def show(self, widget):
        self.addCleanup(widget.deleteLater)
        self.addCleanup(widget.hide)
        widget.show()
        self.app.processEvents()
        return widget

    def test_edit_name_and_title(self):
        e = self.show(self.editor(self.po))
        e.select(TOPIC)
        self.assertEqual(e.key.text(), 'subsectionb31')
        self.assertEqual(e.title.text(), 'Sub-Sektion B3 1')
        e.title.setText('Überblick')
        with patch.object(Q.QMessageBox, 'question', return_value=Q.QMessageBox.Cancel):
            e.new()
        self.assertEqual(e.title.text(), 'Überblick')
        self.assertTrue(e.save())
        self.assertIn('      Überblick<subsectionb31>', e.entries['<index.toc>'])
        self.assertIn('<subsectionb31>{Überblick}', he.read_po(self.po))
        e.open_toc()
        self.assertEqual(e.key.text(), 'index.toc')
        self.assertIn('      Überblick<subsectionb31>', e.text.toPlainText())
        e.new()
        self.assertEqual(e.title.text(), '')
        e.key.setText('/foo/index.html')
        e.title.setText('Dies ist der Index')
        e.text.setPlainText('Erste Zeile\nZweite Zeile')
        self.assertTrue(e.save())
        self.assertIn('msgid "</foo/index.html>{Dies ist der Index}"', self.po.read_text(encoding='utf8'))
        he.compile_po(self.po, self.mo, True)

    def test_generate_toc(self):
        self.po.write_bytes((DATA / 'help254.po').read_bytes())
        e = self.show(self.editor(self.po))
        e.open_toc()
        self.assertTrue(e.text.toPlainText().startswith('index<index>'))
        self.assertNotIn('bild.png', e.text.toPlainText())
        self.assertTrue(e.save())
        self.assertIn('<index.toc>', he.read_po(self.po))
        he.compile_po(self.po, self.mo, True)

    def test_tree_filter_and_history(self):
        he.compile_po(self.po, self.mo, True)
        v = self.show(Viewer(self.mo))
        root = v.ids.topLevelItem(0)
        section = root.child(1)
        child = section.child(1).child(0)
        self.assertEqual(child.text(0), 'Sub-Sektion B3 1')
        self.assertTrue(all(not item.icon(0).isNull() for item, _ in v.items))
        section.setExpanded(False)
        v.search.setText('subsEctionb31')
        self.assertTrue(section.isExpanded())
        self.assertTrue(root.child(0).isHidden())
        self.assertFalse(child.isHidden())
        v.search.clear()
        self.assertFalse(section.isExpanded())
        section.setExpanded(True)
        self.app.processEvents()
        QTest.mouseClick(v.ids.viewport(), C.Qt.LeftButton, pos=v.ids.visualItemRect(child).center())
        self.assertEqual(v.current, TOPIC)
        self.assertIn('vierten Ebene', v.preview.toPlainText())
        self.assertIn('/img/bild.png', v.preview.document().images)
        v.follow_link(C.QUrl('abschnittb3'))
        self.assertEqual(v.ids.currentItem(), child.parent())
        v.back.trigger()
        self.assertEqual(v.ids.currentItem(), child)
        v.home.trigger()
        self.assertEqual(v.ids.currentItem(), root)
        QTest.keyClick(v.ids, C.Qt.Key_F, C.Qt.ControlModifier)
        v.search.setText("b31")
        QTest.keyClick(v.search, C.Qt.Key_Return)
        self.assertEqual(v.current, TOPIC)
        old = v.splitter.sizes()[0]
        v.splitter.moveSplitter(old + 30, 1)
        self.assertGreater(v.splitter.sizes()[0], old)


if __name__ == '__main__':
    unittest.main()
