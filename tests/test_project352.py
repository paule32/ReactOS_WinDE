"""Exercise the viewport planner and Project 353 compositor allocator.

GNU as translates only the selected NASM instructions. The PMM is a checked
mock, CLI is omitted, no real hardware mode switch is simulated.
"""
import _repo  # Set up project imports for direct test execution.
import errno
import platform
import re
import subprocess
import tempfile
from pathlib import Path
from test_desktop155 import stage30
from test_resize_cursor import gas
from test_compositor import constants

ROOT = Path(__file__).resolve().parents[1]


def run():
    comp = (ROOT / 'src/kernel/wm/compositor.asm').read_text()
    pixels = (ROOT / 'src/drivers/video/video_pixels260.asm').read_text()
    code = gas(stage30(comp[comp.index('comp_layout352:'):comp.index('; Set drawing target')])
               + '\n' + pixels[pixels.index('video260_surface_size:'):])
    code = re.sub(r'^cli$', 'nop', code, flags=re.M)
    code = re.sub(r'^dd (.*)$', r'.long \1', code, flags=re.M)
    code = re.sub(r'(?<=,)(comp_(?:ok|error|regions353|regions_end353|region_boot353))$',
                  r'OFFSET FLAT:\1', code, flags=re.M)
    c = constants(stage=30)
    prefix = '.intel_syntax noprefix\n.code32\n'
    prefix += ''.join(f'.equ {name},{value}\n' for name, value in c.items())
    data = comp[comp.index('comp_surface_bytes260 dd'):comp.index('comp_first db')]
    source = prefix + '.text\n' + code + '\n.data\n' + gas(stage30(data)) + '\n'
    source += (ROOT / 'src/tests/video352_layout_host.S').read_text()
    with tempfile.TemporaryDirectory() as d:
        p = Path(d)

        def build(src, bits):
            (p/'layout.s').write_text(src)
            subprocess.run(['as', '--'+bits, str(p/'layout.s'), '-o', str(p/'layout.o')], check=True)
            subprocess.run(['ld', '-m', 'elf_i386' if bits == '32' else 'elf_x86_64',
                            str(p/'layout.o'), '-o', str(p/'layout')], check=True)
            return subprocess.run([str(p/'layout')], timeout=10).returncode

        try:
            rc = build(source, '32')
        except OSError as exc:
            if exc.errno != errno.ENOEXEC or platform.machine() != 'x86_64':
                raise
            source = source.replace('.code32', '.code64')
            regs = ('rax', 'rcx', 'rdx', 'rbx', 'rbp', 'rsi', 'rdi')
            source = re.sub(r'\bpushad\b', '\n'.join('push '+r for r in regs), source)
            source = re.sub(r'\bpopad\b', '\n'.join('pop '+r for r in reversed(regs)), source)
            source = re.sub(r'\b(push|pop) e(ax|bx|cx|dx|si|di|bp)\b', r'\1 r\2', source)
            source = source.replace('pushfd', 'pushfq').replace('popfd', 'popfq')
            source = source.replace('mov eax,1\n int 0x80', 'mov edi,ebx\n mov eax,60\n syscall')
            rc = build(source, '64')
        assert rc == 0, f'layout/PMM test case {rc} failed'
    print('Project 353 viewport, disjoint surface allocation and PMM rollback OK')


if __name__ == '__main__':
    run()
