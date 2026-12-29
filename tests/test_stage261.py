"""Large Project Manager documents and DOS Prompt file executables."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import struct
import subprocess
import tempfile
import unittest

from tools.build_shell54 import FILE_TOOLS261

ROOT = Path(__file__).resolve().parents[1]
FLAGS = ["gcc", "-O1", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
         "-Wno-unused-function"]


@unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
class Project261(unittest.TestCase):
    def fixture(self, name, tools=False):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / name
            objects = []
            if tools:
                for role, entry in enumerate(("md261", "cp261", "mv261", "rm261"), 1):
                    obj = Path(work) / (entry + ".o")
                    subprocess.run([*FLAGS, f"-Dapp_entry={entry}", f"-DFILE_ROLE261={role}",
                                    "-c", "src/userland/netapps/file261.c", "-o", obj],
                                   cwd=ROOT, check=True)
                    objects.append(obj)
            subprocess.run([*FLAGS, f"src/tests/{name}_host.c", *objects, "-o", exe],
                           cwd=ROOT, check=True)
            subprocess.run([exe], cwd=ROOT, check=True, timeout=30)

    def test_large_editor(self):
        self.fixture("project261")

    def test_named_projects(self):
        self.fixture("named261")

    def test_file_commands(self):
        self.fixture("files261", True)

    @unittest.skipUnless((ROOT / "dist/shell54/MD.EXE").exists(), "PE build required")
    def test_console_pe(self):
        self.assertEqual(len(FILE_TOOLS261), 7)
        for name in FILE_TOOLS261:
            data = (ROOT / "dist/shell54" / name).read_bytes()
            pe = struct.unpack_from("<I", data, 60)[0]
            self.assertEqual(data[pe:pe+6], b"PE\0\0L\1")
            self.assertEqual(struct.unpack_from("<H", data, pe+24)[0], 0x10b)
            self.assertEqual(struct.unpack_from("<H", data, pe+24+68)[0], 3)


if __name__ == "__main__":
    unittest.main()
