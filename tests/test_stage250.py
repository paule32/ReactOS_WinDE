"""Paint dialog events and the supervisor's verified FAT32 write path."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux host fixture")
class Paint250(unittest.TestCase):
    def run_host(self, *sources):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "host"
            subprocess.run(["gcc", "-O1", "-no-pie", "-std=c11", "-Wall", "-Wextra",
                            "-Werror", "-Wno-unused-function", "-Wno-unused-variable",
                            "-DREDE_DOS_HOST", *sources, "-o", exe, "-lm"], cwd=ROOT, check=True)
            subprocess.run([exe], cwd=ROOT, check=True, timeout=30)

    def test_save_dialog(self):
        self.run_host("src/tests/paint250_host.c")

    def test_shared_file_dialog(self):
        self.run_host("-DTEST_SHARED_FILE_DIALOG364", "src/tests/paint250_host.c",
                      "src/userland/user32/window357.c", "src/userland/user32/controls356.c",
                      "src/userland/gdi32/gdi32.c", "tests/user32_clipboard_host.c")

    def test_verified_fat_write(self):
        self.run_host("src/tests/store250_host.c", "src/native/fat32.c")
