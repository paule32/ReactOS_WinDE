"""Stage 30 frame tests: layout plus execution of the geometry instruction subset.

GNU as translates the simple NASM Intel instructions to a Linux ELF32 harness
(or x86-64 with 32-bit geometry operands if ELF32 execution is unavailable).
It is not a full NASM kernel build or a compositor/PS2 hardware test.
"""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import errno
import platform
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path
from tests.test_compositor import constants

ROOT = Path(__file__).resolve().parents[1]
FRAME = ROOT / 'src/kernel/wm/frame30.asm'


def geometry_gas():
    # Only the geometry routines, before the drawing functions. No general
    # NASM preprocessor: the input here contains equ, labels and instructions.
    source = FRAME.read_text().split('wm_extra_buttons:')[0]
    result = []
    scope = ''
    for line in source.splitlines():
        line = line.split(';', 1)[0].strip()
        if not line:
            continue
        equ = re.fullmatch(r'(\w+) equ (.*)', line)
        if equ:
            result.append(f'.equ {equ[1]}, {equ[2]}')
            continue
        label = re.match(r'^([A-Za-z_]\w*):', line)
        if label:
            scope = label[1]
        line = re.sub(r'(?<!\w)\.(\w+)', lambda m: scope + '__' + m[1], line)
        line = re.sub(r'\b(dword|word|byte)\s+(?=\[)', lambda m: m[1].upper() + ' PTR ', line)
        line = line.replace('add ebp,wm_restore_rects', 'add ebp,OFFSET FLAT:wm_restore_rects')
        result.append(line)
    return '\n'.join(result)


class WindowFrame(unittest.TestCase):
    def test_expanded_surfaces(self):
        c = constants()
        self.assertEqual(c['COMP_BIG_BYTES'], 5*1024*1024)
        # Same control and cache regions, two non-overlapping 1 MiB windows.
        ranges = [(c['COMP_DESK'], 0x100000), (c['COMP_SHADOW'], 0x100000),
                  (c['COMP_WIN1'], 0x100000), (c['COMP_CTL'], 0x100000),
                  (c['COMP_BIG_WIN2'], 0x100000)]
        for (start, length), (next_start, _) in zip(sorted(ranges), sorted(ranges)[1:]):
            self.assertLessEqual(start+length, next_start)
        self.assertEqual(ranges[-1][0]+ranges[-1][1], c['COMP_BASE']+c['COMP_BIG_BYTES'])
        self.assertLessEqual(800*566*2, 0x100000)
        for name in ('COMP_MIN1','COMP_MIN2','COMP_MAX1','COMP_MAX2'):
            self.assertGreaterEqual(c[name], c['COMP_LABEL2']+0x1000)
            self.assertLessEqual(c[name]+0x1000, c['COMP_BAR'])
        self.assertEqual(len({c[n] for n in ('COMP_MIN1','COMP_MIN2','COMP_MAX1','COMP_MAX2')}),4)

    @unittest.skipUnless(platform.system() == 'Linux' and platform.machine() in ('x86_64','i686','i386') and shutil.which('as') and shutil.which('ld'), 'requires Linux x86 GNU assembler/linker')
    def test_geometry_instructions(self):
        prefix = r'''
.intel_syntax noprefix
.code32
.equ WM_X,0
.equ WM_Y,4
.equ WM_W,8
.equ WM_H,12
.equ SH_BAR,566
.text
'''
        harness = (ROOT/'tests/window_frame_host.S').read_text()
        with tempfile.TemporaryDirectory() as temp:
            p = Path(temp)
            (p/'frame.s').write_text(prefix + geometry_gas() + '\n' + harness)
            subprocess.run(['as','--32',str(p/'frame.s'),'-o',str(p/'frame.o')],check=True,capture_output=True)
            subprocess.run(['ld','-m','elf_i386',str(p/'frame.o'),'-o',str(p/'frame')],check=True,capture_output=True)
            try:
                result = subprocess.run([str(p/'frame')],timeout=5)
            except OSError as exc:
                if exc.errno != errno.ENOEXEC or platform.machine() != 'x86_64':
                    raise
                # Some x86-64 containers disable IA32 ELF execution. Keep
                # all geometry operations on 32-bit operands; adapt only
                # stack saves/restores and the process-exit syscall.
                source = (p/'frame.s').read_text().replace('.code32','.code64')
                regs = ('rax','rcx','rdx','rbx','rbp','rsi','rdi')
                source = re.sub(r'\bpushad\b', '\n'.join('push '+r for r in regs), source, flags=re.M)
                source = re.sub(r'\bpopad\b', '\n'.join('pop '+r for r in reversed(regs)), source, flags=re.M)
                source = re.sub(r'\b(push|pop) e(ax|bx|cx|dx|si|di|bp)\b',r'\1 r\2',source)
                # Local addresses are linked below 4 GiB; the stack is 64-bit.
                source = source.replace('mov eax,1\n int 0x80','mov edi,ebx\n mov eax,60\n syscall')
                (p/'frame64.s').write_text(source)
                subprocess.run(['as','--64',str(p/'frame64.s'),'-o',str(p/'frame64.o')],check=True,capture_output=True)
                subprocess.run(['ld','-m','elf_x86_64',str(p/'frame64.o'),'-o',str(p/'frame64')],check=True,capture_output=True)
                result = subprocess.run([str(p/'frame64')],timeout=5)
            self.assertEqual(result.returncode,0, f'geometry test case {result.returncode} failed')


if __name__ == '__main__':
    unittest.main()
