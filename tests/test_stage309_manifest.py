"""The PE manifest must match the build recipe before toolchain work."""
import _repo  # Set up project imports for direct test execution.
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from tools import build_shell54
from tools.source_manifest import shell_sources

ROOT = Path(__file__).resolve().parents[1]
REQUIRED = {
    'src/userland/advapi32/advapi32.c',
    'src/userland/gdi32/gdi32.c',
    'src/userland/user32/controls356.c',
    'src/userland/user32/window357.c',
    'src/userland/win32/hostwin357.c',
    'src/userland/win32/display359.c',
}


class Stage309Manifest(unittest.TestCase):
    def test_release_registers_every_new_translation_unit(self):
        allowed = build_shell54.check_stage309_sources(ROOT)
        gui = json.loads((ROOT/'manifests/reactos_gui.json').read_text(encoding='utf-8'))
        self.assertLessEqual(REQUIRED, set(gui['groups']['pe32']))
        self.assertLessEqual({(ROOT/p).resolve() for p in REQUIRED}, allowed)

    def test_overlay_with_older_manifest_stops_before_toolchain_and_rdp(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root/'manifests').mkdir()
            for group in ('userland', 'dbase', 'reactos_gui', 'amiga'):
                name = group+'.json'
                data = json.loads((ROOT/'manifests'/name).read_text(encoding='utf-8'))
                data['groups']['pe32'] = [x for x in data['groups']['pe32'] if x not in REQUIRED]
                for filename in data['groups']['pe32']:
                    target = root/filename
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.touch()
                (root/'manifests'/name).write_text(json.dumps(data), encoding='utf-8')
            for filename in REQUIRED:
                target = root/filename
                target.parent.mkdir(parents=True, exist_ok=True)
                target.touch()
            # New C source files exist. The historical compile check would
            # nevertheless reject all of them against this older manifest.
            allowed = shell_sources(root)
            self.assertTrue(all((root/p).resolve() not in allowed for p in REQUIRED))
            with patch.object(build_shell54, 'ROOT', root), \
                 patch.object(build_shell54, 'pe_tools') as pe_tools, \
                 patch.object(build_shell54.subprocess, 'run') as command:
                with self.assertRaises(build_shell54.Stage309SourceManifestError) as caught:
                    build_shell54.build(pack=True, rdp=16)
                pe_tools.assert_not_called()
                command.assert_not_called()
            self.assertIn(str(root/'manifests/reactos_gui.json'), str(caught.exception))
            for filename in REQUIRED:
                self.assertIn(filename, str(caught.exception))


if __name__ == '__main__':
    unittest.main()
