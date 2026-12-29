"""Host tests for the GDI32 memory raster and USER32 control list."""
import _repo  # Set up project imports for direct test execution.
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def run():
    with tempfile.TemporaryDirectory() as d:
        for name in ('gdi356', 'window357', 'hostwin357'):
            executable = Path(d) / name
            sources = [ROOT / f'tests/{name}_host.c',
                       ROOT / 'src/userland/gdi32/gdi32.c',
                       ROOT / 'src/userland/user32/controls356.c',
                       ROOT / 'tests/user32_clipboard_host.c']
            if name != 'gdi356':
                sources.append(ROOT / 'src/userland/user32/window357.c')
            if name == 'hostwin357':
                sources.append(ROOT / 'src/userland/win32/hostwin357.c')
            subprocess.run(['gcc', '-O2', '-no-pie', '-Wall', '-Wextra', '-Werror',
                            '-fsanitize=undefined', '-fno-sanitize-recover=all',
                            *map(str,sources), '-o', str(executable)], check=True)
            subprocess.run([str(executable)], check=True, timeout=10)



if __name__ == '__main__':
    run()
