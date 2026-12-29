"""Both dBASE environments highlight NESTED.PRG."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
EXAMPLE = str(ROOT / "examples/env265/NESTED.PRG")
HOST = "src/tests/branches265_host.c"


class Branches265(unittest.TestCase):
    @unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
    def test_win32(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "branches265"
            subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-Wno-unused-function", "-Wno-misleading-indentation", "-DTEST_GUI265",
                            HOST,
                            "-o", exe], cwd=ROOT, check=True)
            subprocess.run([exe, EXAMPLE], check=True, timeout=15)

    @unittest.skipUnless(shutil.which("clang"), "clang required")
    def test_dos32(self):
        from test_stage144 import Stage144
        Stage144()._editor_run(HOST, [[EXAMPLE]], preprocess=True)


if __name__ == "__main__":
    unittest.main()
