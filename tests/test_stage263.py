"""Long runs and Ctrl+Break through the real interpreter."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class Break263(unittest.TestCase):
    @unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
    def test_interrupt(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "break263"
            subprocess.run(["gcc", "-O2", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-Wno-unused-function", "-Wno-misleading-indentation", "-DREDE_DBASEW262", "-DREDE_TEST_BREAK263",
                            "src/tests/break263_host.c", "src/drivers/usb/hid_keyboard.c", "src/userland/dbasec/parser.c",
                            "src/userland/dbasec/preproc218.c", "-o", exe], cwd=ROOT, check=True)
            subprocess.run([exe], cwd=ROOT, check=True, timeout=15)


if __name__ == "__main__":
    unittest.main()
