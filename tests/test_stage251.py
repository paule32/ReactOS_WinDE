"""PAINT.EXE event tests using the host compiler setup from Stage 250."""
import _repo  # Set up project imports for direct test execution.
import platform
import shutil
import unittest
import test_stage250


@unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux host fixture")
class Paint251(unittest.TestCase):
    def test_menu_and_open(self):
        test_stage250.Paint250.run_host(self, "src/tests/paint251_host.c")
