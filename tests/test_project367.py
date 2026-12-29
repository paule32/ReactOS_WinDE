"""Host regression checks for the WordPad binary DOC codec."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(shutil.which("gcc"), "gcc required")
class WordPad367(unittest.TestCase):
    def test_doc_roundtrip_and_bounds(self):
        codec = ROOT / "src/userland/win32"
        heap = ROOT / "src/userland/shell32"
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "wordpad367"
            subprocess.run([
                "gcc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror",
                "-I", str(codec), "-I", str(heap),
                str(ROOT / "src/tests/wordpad367_host.c"),
                str(codec / "wordpad_doc.c"), "-o", str(exe),
            ], check=True)
            subprocess.run([str(exe)], check=True, timeout=20)


if __name__ == "__main__":
    unittest.main()
