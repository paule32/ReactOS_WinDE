"""Check NASM local jump scopes and bootinfo consumers for Fix 10.
This deliberately small source checker is not a replacement for NASM.
"""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]


def active_lines(source, stage, native):
    """Select the conditionals used by loader.asm, with STAGE predefined."""
    stack = []
    enabled = True
    for number, raw in enumerate(source.splitlines(), 1):
        line = raw.split(';', 1)[0].strip()
        match = re.fullmatch(r'%(if|elif) STAGE (>=|<) (\d+)', line)
        if match:
            op, comparison, minimum = match.groups()
            condition = stage >= int(minimum) if comparison == ">=" else stage < int(minimum)
            if op == 'if':
                stack.append((enabled, condition))
                enabled = enabled and condition
            else:
                parent, taken = stack[-1]
                enabled = parent and not taken and condition
                stack[-1] = parent, taken or condition
        elif line in ('%ifndef STAGE', '%ifdef NATIVE28'):
            condition = native if line == '%ifdef NATIVE28' else False
            stack.append((enabled, condition))
            enabled = enabled and condition
        elif line == '%else':
            parent, taken = stack[-1]
            enabled = parent and not taken
            stack[-1] = parent, True
        elif line == '%endif':
            enabled = stack.pop()[0]
        elif enabled and line and not line.startswith('%'):
            yield number, line
    assert not stack


class BootMenu30(unittest.TestCase):
    def test_loader_jump_scopes_all_stages(self):
        source = (ROOT / 'src/loader.asm').read_text()
        menu = (ROOT / 'src/include/boot2_menu.inc').read_text()
        # Expand the new include in place, keeping its STAGE conditional.
        source = source.replace('%include "boot2_menu.inc"', menu)
        for stage in range(2, 31):
            for native in ([False, True] if stage >= 28 else [False]):
                with self.subTest(stage=stage, native=native):
                    labels, branches = set(), []
                    scope = ''
                    for number, line in active_lines(source, stage, native):
                        m = re.match(r'^([.\w]+):(?:\s*|$)', line)
                        if m:
                            name = m[1]
                            if name.startswith('.'):
                                name = scope + name
                            else:
                                scope = name
                            self.assertNotIn(name, labels)
                            labels.add(name)
                            line = line[m.end():]
                        m = re.fullmatch(r'(?:j\w+|call|loop)\s+(?:short\s+|near\s+)?([.a-zA-Z_]\w*(?:\.\w+)?)', line)
                        if m:
                            name = m[1]
                            branches.append((number, scope + name if name.startswith('.') else name))
                    for number, name in branches:
                        self.assertIn(name, labels, f'line {number}: undefined {name}')
                    self.assertEqual('main_bootmenu_loop' in labels, stage == 30)

    def test_graphics_buffer_segment(self):
        source = (ROOT / 'src/loader.asm').read_text()
        query = source.split('try_graphics:', 1)[1].split('int 0x10', 1)[0]
        self.assertRegex(query, r'push ds\s+pop es\s+mov ax,0x4f01')
        self.assertIn('mov di,modeinfo', query)
        self.assertIn('%include "boot2_menu.inc"', source)
        recovery = source.split('menu_vesa_error:', 1)[1].split('%else', 1)[0]
        self.assertIn('call boot_menu_draw', recovery)
        self.assertIn('jmp main_bootmenu_loop', recovery)

    def test_bootinfo_versions_match_drivers(self):
        asm = (ROOT / 'src/include/bootinfo.inc').read_text()
        c = (ROOT / 'src/include/bootinfo.h').read_text()
        self.assertRegex(asm, r'%if STAGE >= 30\s+%define BI_SIZE 44\s+%else\s+%define BI_SIZE 40')
        self.assertIn('%define BI_TARGET 40', asm)
        self.assertIn('REDE_BI_LEGACY_SIZE 40u', c)
        self.assertIn('REDE_BI_TARGET_SIZE 44u', c)
        for name in ('network/rtl8139.c', 'usb/uhci.c'):
            driver = (ROOT / 'src/drivers' / name).read_text()
            self.assertIn('!rede_bootinfo_header_valid(b)', driver)


if __name__ == '__main__':
    unittest.main()
