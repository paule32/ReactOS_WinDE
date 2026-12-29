"""Use the same WFM files first in DBIDE and then in the independent GUI runtime."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
class Project273(unittest.TestCase):
    def test_form_designer(self):
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work)
            sample = (ROOT / "data/project/FORM1.WFM").read_text(encoding="ascii")
            source = sample.replace("\n", "\r\n").encode("ascii")
            (folder / "SAMPLE.WFM").write_bytes(source)
            flags = ["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                     "-Wno-misleading-indentation", "-Wno-unused-function"]
            for name, args in (
                ("designer273", []),
                ("layout273", ["-DREDE_DBASEW262", "src/userland/dbasec/parser.c",
                               "src/userland/dbasec/preproc218.c"]),
            ):
                exe = folder / name
                subprocess.run([*flags, "src/tests/" + name + "_host.c", *args, "-o", exe],
                               cwd=ROOT, check=True)
                subprocess.run([exe], cwd=work, check=True, timeout=20)
            edited = (folder / "EDITED.WFM").read_bytes()
            # Apart from the four pixel values and the new button, all source
            # bytes including DOS32, whitespace, CRLF and event code must match.
            start = edited.index(b"#ifdef WIN32\r\n  THIS.PushButton1")
            end = edited.index(b"  PRIVATE PROCEDURE", start)
            for before, after in ((b"Left = 28", b"Left = 41"), (b"Top = 48", b"Top = 31"),
                                  (b"Width = 108", b"Width = 129"), (b"Height = 24", b"Height = 29")):
                source = source.replace(before, after)
            self.assertEqual(source, edited[:start] + edited[end:])
            self.assertNotIn(b"\n", edited.replace(b"\r\n", b""))
            self.assertEqual((folder / "LARGE.WFM").read_bytes().count(b"NEW PUSHBUTTON"), 16)


if __name__ == "__main__":
    unittest.main()
