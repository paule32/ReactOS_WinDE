"""Host tests for the Fix 59 UTF-8 editor and VGA glyph upload."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, shutil, subprocess, sys, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
@unittest.skipUnless(sys.platform.startswith('linux') and shutil.which('clang'),'Linux/Clang host test')
class Utf8Editor59(unittest.TestCase):
    def run_c(self,source,*more):
        with tempfile.TemporaryDirectory() as d:
            exe=pathlib.Path(d)/'utf59'
            subprocess.run(['clang','-Wall','-Wextra','-Werror','-no-pie','-DREDE_SHELL54','-DREDE_TEXTUI_MODULE',str(ROOT/source),*(str(ROOT/p) for p in more),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
    def test_shell_editor(self):
        self.run_c('tests/utf8_59_host.c','src/userland/tvision/tvision.c','src/userland/shell32/fsproxy.c')
    def test_vga_registers(self):
        self.run_c('tests/vga_font59_host.c')
    def test_iso_fixture(self):
        text=(ROOT/'docs/tests/UTF8TEST.TXT').read_bytes().decode('utf-8',errors='strict')
        self.assertTrue(all(chr(cp) in text for cp in range(256)))
        self.assertTrue(all(bytes([b]).decode('cp1252') in text for b in range(128,160) if b not in (129,141,143,144,157)))
        self.assertLess(len(text.encode('utf-8')),8192)
