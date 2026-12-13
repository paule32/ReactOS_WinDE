"""Host regression for the Stage 245 project manager."""
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent


class Project245(unittest.TestCase):
    @unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
    def test_window_geometry_and_capture(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "project245"
            subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-Wno-unused-function", "src/tests/mdi245_host.c", "-o", exe],
                           cwd=ROOT, check=True)
            subprocess.run([exe], cwd=ROOT, check=True, timeout=15)


if __name__ == "__main__":
    unittest.main()
