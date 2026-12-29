"""Both dBASE environments highlight MAIN.PRG."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
FILES = [str(ROOT / "examples/env266" / name) for name in
         ("MAIN.PRG", "INC/CONFIG.INC", "INC/SUB/FLAGS.INC", "INC/SHARED.INC")]
HOST = "src/tests/include266_host.c"


class Includes266(unittest.TestCase):
    @unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
    def test_win32(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "include266"
            subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-Wno-unused-function", "-Wno-misleading-indentation", "-DTEST_GUI266",
                            HOST,
                            "-o", exe], cwd=ROOT, check=True)
            subprocess.run([exe, *FILES], check=True, timeout=15)

    @unittest.skipUnless(shutil.which("clang"), "clang required")
    def test_dos32(self):
        from test_stage144 import Stage144
        Stage144()._editor_run(HOST, [FILES], preprocess=True)


if __name__ == "__main__":
    unittest.main()
