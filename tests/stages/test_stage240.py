"""Regression tests for the GUI project and independent interpreter."""
from pathlib import Path
import platform
import shutil
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent


class Project240(unittest.TestCase):
    @unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
    def test_clients(self):
        with tempfile.TemporaryDirectory() as work:
            for role in (17, 18):
                with self.subTest(role=role):
                    exe = Path(work) / f"mdi{role}"
                    sources = ["src/tests/mdi240_host.c"]
                    if role == 18:
                        sources.extend(["src/userland/dbasec/parser.c", "src/userland/dbasec/preproc218.c"])
                    subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                                    "-Wno-unused-function", "-Wno-misleading-indentation",
                                    f"-DAPP160_ROLE={role}", *sources, "-o", exe], cwd=ROOT, check=True)
                    subprocess.run([exe], cwd=ROOT / "data/project", check=True, timeout=15)

    def test_catalog(self):
        from tools.build_shell54 import GRAPH_APPS
        for role, name in [(17, "DBIDE.EXE"), (18, "DBASEW.EXE")]:
            self.assertEqual([(a, b) for a, b, k, _ in GRAPH_APPS if k == role], [(name, name)])
            path = ROOT / "dist/shell54" / name
            if not path.exists():
                self.skipTest("build_shell54.py required")
            data = path.read_bytes()
            p = struct.unpack_from("<I", data, 60)[0]
            self.assertEqual(data[p:p+6], b"PE\0\0L\1")
            self.assertEqual(struct.unpack_from("<H", data, p+24)[0], 0x10b)
            self.assertEqual(struct.unpack_from("<H", data, p+92)[0], 2)


if __name__ == "__main__":
    unittest.main()
