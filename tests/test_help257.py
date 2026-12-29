"""Regression suite for the Qt5 tools, compatible with the source distribution."""
import _repo  # Set up project imports for direct test execution.
import base64
import gettext
import io
import os
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
ROOT = Path(__file__).resolve().parents[1]
PROJECT = (ROOT / "tools/help_editor.py").is_file()
if PROJECT:
    from tools import help_editor as he
    SAMPLE = ROOT / "data/help/help254.po"
else:
    import help_editor as he
    SAMPLE = ROOT / "help254.po"


class Fixture(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.mo = Path(work.name) / "Hilfe.mo"
        self.entries = he.read_po(SAMPLE)


class Catalog(Fixture):
    def test_roundtrip(self):
        for compressed in (False, True):
            he.compile_po(SAMPLE, self.mo, compress=compressed)
            self.assertEqual(he.read_mo(self.mo), self.entries)
            data = self.mo.read_bytes()
            tr = gettext.GNUTranslations(io.BytesIO(data))
            for key, text in self.entries.items():
                if not key:
                    continue
                stored = tr.gettext(key)
                if compressed and key != "/img/bild.png":
                    self.assertTrue(stored.startswith("Z1:"))
                    self.assertTrue(stored.isascii())
                    self.assertNotIn("\0", stored)
                else:
                    self.assertEqual(stored, text)
            count = struct.unpack_from("<I", data, 8)[0]
            swapped = bytearray(data)
            for i in range(0, 28 + count*16, 4):
                swapped[i:i+4] = reversed(data[i:i+4])
            self.mo.write_bytes(swapped)
            self.assertEqual(he.read_mo(self.mo), self.entries)
        self.assertLess(len(data), len(he.mo_bytes(self.entries)))

    def test_limits_and_literal(self):
        entries = {"index": "Z1:Literal", "empty": "", "u": "ä\n😀",
                   "full": "A" * he.MAX_HTML, "logo": self.entries["/img/bild.png"]}
        for mode in (False, True):
            self.mo.write_bytes(he.mo_bytes(entries, mode))
            self.assertEqual(he.read_mo(self.mo), {"": he.HEADER, **entries})
        for bad in ("A" * (he.MAX_HTML + 1), "x\0y"):
            self.assertRaises(ValueError, he.mo_bytes, {"index": bad}, True)

    def test_corruption(self):
        data = he.mo_bytes({"index": "<h1>Hello</h1>"}, True)
        start = data.index(b"Z1:") + 3
        stream = base64.b64decode(data[start:-1])
        for bad in (data[:26], data[:-1], data[:12] + b"\xff"*4 + data[16:],
                    data[:start] + b"!" + data[start+1:],
                    data[:start] + base64.b64encode(stream[:-1] + bytes([stream[-1]^1])) + b"\0",
                    data[:start] + base64.b64encode(b"\xff"*4 + stream[4:]) + b"\0"):
            self.mo.write_bytes(bad)
            self.assertRaises(ValueError, he.read_mo, self.mo)


try:
    from PyQt5 import QtCore as C, QtGui as G, QtWidgets as Q
    from PyQt5.QtTest import QTest
    if PROJECT:
        from tools.help_viewer import Viewer
    else:
        from help_viewer import Viewer
except ModuleNotFoundError as e:
    if e.name != "PyQt5":
        raise
    Q = None


@unittest.skipIf(Q is None, "Install PyQt5 to test the GUI")
class Widgets(Fixture):
    @classmethod
    def setUpClass(cls):
        cls.app = Q.QApplication.instance() or Q.QApplication([])
        cls.editor = he.editor_class()

    def setUp(self):
        super().setUp()
        self.po = self.mo.with_suffix(".po")
        self.po.write_bytes(SAMPLE.read_bytes())
        self.e = self.editor(self.po)
        self.e.show()
        self.app.processEvents()

    def tearDown(self):
        for window in (self.e, getattr(self, "v", None)):
            if window:
                window.hide()
                window.deleteLater()
        C.QCoreApplication.sendPostedEvents(None, C.QEvent.DeferredDelete)

    def test_scroll_and_split(self):
        e = self.e
        self.assertEqual(e.splitter.count(), 3)
        before = e.splitter.sizes()
        e.splitter.moveSplitter(before[0]+40, 1)
        self.assertGreater(e.splitter.sizes()[0], before[0])
        e.splitter.moveSplitter(sum(before[:2])-40, 2)
        self.assertGreater(e.splitter.sizes()[2], before[2])
        e.text.setPlainText("\n".join(["a"*160] * 100))
        self.app.processEvents()
        self.assertEqual(e.text.lineWrapMode(), Q.QPlainTextEdit.NoWrap)
        self.assertEqual(e.text.document().firstBlock().layout().lineCount(), 1)
        for bar, mod in ((e.text.verticalScrollBar(), C.Qt.NoModifier),
                         (e.text.horizontalScrollBar(), C.Qt.ShiftModifier)):
            self.assertTrue(bar.isVisible())
            self.assertGreater(bar.maximum(), 0)
            for delta in (-120, 120):
                event = G.QWheelEvent(C.QPointF(5, 5), C.QPointF(5, 5), C.QPoint(),
                                      C.QPoint(0, delta), C.Qt.NoButton, mod,
                                      C.Qt.NoScrollPhase, False)
                self.app.sendEvent(e.text.viewport(), event)
                self.assertEqual(bar.value() > 0, delta < 0)

    def test_menus_and_shortcuts(self):
        e = self.e
        actions = e.menuBar().actions()
        self.assertEqual([a.text() for a in actions], ["File", "Edit", "Help"])
        self.assertEqual([[a.text() for a in m.menu().actions()] for m in actions],
                         [["New", "Open", "Save", "", "Exit"],
                          ["Undo", "Redo", "", "Cut", "Copy", "Paste", "", "Select All",
                           "", "Compress Text"], ["About ..."]])
        edit = e.text
        edit.setFocus()
        edit.setPlainText("Beispiel")
        for key, expected in ((C.Qt.Key_A, "Beispiel"), (C.Qt.Key_C, "Beispiel"),
                              (C.Qt.Key_X, ""), (C.Qt.Key_Z, "Beispiel"), (C.Qt.Key_Y, ""),
                              (C.Qt.Key_V, "Beispiel")):
            QTest.keyClick(edit, key, C.Qt.ControlModifier)
            self.assertEqual(edit.toPlainText(), expected, key)
        e.commands["Select All"].trigger()
        e.commands["Cut"].trigger()
        self.assertFalse(edit.toPlainText())
        e.commands["Paste"].trigger()
        self.assertEqual(edit.toPlainText(), "Beispiel")
        QTest.keyClick(edit, C.Qt.Key_S, C.Qt.ControlModifier)
        self.assertEqual(he.read_po(self.po)["index"], "Beispiel")
        with patch.object(Q.QMessageBox, "about") as about:
            QTest.keyClick(e.key, C.Qt.Key_F1)
            about.assert_called_once()
        QTest.keyClick(e.key, C.Qt.Key_N, C.Qt.ControlModifier)
        self.assertFalse(e.key.text())
        with patch.object(Q.QFileDialog, "getOpenFileName", return_value=(str(self.po), "")):
            QTest.keyClick(e.key, C.Qt.Key_O, C.Qt.ControlModifier)
        self.assertEqual(e.current, "index")
        QTest.keyClick(e.key, C.Qt.Key_F4, C.Qt.ControlModifier)
        self.assertFalse(e.isVisible())

    def test_create_and_view(self):
        self.assertFalse(self.e.compress_text.isChecked())
        self.e.compress_text.trigger()
        with patch.object(Q.QFileDialog, "getSaveFileName", return_value=(str(self.mo), "")):
            self.assertTrue(self.e.create())
        self.assertEqual(self.po.read_bytes(), SAMPLE.read_bytes())
        self.assertIn(b"Z1:", self.mo.read_bytes())
        self.v = v = Viewer(self.mo)
        v.resize(850, 420)
        v.show()
        self.app.processEvents()
        self.assertEqual(v.current, "index")
        self.assertEqual(v.entries, self.entries)
        v.follow_link(C.QUrl("#keys"))
        self.assertGreater(v.position()[1], 0)
        v.back.trigger()
        self.assertEqual(v.position()[1], 0)
        cursor = v.preview.document().find("HTML, Bilder")
        cursor.setPosition(cursor.selectionStart() + 1)
        v.preview.setTextCursor(cursor)
        v.preview.ensureCursorVisible()
        QTest.mouseClick(v.preview.viewport(), C.Qt.LeftButton, pos=v.preview.cursorRect(cursor).center())
        self.assertEqual(v.current, "/foo/bar.html")
        self.assertEqual(v.preview.document().images["/img/bild.png"].size(), C.QSize(32, 32))
        v.back.trigger()
        self.assertEqual(v.current, "index")
        v.forward.trigger()
        self.assertEqual(v.current, "/foo/bar.html")
        v.search.setText("bild.png")
        v.ids.setCurrentItem(v.ids.findItems("/img/bild.png", C.Qt.MatchExactly)[0])
        self.assertIn("32 × 32", v.preview.toPlainText())
        v.home.trigger()
        self.assertEqual(v.current, "index")
        self.mo.write_bytes(b"bad")
        with patch.object(Q.QMessageBox, "warning"):
            self.assertFalse(v.load(self.mo))
        self.assertEqual(v.current, "index")


if __name__ == "__main__":
    unittest.main()
