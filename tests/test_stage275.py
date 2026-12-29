"""MDI input, WFM source, GUI / DOS32 bytecode and real event callbacks."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(platform.system() == "Linux" and shutil.which("gcc"), "Linux GCC fixture")
class Project275(unittest.TestCase):
    def test_docks_and_handlers(self):
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work)

            def build_run(unit, *options):
                exe = folder / unit
                subprocess.run(["gcc", "-no-pie", "-std=c11", "-Wall", "-Wextra", "-Werror",
                                "-Wno-misleading-indentation", "-Wno-unused-function",
                                f"src/tests/{unit}_host.c", *options, "-o", exe],
                               cwd=ROOT, check=True)
                subprocess.run([exe], cwd=folder, check=True, timeout=20)

            build_run("designer275")
            file = folder / "FORM1.WFM"
            text = file.read_text(encoding="ascii")
            for handler in ("PushButton1_onClick", "Box_click", "Form_click"):
                signature = f"PROCEDURE {handler}\n"
                self.assertEqual(text.count(signature), 1)
                self.assertEqual(text.count("OnClick = class::" + handler), 1)
                text = text.replace(signature, signature + f'    ? "{handler}"\n')
            file.write_text(text, encoding="ascii")
            build_run("runtime275", "-DREDE_DBASEW262",
                      "src/userland/dbasec/parser.c", "src/userland/dbasec/preproc218.c")
            subprocess.run([folder / "runtime275", "sample"], cwd=ROOT / "examples/designer275",
                           check=True, timeout=15)
            for flags in (["-DREDE_DBASEW262"], []):
                build_run("controls275", "-DREDE_BC267", *flags,
                          "src/userland/dbasec/parser.c", "src/userland/dbasec/preproc218.c")


if __name__ == "__main__":
    unittest.main()
