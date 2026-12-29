"""Stage 159 host checks: real document code and separate PE packaging."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import shutil, subprocess, tempfile, unittest, struct, hashlib
ROOT=Path(__file__).resolve().parents[1]
class Editor159(unittest.TestCase):
    @unittest.skipUnless(shutil.which('gcc'),'gcc required')
    def test_dynamic_document(self):
        for flags in ([], ['-DTEST_SHARED_FILE_DIALOG364']):
            with self.subTest(flags=flags), tempfile.TemporaryDirectory() as d:
                exe = Path(d) / 'editor159'
                subprocess.run([
                    'gcc', '-no-pie', '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
                    '-Wno-misleading-indentation', '-DREDE_SHELL54=1', '-DREDE_TEXTUI_MODULE=1',
                    *flags, str(ROOT / 'src/tests/editor159_host.c'), '-o', str(exe)
                ], check=True)
                subprocess.run([str(exe)], check=True, timeout=10)
    def test_distinct_pe_images(self):
        directory=ROOT/'dist/shell54'
        if not (directory/'GEDIT.EXE').is_file(): self.skipTest('build_shell54.py required')
        def info(name):
            b=(directory/name).read_bytes();p=struct.unpack_from('<I',b,60)[0]
            self.assertEqual(b[p:p+4],b'PE\0\0');self.assertEqual(struct.unpack_from('<H',b,p+24)[0],0x10b)
            return struct.unpack_from('<H',b,p+24+68)[0],hashlib.sha256(b).digest()
        text,graphic=info('EDIT.EXE'),info('GEDIT.EXE')
        self.assertEqual((text[0],graphic[0]),(3,2));self.assertNotEqual(text[1],graphic[1])
    def test_separate_iso_paths(self):
        s=(ROOT/'build_iso.py').read_text();self.assertIn("apps=tree/'WIN32/APPS'",s);from tools.build_shell54 import GRAPH_APPS
        self.assertIn(('GEDIT.EXE','EDIT.EXE',1,'Text Editor'),GRAPH_APPS)
        self.assertIn("tree/'DBASE'/name",s)
        source=(ROOT/'src/kernel/userland/boot/editor159.inc').read_text()
        self.assertIn('WIN32      /APPS       /EDIT    EXE',source)
        self.assertIn('ul_spawn_source50',source)
        self.assertIn('ul_process_reap',source)
