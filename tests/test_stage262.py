"""DBASEW streaming and compiled data beyond 32 MiB."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class Dbasew262(unittest.TestCase):
    @unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
    def test_large_programs(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "dbasew262"
            subprocess.run(["gcc", "-O2", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-Wno-unused-function", "-Wno-misleading-indentation", "-DREDE_DBASEW262",
                            "src/tests/dbasew262_host.c", "src/userland/dbasec/parser.c",
                            "src/userland/dbasec/preproc218.c", "-o", exe], cwd=ROOT, check=True)
            subprocess.run([exe], cwd=ROOT, check=True, timeout=100)


if __name__ == "__main__":
    unittest.main()
