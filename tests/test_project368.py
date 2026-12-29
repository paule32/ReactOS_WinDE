"""Host regression checks for the WordPad RTF codec."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(shutil.which("gcc"), "gcc required")
class WordPad368(unittest.TestCase):
    def test_rtf_roundtrip_and_bounds(self):
        codec = ROOT / "src/userland/win32"
        heap = ROOT / "src/userland/shell32"
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "wordpad368"
            subprocess.run([
                "gcc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror",
                "-I", str(codec), "-I", str(heap),
                str(ROOT / "src/tests/wordpad368_host.c"),
                str(codec / "wordpad_doc.c"), str(codec / "wordpad_rtf.c"), "-o", str(exe),
            ], check=True)
            subprocess.run([str(exe)], check=True, timeout=20)


if __name__ == "__main__":
    unittest.main()
