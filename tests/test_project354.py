"""Exercise the Display Settings production entry point with desktop packets."""
import _repo  # Set up project imports for direct test execution.
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def run():
    with tempfile.TemporaryDirectory() as d:
        path = Path(d)
        # This compositor bridge is the final routine of the boot include.
        # Compile its production body with the process boundary stubbed out.
        bridge = (ROOT / 'src/kernel/userland/boot/mdi240.inc').read_text()
        start = bridge.index('static panel159_wire *mdi_panel240(')
        editor = (ROOT / 'src/kernel/userland/boot/editor159.inc').read_text()
        first = editor.index('static int graph_pixels392(')
        last = editor.index('#include "mdi240.inc"', first)
        (path / 'mdi_panel360_fixture.inc').write_text(editor[first:last] + bridge[start:])
        sources = ('tests/user32_clipboard_host.c', 'src/userland/user32/window357.c',
                   'src/userland/user32/controls356.c', 'src/userland/gdi32/gdi32.c')
        for fixture in ('display_widgets359_host', 'display_transport360_host', 'savefile362_host'):
            executable = path / fixture
            subprocess.run(['gcc', '-O2', '-no-pie', '-Wall', '-Wextra', '-Werror',
                            '-Wno-unused-function', '-fsanitize=undefined', '-fno-sanitize-recover=all', '-I', str(path),
                            str(ROOT / 'tests' / (fixture + '.c')),
                            *[str(ROOT / file) for file in sources], '-o', str(executable)], check=True)
            subprocess.run([str(executable)], check=True, timeout=10)



if __name__ == '__main__':
    run()
