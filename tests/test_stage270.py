"""Exercise DBIDE memo storage and hand off a DBF/DBT pair from the text designer."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

import test_table35

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
class Project270(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(work.cleanup)
        cls.exe = Path(work.name) / "memo270"
        subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                        "-Wno-unused-function", "src/tests/memo270_host.c", "-o", cls.exe],
                       cwd=ROOT, check=True)

    def test_memo_files(self):
        subprocess.run([self.exe], cwd=ROOT, check=True, timeout=15)

    def test_text_to_gui(self):
        designer = test_table35.DesignerTests
        designer.setUpClass()
        self.addCleanup(designer.tearDownClass)
        ui = designer()
        self.addCleanup(ui.doCleanups)
        ui.setUp()
        self.addCleanup(ui.tearDown)
        ui.start_designer("TEXT")
        ui.type("NOTES")
        ui.select_type(5)
        ui.key(scan=0x3c)
        ui.key(13)
        self.assertIn("DBF gespeichert", ui.screen())
        dbf, dbt = (self.exe.with_suffix(ext) for ext in (".DBF", ".DBT"))
        dbf.write_bytes(ui.root_file(b"TEXT    DBF"))
        dbt.write_bytes(ui.root_file(b"TEXT    DBT"))
        subprocess.run([self.exe, dbf, dbt], cwd=ROOT, check=True, timeout=15)


if __name__ == "__main__":
    unittest.main()
