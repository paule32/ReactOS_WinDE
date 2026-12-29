"""Form Designer docking gestures and per-document scrolling."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
class Project276(unittest.TestCase):
    def test_resize_and_scroll(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "docks276"
            subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-Wno-misleading-indentation", "-Wno-unused-function",
                            "src/tests/docks276_host.c", "-o", exe], cwd=ROOT, check=True)
            subprocess.run([exe], cwd=ROOT / "examples/designer275", check=True, timeout=20)


if __name__ == "__main__":
    unittest.main()
