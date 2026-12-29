"""Exercise Stage 193's editor model and recursive folder operations."""
import _repo  # Set up project imports for direct test execution.
import shutil, subprocess, tempfile, unittest
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
class Folders193(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'), 'gcc required')
    def test_folder_snapshot_and_navigation(self):
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d) / 'folders193'
            subprocess.run(['gcc', '-no-pie', '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', '-Wno-misleading-indentation', '-DREDE_SHELL54=1', '-DREDE_TEXTUI_MODULE=1', str(ROOT/'src/tests/folders193_host.c'), '-o', str(exe)], check=True)
            subprocess.run([str(exe)], check=True, timeout=10)
if __name__ == '__main__':
    unittest.main()
