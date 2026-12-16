"""Portable host test of the exact codecs compiled into PAINT.EXE."""
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest


class Paint247(unittest.TestCase):
    @unittest.skipUnless(platform.system() != "Windows" and shutil.which("gcc"), "GCC required")
    def test_formats(self):
        root = Path(__file__).resolve().parent
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "paint247.exe"
            subprocess.run(["gcc", "-std=c11", "-O2", "-Isrc/userland/win32",
                            "src/tests/codec247_host.c", "-o", exe, "-lm"],
                           cwd=root, check=True)
            subprocess.run([exe], cwd=work, check=True, timeout=30)
