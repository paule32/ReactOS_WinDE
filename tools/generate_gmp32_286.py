"""Maintainer-only regeneration of NASM IA-32 from the arithmetic reference.
The normal GMP32 build never uses this script or a C compiler.
"""
import argparse
import re
import subprocess
import tempfile
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'src/userland/gmp32'


def convert(text):
    out = ['; GMP32 Project 286: standalone IA-32, cdecl, no CRT imports.',
           '; Derived from reference286.c. Normal build: NASM -f win32.',
           '; Independent GMP-shaped API subset; not GNU GMP or its binary ABI.',
           'bits 32', 'section .text code align=16']
    bss = []
    exports = []
    for line in text.splitlines():
        code, _, comment = line.partition('#')
        code = code.strip()
        if not code:
            if '-- Begin function' in comment or '-- End function' in comment:
                out.append('; ' + comment.strip())
            continue
        if code.startswith('.globl'):
            name = code.split()[1]
            if name == '@feat.00':
                continue
            exports.append(name[1:]); out.extend(['', 'global ' + name]); continue
        if code.startswith('.p2align'):
            fields = code.split(None, 1)[1].replace(' ', '').split(',')
            if len(fields) != 2 or fields[1] != '0x90':
                raise ValueError(code)
            out.append('align ' + str(1 << int(fields[0])) + ', db 0x90'); continue
        if code.startswith('.lcomm'):
            name, size, align = code.split()[1].split(',')
            bss.extend(['alignb ' + align, name + ': resb ' + size]); continue
        if code.startswith(('.def', '.scl', '.type', '.endef', '.file', '.intel_syntax', '.set', '.text', '.addrsig')):
            continue
        if code.startswith('.') or 'offset' in code.lower():
            raise ValueError('Unhandled directive/operand: ' + code)
        code = re.sub(r'\b(byte|word|dword|qword) ptr\b', r'\1', code, flags=re.I)
        # LLVM Intel syntax permits an implicit shift/rotate count of one.
        # NASM requires an explicit second operand. Keep CL/immediates intact.
        if re.fullmatch(r'(?:sal|sar|shl|shr|rol|ror|rcl|rcr)\s+[^,]+', code, re.I):
            code += ', 1'
        out.append(code if code.endswith(':') else '    ' + code)
    out.extend(['', 'section .bss bss align=4', *bss, ''])
    return '\n'.join(out), 'LIBRARY GMP32.DLL\nEXPORTS\n' + '\n'.join('    '+name for name in sorted(exports)) + '\n'


def main():
    p = argparse.ArgumentParser(description=__doc__); p.add_argument('--clang', default='clang'); a = p.parse_args()
    with tempfile.TemporaryDirectory() as work:
        assembly = Path(work)/'gmp.s'
        subprocess.run([a.clang, '--target=i686-pc-windows-msvc', '-march=i386', '-ffreestanding', '-fno-builtin', '-fno-stack-protector', '-mno-stack-arg-probe', '-O1', '-Wall', '-Wextra', '-Werror', '-S', '-masm=intel', str(SRC/'reference286.c'), '-o', str(assembly)], check=True)
        nasm, definition = convert(assembly.read_text())
    (SRC/'gmp32.asm').write_text(nasm, encoding='ascii')
    (SRC/'gmp32.def').write_text(definition, encoding='ascii')

if __name__ == '__main__': main()
