"""Real help renderer, Paint events and Qt5 gettext round trips."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import base64
import gettext
import io
import os
import shutil
import struct
import subprocess
import tempfile
import unittest
from unittest.mock import patch
from tools.help_editor254 import read_po, po_text, mo_bytes, compile_po, editor_class

ROOT = Path(__file__).resolve().parents[1]
SAMPLE = ROOT / "data/help/help254.po"


class Help254(unittest.TestCase):
    def test_roundtrip(self):
        value = '  "Hallo" <b>Welt</b>\\Test\n\nÄöü ß\n'
        entries = {"index": value, "/foo/bar.html": "ok"}
        with tempfile.TemporaryDirectory() as work:
            po = Path(work) / "HELP.po"
            po.write_text(po_text(entries), encoding="utf-8")
            self.assertIn(r'\"Hallo\"', po.read_text(encoding="utf-8"))
            self.assertEqual(value, read_po(po)["index"])
            mo = po.with_suffix(".mo")
            compile_po(po, mo)
            self.assertEqual(value, gettext.GNUTranslations(io.BytesIO(mo.read_bytes())).gettext("index"))
            self.assertRaises(ValueError, mo_bytes, {"other": "No home"})
            po.write_text('msgid "a"\nmsgstr ""\n\nmsgid "a"\nmsgstr "b"\n', encoding="utf-8")
            self.assertRaises(ValueError, read_po, po)

    @unittest.skipUnless(shutil.which("gcc") and os.name == "posix", "GCC host test")
    def test_apps(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            mo = root / "HELP.MO"
            compile_po(SAMPLE, mo)
            for name in ("help254", "about254"):
                exe = root / name
                subprocess.run(["gcc", "-O1", "-no-pie", "-Wall", "-Wextra", "-Werror",
                                "-Wno-unused-variable", "-Wno-unused-function", "-DREDE_DOS_HOST",
                                f"src/tests/{name}_host.c", "-o", exe, "-lm"], check=True, cwd=ROOT)
                subprocess.run([exe, mo], check=True, timeout=10)
                if name == "help254":
                    for compressed in (False, True):
                        compile_po(SAMPLE, mo, compress=compressed)
                        if compressed:
                            subprocess.run([exe, mo], check=True, timeout=10)
                        raw = bytearray(mo.read_bytes())
                        count = struct.unpack_from("<I", raw, 8)[0]
                        for i in range(0, 28 + count*16, 4):
                            raw[i:i+4] = reversed(raw[i:i+4])
                        mo.write_bytes(raw)
                        subprocess.run([exe, mo], check=True, timeout=10)
                    compile_po(SAMPLE, mo)

    def test_editor(self):
        os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
        try:
            from PyQt5.QtWidgets import QApplication, QFileDialog, QMessageBox
        except ImportError:
            self.skipTest("PyQt5 required")
        app = QApplication.instance() or QApplication([])
        window = editor_class()(SAMPLE)
        self.assertEqual(window.ids.count(), 6)
        window.blank()
        with tempfile.TemporaryDirectory() as work:
            po = Path(work) / "help.po"
            pic = ROOT / "data/icons/info.bmp"
            window.key.setText("index")
            window.text.setPlainText('Test\n\n"Hallo"')
            with patch.object(QFileDialog, "getSaveFileName", return_value=(str(po), "")):
                self.assertTrue(window.save())
            window.new()
            self.assertFalse(window.key.text() or window.text.toPlainText())
            with patch.object(QFileDialog, "getOpenFileName", return_value=(str(pic), "")):
                window.image()
            self.assertEqual(base64.b64decode(window.text.toPlainText()), pic.read_bytes())
            self.assertTrue(window.save())
            window.ids.setCurrentRow(0)
            self.assertEqual(window.text.toPlainText(), 'Test\n\n"Hallo"')
            mo = po.with_suffix(".mo")
            with patch.object(QFileDialog, "getSaveFileName", return_value=(str(mo), "")):
                window.create()
            with mo.open("rb") as f:
                self.assertEqual(gettext.GNUTranslations(f).gettext("index"), 'Test\n\n"Hallo"')
            window.ids.setCurrentRow(1)
            with patch.object(QMessageBox, "question", return_value=QMessageBox.Yes):
                window.delete()
            self.assertEqual(window.ids.count(), 1)
            self.assertNotIn("/img/info.bmp", read_po(po))
        window.close()
        app.processEvents()
