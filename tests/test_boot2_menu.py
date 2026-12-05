"""Original boot2 menu integration checks. Host bridge uses actual x86-64
instructions translated from the 16-bit menu; BIOS and VGA memory are mocked.
It is not a full NASM, BIOS or QEMU test.
"""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

from pathlib import Path
import platform
import re
import shutil
import subprocess
import tempfile
import unittest
import hashlib

ROOT = Path(__file__).resolve().parents[1]
MENU = ROOT / 'src/include/boot2_menu.inc'
ORIGINAL = ROOT / 'src/reference/boot2.asm'


def host_asm():
    """Translate the small original NASM menu subset; mock only BIOS, segments,
    real-mode string destination and loop addressing. No hand-coded menu layout."""
    lines = []
    scope = ''
    macro = False
    serial = 0
    regs = {'ax':'rax','bx':'rbx','cx':'rcx','dx':'rdx','si':'rsi','di':'rdi'}
    saved = ('rax','rbx','rcx','rdx','rsi','rdi','rbp')
    for raw in MENU.read_text().splitlines():
        # There are no semicolons in the actual quoted menu strings.
        line = raw.split(';', 1)[0].strip()
        if line.startswith('%macro'):
            macro = True
            continue
        if line.startswith('%endmacro'):
            macro = False
            continue
        if macro or not line:
            continue
        if line.startswith('%define'):
            _, name, value = line.split()
            lines.append(f'.equ {name},{value}')
            continue
        m = re.fullmatch(r'PRINT_AT\s+(\d+),\s*(\w+)',line)
        if m:
            lines.extend([f'mov di,({m[1]}*80+6)*2', f'mov esi,OFFSET FLAT:{m[2]}', 'mov bl,0x20', 'call print_base_str'])
            continue
        m = re.fullmatch(r'(\w+):?\s+db\s+"(.*)"\s*,\s*0',line)
        if m:
            # NASM double-quoted strings do not interpret backslashes.
            lines.append(f'{m[1]}: .byte '+','.join(str(x) for x in m[2].encode('ascii')+b'\0'))
            continue
        if line == 'menuFlag db 1':
            lines.extend(['.data','.global menuFlag','menuFlag: .byte 1','.text'])
            continue
        if line.endswith(':') and not line.startswith('.'):
            scope = line[:-1]
        line = re.sub(r'(?<!\w)\.(\w+)',lambda m: scope+'__'+m[1],line)
        line = re.sub(r'\b(short|near)\s+','',line)
        line = re.sub(r'\bmov\s+si,\s*(\w+)$',r'mov esi,OFFSET FLAT:\1',line)
        if re.fullmatch(r'(push|pop)\s+(cs|ds|es)',line) or re.fullmatch(r'mov\s+es,\s*\w+',line):
            continue
        if line == 'pushad':
            lines.extend('push '+r for r in saved)
            continue
        if line == 'popad':
            lines.extend('pop '+r for r in reversed(saved))
            continue
        m = re.fullmatch(r'(push|pop)\s+(ax|bx|cx|dx|si|di)',line)
        if m:
            lines.append(f'{m[1]} {regs[m[2]]}')
            continue
        if line.lower() == 'int 0x10':
            # Simulated successful BIOS text mode/cursor call.
            continue
        if line.lower() == 'int 0x1a':
            lines.extend(['call mock_rtc'])
            continue
        if line.lower() == 'int 0x16':
            lines.extend(['call mock_key'])
            continue
        if line == 'sti':
            continue
        if line == 'hlt':
            # Return to the test when the BIOS keyboard queue is empty.
            lines.append('ret')
            continue
        if line == 'stosw':
            lines.extend(['mov word ptr [r15+rdi],ax','lea edi,[edi+2]'])
            continue
        if line.startswith('rep stosw'):
            serial += 1
            lines.extend(['test cx,cx',f'jz rep_done_{serial}',f'rep_loop_{serial}:','mov word ptr [r15+rdi],ax','lea edi,[edi+2]','dec cx',f'jnz rep_loop_{serial}',f'rep_done_{serial}:'])
            continue
        if line == 'lodsb':
            lines.extend(['mov al,byte ptr [rsi]','lea rsi,[rsi+1]'])
            continue
        if line.startswith('loop '):
            # LOOP does not modify flags. Preserve them in the host translation.
            lines.extend(['pushfq','dec cx','movzx ecx,cx','popfq','jecxz 1f','jmp '+line.split()[1],'1:'])
            continue
        line = line.replace('[es:di]','[r15+rdi]')
        # GAS treats single quotes in this context as character constants with
        # syntax different from NASM; use integer ASCII codes instead.
        line = re.sub(r"'([^'])'", lambda m: str(ord(m[1])), line)
        lines.append(line)
    return '\n'.join(lines)+'\n'


class Boot2Menu(unittest.TestCase):
    def test_original_strings_and_layout(self):
        original = ORIGINAL.read_text()
        current = MENU.read_text()
        for label in ('msgDBASEtextmode80x25','msgDBASEvesa800x600','msgSTARTvesaC64',
                      'msgSTARTvesaAmiga','msgDBASE','msgDBASEenv',*[f'share{i}' for i in range(1,6)]):
            pattern = rf'^{label}:.*$'
            self.assertEqual(re.search(pattern,original,re.M)[0],re.search(pattern,current,re.M)[0])
        # The original geometry and CP437 attributes are authoritative.
        for line in ('mov al, 0xb1','mov ah, 0x1F','mov ax, 0x1ECD',
                     'mov di, (0*80 + 71)*2','mov di, (7*80 + 16)*2',
                     'mov di, (9*80 + 16)*2','mov di, (11*80 + 16)*2',
                     'mov di, (12*80 + 16)*2'):
            self.assertIn(" ".join(line.split()), " ".join(current.split()))
        self.assertEqual(hashlib.sha256(ORIGINAL.read_bytes()).hexdigest(), ORIGINAL_SHA256)

    @unittest.skipUnless(platform.system()=='Linux' and platform.machine()=='x86_64' and shutil.which('gcc'), 'requires Linux x86-64 GCC')
    def test_real_host_menu_instructions(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)
            code='.intel_syntax noprefix\n.text\n'+host_asm()+(ROOT/'tests/boot2_menu_host.S').read_text()
            (p/'menu.s').write_text(code)
            subprocess.run(['gcc','-no-pie',str(p/'menu.s'),str(ROOT/'tests/boot2_menu_host.c'),'-o',str(p/'menu')],check=True)
            subprocess.run([str(p/'menu')],check=True,timeout=5)

ORIGINAL_SHA256 = 'af3a6ba75ed4980092c624aa25ca153a57c5f8222ff68661e348e40681e0a97a'
