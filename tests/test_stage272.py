"""Form geometry and mouse regression tests using the two PE interpreter targets."""
import _repo  # Set up project imports for direct test execution.
import platform
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FORM = """f = NEW Sample()
? f.Height
f.ReadModal()
? "closed"
f.Free()
CLASS BaseWindow OF FORM
  WITH (THIS)
    Left = 143
    Top = 101
    Width = 401
    Height = 100
  ENDWITH
ENDCLASS
CLASS Sample OF BaseWindow
  THIS.B = NEW PUSHBUTTON(THIS, "Resize")
  WITH (THIS.B)
    Left = 296
    Top = 40
    Width = 83
    Height = 27
    OnClick = CLASS::ResizeForm
  ENDWITH
  PROCEDURE ResizeForm(Sender)
    IF THIS.Height == 100
      THIS.Height = THIS.Height + 1
    ELSE
      THIS.Top = 109
      THIS.Width = 951
      THIS.Height = 701
    ENDIF
    ? THIS.Height
    RETURN
ENDCLASS
"""


@unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
class Project272(unittest.TestCase):
    def run_target(self, gui):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "geometry272"
            (exe.parent / "FORM1.WFM").write_text(FORM, encoding="ascii")
            flags = ["-DAPP160_ROLE=18", "-DREDE_DBASEW262"] if gui else []
            subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-Wno-misleading-indentation", "-Wno-unused-function", *flags,
                            "src/tests/geometry272_host.c", "src/userland/dbasec/parser.c",
                            "src/userland/dbasec/preproc218.c", "-o", exe], cwd=ROOT, check=True)
            subprocess.run([exe], cwd=work, check=True, timeout=15)

    def test_win32_pixels(self):
        self.run_target(True)

    def test_dos32_cells(self):
        self.run_target(False)


if __name__ == "__main__":
    unittest.main()
