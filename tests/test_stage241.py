"""Host regression for the Stage 241 project manager."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class Project241(unittest.TestCase):
    @unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
    def test_project_actions(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "project241"
            subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-Wno-unused-function", "src/tests/project241_host.c", "-o", exe],
                           cwd=ROOT, check=True)
            subprocess.run([exe], cwd=ROOT, check=True, timeout=15)


if __name__ == "__main__":
    unittest.main()
