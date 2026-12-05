"""Stage 114 UI and DNS control through the production C shell."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, shutil, subprocess, sys, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
@unittest.skipUnless(sys.platform.startswith('linux') and shutil.which('clang'),'clang required for host shell test')
class UI114(unittest.TestCase):
    def test_file_lists_help_dns(self):
        with tempfile.TemporaryDirectory() as d:
            exe=pathlib.Path(d)/'ui114'
            subprocess.run(['clang','-Wall','-Wextra','-Werror','-no-pie','-DREDE_SHELL54','-DREDE_TEXTUI_MODULE',str(ROOT/'tests/ui114_host.c'),str(ROOT/'src/userland/tvision/tvision.c'),str(ROOT/'src/userland/shell32/fsproxy.c'),str(ROOT/'src/common/sha25675.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
