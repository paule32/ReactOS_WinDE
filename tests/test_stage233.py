"""Regression tests for the two graphical FTP profile editors."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class Stage233(unittest.TestCase):
    @unittest.skipUnless(shutil.which("gcc"), "GCC required")
    def test_graphical_editor(self):
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d) / "ftp233.exe"
            subprocess.run(["gcc", "-O2", "-Wall", "-Wextra", "-Werror", "-no-pie",
                            "-DREDE_FTP233=1", "-DREDE_REGISTRY214=1",
                            ROOT / "src/userland/amiga/shell.c", ROOT / "src/userland/amiga/wdm.c",
                            ROOT / "src/tests/ftp233_host.c", ROOT / "src/common/sha25675.c",
                            "-o", exe], check=True)
            subprocess.run([exe], check=True, timeout=30)


if __name__ == "__main__":
    unittest.main()
