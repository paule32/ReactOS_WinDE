"""Regression tests for opening a WFM via F4 and the two designer buttons."""
import _repo  # Set up project imports for direct test execution.
import platform
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
class Project274(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        temp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(temp.cleanup)
        cls.folder = Path(temp.name)
        cls.sample = (ROOT / "data/project/FORM1.WFM").read_text(encoding="ascii")
        for exe, extra in [
            ("designer274", []),
            ("layout274", ["-DREDE_DBASEW262", "src/userland/dbasec/parser.c",
                           "src/userland/dbasec/preproc218.c"]),
        ]:
            subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-Wno-misleading-indentation", "-Wno-unused-function",
                            f"src/tests/{exe}_host.c", *extra, "-o", cls.folder / exe],
                           cwd=ROOT, check=True)

    def verify(self, mode, text, run=False):
        data = text.replace("\n", "\r\n").encode("ascii")
        src = self.folder / "FORM1.WFM"
        src.write_bytes(data)
        result = self.folder / "RESULT.WFM"
        result.unlink(missing_ok=True)
        for exe in (["designer274", "layout274"] if run else ["designer274"]):
            subprocess.run([self.folder / exe, mode], cwd=self.folder, check=True, timeout=10)
        self.assertEqual(src.read_bytes(), data)
        if run:
            return result.read_bytes()

    def test_project_source_and_running_form(self):
        for mode in ("button", "f4", "source", "running", "project-empty", "unchanged-path", "via-path"):
            with self.subTest(mode=mode):
                self.verify(mode, self.sample)

    def test_missing(self):
        src = self.folder / "FORM1.WFM"
        src.unlink(missing_ok=True)
        subprocess.run([self.folder / "designer274", "missing"], cwd=self.folder,
                       check=True, timeout=10)
        self.assertFalse(src.exists())

    def test_cell_form(self):
        old = re.sub(r"#ifdef WIN32\n.*?#else\n(.*?)#endif\n", r"\1", self.sample, flags=re.S)
        for mode in ("legacy-move", "key-add"):
            with self.subTest(mode=mode):
                result = self.verify(mode, old, True)
                restored = re.sub(rb"#ifdef WIN32\r\n.*?#endif\r\n", b"", result, flags=re.S)
                self.assertEqual(restored, old.replace("\n", "\r\n").encode("ascii"))

    def test_empty(self):
        self.verify("empty", "", True)

    def test_nested_win32(self):
        self.verify("nested", """#ifdef WIN32
f=NEW Form1()
f.ReadModal()
CLASS Form1 OF FORM
  WITH (THIS)
    Width=354
    Height=100
    THIS.Hello=NEW PUSHBUTTON(THIS, "Hi")
    WITH (THIS.Hello)
      Left=28
      Top=48
      Width=108
      Height=18
    ENDWITH
  ENDWITH
ENDCLASS
#endif
""", True)

    def test_dynamic_geometry(self):
        self.verify("dynamic", "f = NEW FORM()\nf.Width = 140 + 20\nf.ReadModal()\n")
