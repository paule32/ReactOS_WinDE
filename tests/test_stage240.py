"""Regression tests for the GUI project and independent interpreter."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class Project240(unittest.TestCase):
    @unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
    def test_clients(self):
        with tempfile.TemporaryDirectory() as work:
            # Source archives omit some CD resources. Keep the MDI client
            # test self-contained without changing the project's data folder.
            samples = Path(work) / "project"
            shutil.copytree(ROOT / "data/project", samples)
            if not (samples / "TABLE1.DBF").exists():
                table = bytearray(98)
                struct.pack_into("<BBBBIHH", table, 0, 3, 126, 12, 15, 0, 97, 41)
                struct.pack_into("<11sc4xB", table, 32, b"ID", b"N", 8)
                struct.pack_into("<11sc4xB", table, 64, b"NAME", b"C", 32)
                table[-2:] = bytes((13, 26))
                (samples / "TABLE1.DBF").write_bytes(table)
            if not (samples / "README.TXT").exists():
                (samples / "README.TXT").write_text("MDI preview test", encoding="ascii")
            for role in (17, 18):
                with self.subTest(role=role):
                    exe = Path(work) / f"mdi{role}"
                    sources = ["src/tests/mdi240_host.c"]
                    if role == 18:
                        sources.extend(["src/userland/dbasec/parser.c", "src/userland/dbasec/preproc218.c"])
                    subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                                    "-Wno-unused-function", "-Wno-misleading-indentation",
                                    f"-DAPP160_ROLE={role}", *(["-DREDE_DBASEW262"] if role==18 else []), *sources, "-o", exe], cwd=ROOT, check=True)
                    subprocess.run([exe], cwd=samples, check=True, timeout=15)

    def test_catalog(self):
        from tools.build_shell54 import GRAPH_APPS
        applications = [(17, "DBIDE.EXE", "DBIDE.EXE"), (17, "GTBLEDIT.EXE", "TBLEDIT.EXE"),
                        (18, "DBASEW.EXE", "DBASEW.EXE")]
        for role, internal, name in applications:
            self.assertIn((internal, name), [(a, b) for a, b, k, _ in GRAPH_APPS if k == role])
        for _, internal, name in applications:
            path = ROOT / "dist/shell54" / internal
            if not path.exists():
                self.skipTest("build_shell54.py required")
            data = path.read_bytes()
            p = struct.unpack_from("<I", data, 60)[0]
            self.assertEqual(data[p:p+6], b"PE\0\0L\1")
            self.assertEqual(struct.unpack_from("<H", data, p+24)[0], 0x10b)
            self.assertEqual(struct.unpack_from("<H", data, p+92)[0], 2)

    def test_dbase_program_directories(self):
        from build_iso import stage_dbase_tui, stage_win32_apps
        from tools.build_shell54 import GRAPH_APPS, NET_IMAGES232
        files = {internal: internal.encode() for internal, _, _, _ in GRAPH_APPS}
        files.update({internal: internal.encode() for group in NET_IMAGES232.values() for internal in group})
        files.update({name: name.encode() for name in ('TBLEDIT.EXE', 'TBLDSG.EXE', 'NCT32.EXE',
                                                       'DBASEC.EXE', 'DBRUN.EXE', 'CONSOLE.EXE')})
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            stage_win32_apps(root, files)
            stage_dbase_tui(root, files)
            text = root / 'DBASE/TUI'
            graph = root / 'DBASE/GUI'
            self.assertEqual(sorted(p.name for p in graph.iterdir()),
                             ['DBASEW.EXE', 'DBIDE.EXE', 'DBRUN.EXE', 'TBLEDIT.EXE'])
            self.assertEqual((text/'TBLEDIT.EXE').read_bytes(), b'TBLEDIT.EXE')
            self.assertEqual((graph/'TBLEDIT.EXE').read_bytes(), b'GTBLEDIT.EXE')
            self.assertEqual((text/'DBRUN.EXE').read_bytes(), b'DBRUN.EXE')
            self.assertEqual((graph/'DBRUN.EXE').read_bytes(), b'GDBRUN.EXE')
            self.assertEqual((text/'NC32.EXE').read_bytes(), b'NCT32.EXE')
            self.assertEqual((text/'PING.EXE').read_bytes(), b'PING.EXE')
            self.assertIn('TBLEDIT.EXE', files)
            self.assertEqual((root/'WIN32/APPS/TBLEDIT.EXE').read_bytes(), b'GTBLEDIT.EXE')

if __name__ == "__main__":
    unittest.main()
