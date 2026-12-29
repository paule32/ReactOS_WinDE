"""Static source checks for Stage 28 Fix 1 (not a guest execution test)."""
import _repo  # Set up project imports for direct test execution.
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CURSOR = (ROOT / 'src/drivers/video/cursor.asm').read_text()
COMP = (ROOT / 'src/kernel/wm/compositor.asm').read_text()


def words(name):
    row = re.search(r'^' + name + r' dw (.*)$', CURSOR, re.M).group(1)
    return [int(x, 0) for x in row.split(',')]


def constants(stage=28):
    result = {}
    header = COMP.split('comp_layout352:', 1)[0]
    header = re.sub(r'%if STAGE >= 30\n(.*?)%else\n(.*?)%endif',
                    lambda m: m[1 if stage >= 30 else 2], header, flags=re.S)
    for name, expr in re.findall(r'^(\w+) equ ([^;\n]+)', header, re.M):
        value = 0
        for term in expr.strip().split('+'):
            value += result[term] if term in result else int(term, 0)
        result[name] = value
    return result


class CompositorLayout(unittest.TestCase):
    def test_cursor_outline(self):
        inner, outer = words('gfx_cursor_mask'), words('gfx_cursor_outline')
        self.assertEqual(len(inner), 19)
        self.assertEqual(len(outer), 19)
        self.assertEqual(inner[0], 0)
        self.assertEqual(inner[-1], 0)
        for y, row in enumerate(inner):
            self.assertLessEqual(row, 0x7fff)
            self.assertEqual(row & 0x4001, 0)
            expanded = 0
            for v in inner[max(0, y-1):min(19, y+2)]:
                expanded |= v | (v << 1) | (v >> 1)
            self.assertEqual(outer[y], expanded & 0x7fff)
        self.assertEqual(outer[0] & 0x4000, 0x4000)
        self.assertEqual(inner[1] & 0x2000, 0x2000)
        self.assertTrue(any(row & 1 for row in outer))
        self.assertIn('CUR_COLOR equ 0x9e66', CURSOR)

    def test_surface_ranges(self):
        c = constants()
        self.assertLessEqual(c['COMP_DESK'] + 800*600*2, c['COMP_SHADOW'])
        self.assertGreaterEqual(c['COMP_DESK'], c['COMP_BASE']+c['COMP_BYTES'])
        slots = [('COMP_WIN1', 0x80000), ('COMP_WIN2', 0x80000),
                 ('COMP_CTL', 0x10000), ('COMP_TITLE1', 0x8000),
                 ('COMP_TITLE2', 0x8000), ('COMP_CLOSE1', 0x1000),
                 ('COMP_CLOSE2', 0x1000), ('COMP_LABEL1', 0x1000),
                 ('COMP_LABEL2', 0x1000), ('COMP_BAR', 0x10000),
                 ('COMP_MENU', 0x10000), ('COMP_START', 0x1000),
                 ('COMP_TASK1', 0x2000), ('COMP_TASK2', 0x2000),
                 ('COMP_STATUS', 0x1000), ('COMP_BRAND', 0x1000),
                 ('COMP_MENU_LABEL1', 0x1000), ('COMP_MENU_LABEL2', 0x1000),
                 ('COMP_MENU_LABEL3', 0x1000), ('COMP_CURSOR_ROW', 0x1000), ('COMP_MENU_STRIP', 0x2000), ('COMP_MENU_TEXT', 0x1000), ('COMP_MENU_BUTTON1', 0x3000), ('COMP_MENU_BUTTON2', 0x3000), ('COMP_MENU_BUTTON3', 0x3000), ('COMP_FONT_PREVIEW', 0x40000), ('COMP_FONT_STAGING', 0x40000)]
        ranges = sorted((c[name], c[name] + size, name) for name, size in slots)
        for start, end, name in ranges:
            self.assertGreaterEqual(start, c['COMP_BASE'], name)
            self.assertLessEqual(end, c['COMP_BASE']+c['COMP_BYTES'], name)
        for (_, end, name), (start, _, other) in zip(ranges, ranges[1:]):
            self.assertLessEqual(end, start, (name, other))
        self.assertLessEqual(420*300*2, 0x80000)
        self.assertLessEqual(380*260*2, 0x80000)
        self.assertLessEqual(794*19*2, 0x8000)
        self.assertLessEqual(800*34*2, 0x10000)
        self.assertLessEqual(190*112*2, 0x10000)
        self.assertLessEqual(144*24*2, 0x2000)
        self.assertLessEqual(80*24*2, 0x1000)
        for width, height in ((180,12), (90,24), (190,24)):
            self.assertLessEqual(width*height*2, 0x4000)
        self.assertLessEqual(24*108*2, 0x2000)
        self.assertLessEqual(90*7*2, 0x1000)
        self.assertLessEqual(1600, 0x1000)
        self.assertEqual(c['WIN95_DESKTOP'], 0x0410)
        self.assertEqual(c['WIN95_ACTIVE_TITLE'], 0x0010)

    def test_stage30_extended_ranges(self):
        c = constants(stage=30)
        frame_slots = ('COMP_WIN1', 'COMP_BIG_WIN2', 'COMP_WIN3', 'COMP_EXTRA155',
                       'COMP_MOVE_BG', 'COMP353_BOOT')
        ranges = [(c[name], c[name] + c['COMP353_FRAME_CAP'], name) for name in frame_slots]
        for name, cap in (('COMP_TITLE1', 'COMP353_TITLE_CAP'),
                          ('COMP_TITLE2', 'COMP353_TITLE_CAP'), ('COMP_BAR', 'COMP353_BAR_CAP')):
            ranges.append((c[name], c[name] + c[cap], name))
        ranges += [(c['COMP_BASE'], c['COMP_BOOT_END'], 'legacy compositor'),
                   (c['COMP_BOOT_END'], 0x55000000, 'retro reservation'),
                   (0x55000000, 0x55064000, 'text UI'),
                   (0x56400000, 0x57000000, 'AHCI, USB and HDA'),
                   (0x58000000, 0x59000000, 'supervisor arena'),
                   (c['COMP_DESK'], c['COMP_SHADOW'], 'desktop'),
                   (c['COMP_SHADOW'], 0x5b000000, 'shadow')]
        ordered = sorted(ranges)
        for start, end, name in ordered:
            self.assertEqual(start % 4096, 0, name)
            self.assertGreater(end, start, name)
        for (_, end, name), (start, _, next_name) in zip(ordered, ordered[1:]):
            self.assertLessEqual(end, start, (name, next_name))
        self.assertLessEqual(1920*1080*2, c['COMP353_FRAME_CAP'])
        self.assertLessEqual(1920*19*2, c['COMP353_TITLE_CAP'])
        self.assertLessEqual(1920*34*2, c['COMP353_BAR_CAP'])

    def test_rotated_menu(self):
        shell = (ROOT / 'src/kernel/wm/shell28.asm').read_text()
        font = (ROOT / 'src/drivers/video/gfx.asm').read_text()
        text = re.search(r'sh_vertical db "(.*)",0', shell).group(1)
        self.assertEqual(text, 'ReactOS DE 2026')
        chars = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!eact'
        self.assertTrue(all(c in chars or c == ' ' for c in text))
        rows = [list(map(int, x.split(','))) for x in re.findall(r'^ db (\d+(?:,\d+){6})', font.split('gfx_font_rows:',1)[1], re.M)]
        self.assertGreaterEqual(len(rows), len(chars))
        rows = rows[:len(chars)]
        points = {(8+y,98-(i*6+x)) for i,c in enumerate(text) if c != ' '
                  for y,bits in enumerate(rows[chars.index(c)])
                  for x in range(5) if bits & (16>>x)}
        self.assertIn((8,98), points)
        self.assertTrue(all(0 <= x < 24 and 0 <= y < 108 for x,y in points))

    def test_cursor_publication_model(self):
        inner, outer = words('gfx_cursor_mask'), words('gfx_cursor_outline')
        background = [[(x+y*50)&65535 for x in range(50)] for y in range(45)]
        def frame(px,py):
            out = [r[:] for r in background]
            for y in range(19):
                for x in range(15):
                    bit = 16384>>x
                    if outer[y]&bit:
                        out[py+y][px+x] = 0x9e66 if inner[y]&bit else 0
            return out
        for new in [(2,3),(8,9),(30,25)]:
            old = (2,3)
            before, after = frame(*old), frame(*new)
            rows = set(range(old[1],old[1]+19)) | set(range(new[1],new[1]+19))
            for y in rows:
                before[y] = after[y][:]
            self.assertEqual(before, after)
        self.assertNotIn('call gfx_cursor_hide', COMP[COMP.index('comp_present_cursor:'):COMP.index('; Raised classic')])

    def test_clipped_window_model(self):
        width, height = 420, 300
        source = list(range(width*height))
        x,y = 779,545
        visible_w,visible_h = min(width,800-x),min(height,566-y)
        self.assertEqual((visible_w,visible_h),(21,21))
        copied = [source[r*width:r*width+visible_w] for r in range(visible_h)]
        self.assertEqual(copied[-1][-1],20*width+20)
        self.assertIn('add esi,edx',COMP[COMP.index('comp_window_blit:'):COMP.index('comp_present_cursor:')])

    def test_menu_hover_bounds(self):
        def hit(x,y):
            if not (32 <= x < 192 and 456 <= y < 564):
                return 0
            return 1 if y < 492 else 2 if y < 528 else 3
        self.assertEqual([hit(40,y) for y in (455,456,491,492,527,528,563,564)], [0,1,1,2,2,3,3,0])
        self.assertEqual(hit(31,470),0)
        self.assertEqual(hit(192,470),0)
        shell=(ROOT/'src/kernel/wm/shell28.asm').read_text()
        self.assertIn('mov byte [comp_dirty],1',shell[shell.index('sh_update_hover:'):])


if __name__ == '__main__':
    unittest.main()
