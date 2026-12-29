"""Build and run Project 350's registry/supervisor and panel host tests."""
import _repo  # Set up project imports for direct test execution.
import subprocess, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def run():
    k=ROOT/'src/kernel/userland';n=ROOT/'src/native'
    with tempfile.TemporaryDirectory() as d:
        exe=Path(d)/'registry350'
        subprocess.run(['gcc','-DREDE_DOS_HOST','-O1','-Wall','-Wextra','-Werror',
                        '-Wno-misleading-indentation',str(ROOT/'src/tests/display350_host.c'),
                        *map(str,sorted(k.glob('*.c'))),str(n/'fat32.c'),
                        *[str(n/'network'/f) for f in ('network.c','dns.c','net.c')],'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True,timeout=40)
        exe=Path(d)/'panel350'
        subprocess.run(['gcc','-O1','-no-pie','-Wall','-Wextra','-Werror',
                        '-Wno-unused-function','-Wno-unused-variable',
                        str(ROOT/'tests/display_panel350_host.c'),
                        *[str(ROOT/f) for f in ('src/userland/user32/window357.c',
                            'src/userland/user32/controls356.c','src/userland/gdi32/gdi32.c',
                            'tests/user32_clipboard_host.c')],'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True,timeout=10)
if __name__=='__main__':run()
