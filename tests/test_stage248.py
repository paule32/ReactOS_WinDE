"""PRG execution in the same interpreter as the Project Manager."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest


class Do248(unittest.TestCase):
    @unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "32-bit wire fixture")
    def test_program_calls(self):
        root = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "do248"
            subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-DREDE_DBASEW262", "-Wno-unused-function", "-Wno-misleading-indentation",
                            "src/tests/do248_host.c", "src/userland/dbasec/parser.c",
                            "src/userland/dbasec/preproc218.c", "-o", exe], cwd=root, check=True)
            subprocess.run([exe], cwd=root / "examples/do248", check=True, timeout=15)
