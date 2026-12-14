"""Paint dialog events and the supervisor's verified FAT32 write path."""
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent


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

    def test_verified_fat_write(self):
        self.run_host("src/tests/store250_host.c", "src/native/fat32.c")
