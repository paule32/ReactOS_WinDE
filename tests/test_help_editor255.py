"""Headless Qt5 tests for the standalone editor and its project copy."""
import _repo  # Set up project imports for direct test execution.
import gettext
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
try:
    from PyQt5 import QtCore as C, QtWidgets as Q
    from PyQt5.QtTest import QTest
except ImportError:
    raise unittest.SkipTest("PyQt5 required")

ROOT = Path(__file__).resolve().parents[1]
if (ROOT / "help_editor255.py").exists():
    import help_editor255 as he
    SAMPLE = ROOT / "help254.po"
else:
    from tools import help_editor254 as he
    SAMPLE = ROOT / "data/help/help254.po"


class Editor255(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not Q.QApplication.instance():
            C.QCoreApplication.setAttribute(C.Qt.AA_DontUseNativeDialogs)
        cls.app = Q.QApplication.instance() or Q.QApplication([])
        cls.editor = he.editor_class()

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.po = self.root / "Quelle.po"
        self.po.write_bytes(SAMPLE.read_bytes())
        self.e = self.editor(self.po)
        self.e.show()
        self.app.processEvents()

    def tearDown(self):
        self.e.hide()
        self.e.deleteLater()
        C.QCoreApplication.sendPostedEvents(None, C.QEvent.DeferredDelete)

    def click_link(self, label):
        preview = self.e.preview
        cursor = preview.document().find(label)
        self.assertFalse(cursor.isNull())
        cursor.setPosition(cursor.selectionStart() + 1)
        preview.setTextCursor(cursor)
        preview.ensureCursorVisible()
        point = preview.cursorRect(cursor).center()
        self.assertTrue(preview.anchorAt(point))
        QTest.mouseClick(preview.viewport(), C.Qt.LeftButton, pos=point)
        self.app.processEvents()

    def test_links_and_images(self):
        self.click_link("HTML, Bilder")
        self.assertEqual(self.e.current, "/foo/bar.html")
        self.assertEqual(self.e.ids.currentItem().text(), self.e.current)
        self.assertEqual(self.e.key.text(), self.e.current)
        self.assertEqual(self.e.text.toPlainText(), self.e.entries[self.e.current])
        doc = self.e.preview.document()
        self.assertEqual(doc.images["/img/bild.png"].size(), C.QSize(32, 32))
        self.click_link("index")
        self.assertEqual(self.e.current, "index")
        self.e.back.click()
        self.assertEqual(self.e.current, "/foo/bar.html")
        self.e.select("/img/bild.png")
        self.assertIn("32 × 32", self.e.preview.toPlainText())

    def test_live_and_anchor(self):
        self.e.resize(900, 395)
        self.e.text.setPlainText('<a href="#unten">Springen</a>' + "<p>Ein Absatz</p>" * 25
                                 + '<h2 id="unten">Ziel</h2><img src="img/bild.png">')
        QTest.qWait(240)
        self.assertIn("Ziel", self.e.preview.toPlainText())
        self.assertFalse(self.e.preview.document().images["/img/bild.png"].isNull())
        self.click_link("Springen")
        self.assertGreater(self.e.preview.verticalScrollBar().value(), 0)
        self.assertEqual(self.po.read_bytes(), SAMPLE.read_bytes())
        self.e.text.setPlainText('<img src="data:image/png;base64,' +
                                 self.e.entries['/img/bild.png'] + '">')
        QTest.qWait(240)
        self.assertFalse(next(iter(self.e.preview.document().images.values())).isNull())

    def test_unsaved_and_unknown(self):
        self.e.text.setPlainText('<a href="/paint.html">Bild</a><a href="/none">Unbekannt</a>')
        QTest.qWait(240)
        self.click_link("Unbekannt")
        self.assertIn("/none", self.e.statusBar().currentMessage())
        with patch.object(Q.QMessageBox, "question", return_value=Q.QMessageBox.Cancel):
            self.click_link("Bild")
        self.assertEqual(self.e.current, "index")
        with patch.object(Q.QMessageBox, "question", return_value=Q.QMessageBox.Save):
            self.click_link("Bild")
        self.assertEqual(self.e.current, "/paint.html")
        self.assertIn("Unbekannt", he.read_po(self.po)["index"])

    def test_reload_and_cache(self):
        self.assertEqual(he.resolve_id({"index": "", "/img/b.png": "x"},
                                       "/foo/page.html", "../img/b.png"), "/img/b.png")
        for _ in range(10):
            self.e.refresh_preview()
        C.QCoreApplication.sendPostedEvents(None, C.QEvent.DeferredDelete)
        doc = self.e.preview.document()
        self.assertEqual(len(self.e.findChildren(type(doc))), 1)
        self.e.text.setPlainText('<img src="file:///absent.png">')
        QTest.qWait(240)
        self.assertTrue(self.e.preview.document().missing)

    def test_create_dialog(self):
        folder = self.root / "Ausgabe"
        folder.mkdir()
        target = folder / "Meine Hilfe.mo"
        seen = []

        def select_destination():
            dialog = self.app.activeModalWidget()
            if not isinstance(dialog, Q.QFileDialog):
                if dialog:
                    dialog.reject()
                return
            seen.append(dialog.acceptMode())
            dialog.setDirectory(str(folder))
            edit = dialog.findChild(Q.QLineEdit, "fileNameEdit")
            if not edit:
                dialog.reject()
                return
            edit.selectAll()
            QTest.keyClicks(edit, target.stem)
            C.QTimer.singleShot(60, dialog.accept)

        create = next(b for b in self.e.findChildren(Q.QPushButton) if b.text() == "Create")
        C.QTimer.singleShot(100, select_destination)
        QTest.mouseClick(create, C.Qt.LeftButton)
        self.assertEqual(seen, [Q.QFileDialog.AcceptSave])
        self.assertEqual(self.po.read_bytes(), SAMPLE.read_bytes())
        with target.open("rb") as f:
            translations = gettext.GNUTranslations(f)
        for key, value in self.e.entries.items():
            if key:
                self.assertEqual(translations.gettext(key), value)

    def test_cancel_source_and_overwrite(self):
        with patch.object(Q.QFileDialog, "getSaveFileName", return_value=("", "")):
            self.assertFalse(self.e.create())
        with patch.object(Q.QFileDialog, "getSaveFileName", return_value=(str(self.po), "")), \
             patch.object(Q.QMessageBox, "warning"):
            self.assertFalse(self.e.create())
        self.assertEqual(self.po.read_bytes(), SAMPLE.read_bytes())
        target = self.root / "test.mo"
        target.write_bytes(b"untouched")
        with patch.object(Q.QFileDialog, "getSaveFileName",
                          return_value=(str(target.with_suffix("")), "")), \
             patch.object(Q.QMessageBox, "question", return_value=Q.QMessageBox.No):
            self.assertFalse(self.e.create())
        self.assertEqual(target.read_bytes(), b"untouched")


if __name__ == "__main__":
    unittest.main()
