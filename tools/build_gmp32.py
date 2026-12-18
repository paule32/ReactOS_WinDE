"""Build GMP32.DLL with NASM/lld-link and optional full-section PE packing."""
import argparse
from pathlib import Path
import subprocess
try:
    from .pe_toolchain52 import resolve
except ImportError:
    from pe_toolchain52 import resolve
ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT/'src/userland/gmp32'


def build(out=None, nasm=None, link=None, *, pack_pe=False):
    out = Path(out or ROOT/'dist/gmp32').resolve(); out.mkdir(parents=True, exist_ok=True)
    asm = resolve(nasm, 'NASM', 'nasm')
    linker = link if isinstance(link, (list, tuple)) else resolve(link, 'PE_LINK', 'lld-link')
    obj = out/'gmp32.obj'
    dll = out/'GMP32.DLL'; lib = out/'GMP32.lib'
    subprocess.run([*asm, '-f', 'win32', str(SRC/'gmp32.asm'), '-o', str(obj)], check=True)
    subprocess.run([*linker, '/dll', '/noentry', '/machine:x86', '/nodefaultlib', '/safeseh:no', '/dynamicbase:no', '/base:0x61a00000', '/def:'+str(SRC/'gmp32.def'), '/out:'+str(dll), '/implib:'+str(lib), str(obj)], check=True)
    if pack_pe:
        try:
            from .pack_pe120 import pack_directory
        except ImportError:
            from pack_pe120 import pack_directory
        pack_directory(out, (dll.name,))
    return dll

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output', type=Path)
    p.add_argument('--nasm')
    p.add_argument('--link')
    p.add_argument('--pack-pe', action='store_true',
                   help='Compress all initialized sections using the ReactOS DE PE loader')
    a = p.parse_args()
    print(build(a.output, a.nasm, a.link, pack_pe=a.pack_pe))
