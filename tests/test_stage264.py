"""Both dBASE environments execute the same unmodified TARGET.PRG."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
EXAMPLE = str(ROOT / "examples/env264/TARGET.PRG")
HOST = "src/tests/env264_host.c"


class Environment264(unittest.TestCase):
    @unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
    def test_win32(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "env264"
            subprocess.run(["gcc", "-O2", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-Wno-unused-function", "-Wno-misleading-indentation", "-DREDE_DBASEW262",
                            HOST, "src/userland/dbasec/parser.c", "src/userland/dbasec/preproc218.c",
                            "-o", exe], cwd=ROOT, check=True)
            subprocess.run([exe, EXAMPLE], check=True, timeout=15)

    @unittest.skipUnless(shutil.which("clang"), "clang required")
    def test_dos32(self):
        from test_stage144 import Stage144
        Stage144()._editor_run(HOST, [[EXAMPLE]], preprocess=True)


if __name__ == "__main__":
    unittest.main()
