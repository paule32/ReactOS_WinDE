"""Convert ICO overrides or editable 16x16 BMP defaults to RGB565 NASM data.
Magenta (#ff00ff) is transparent. ICO decoding uses Pillow when needed.
"""
from pathlib import Path
import struct
ROOT = Path(__file__).resolve().parents[1]
NAMES = ('programs', 'documents', 'settings', 'find', 'help', 'run',
         'shutdown', 'console', 'explorer', 'font', 'info', 'window',
         'text', 'paint', 'calculator', 'start', 'network', 'recycle')


CANONICAL_ICO = {'shutdown': 'pc.ico', 'find': 'glass.ico',
                 'font': 'font.ico', 'recycle': 'rbin.ico'}


def role_ico(name, icons, mapping):
    return icons.get(CANONICAL_ICO.get(name, '')) or mapping.get(name) or icons.get(name+'.ico')


def pixels(path):
    raw = path.read_bytes()
    if len(raw) < 54 or raw[:2] != b'BM':
        raise ValueError(f'Invalid BMP: {path}')
    offset, dib = struct.unpack_from('<II', raw, 10)
    width, height, planes, depth, comp = struct.unpack_from('<iiHHI', raw, 18)
    if dib < 40 or width != 16 or abs(height) != 16 or planes != 1 or depth != 24 or comp != 0:
        raise ValueError(f'Expected uncompressed 16x16 24-bit BMP: {path}')
    if offset < 14 + dib or len(raw) < offset + 48*16:
        raise ValueError(f'Truncated BMP: {path}')
    rgba = []
    for y in range(16):
        pos = offset + (15-y if height > 0 else y)*48
        for x in range(16):
            b,g,r = raw[pos+x*3:pos+x*3+3]
            rgba.append((r,g,b,0 if (r,g,b)==(255,0,255) else 255))
    from tools.desktop_assets156 import strip_icon_background
    for r,g,b,a in strip_icon_background(rgba,16,16):
        color = (r>>3)<<11 | (g>>2)<<5 | (b>>3)
        yield 0xf81f if a < 128 else 0xf81e if color == 0xf81f else color


def generate(root=ROOT, fallback_only=False):
    root = Path(root)
    from tools.desktop_assets156 import icon_sources, ico_pixels
    icons, mapping = ({}, {}) if fallback_only else icon_sources(root)
    lines = ['; Generated from assets/start155/*.bmp by tools/build_start_icons155.py.']
    if icons:
        lines[0] = '; Generated from assets/start/*.ico overrides and assets/start155/*.bmp defaults.'
    used = set()
    if set(mapping) - set(NAMES):
        raise ValueError('Unknown icon role in icons.json: '+', '.join(sorted(set(mapping)-set(NAMES))))
    lines += [f'SM_ICON_{n.upper()} equ {i}' for i,n in enumerate(NAMES)]
    lines += [f'SM_ICON_COUNT155 equ {len(NAMES)}', 'sm_icons155:']
    for n in NAMES:
        source = role_ico(n, icons, mapping)
        data = list(ico_pixels(source)) if source else list(pixels(root/'assets/start155'/f'{n}.bmp'))
        if source: used.add(source.name.casefold())
        lines.append('; '+n)
        for i in range(0,256,16):
            lines.append(' dw '+','.join(f'0x{x:04x}' for x in data[i:i+16]))
    if icons:
        unused = sorted(set(icons)-used)
        print(f'UI156: {len(used)} ICO files linked; {len(unused)} unlinked ICO files will be staged in /data/icons')
        if unused: print('Unlinked: '+', '.join(unused))
    return '\n'.join(lines)+'\n'


def build(root=ROOT):
    target = Path(root)/'src/kernel/wm/starticons155.inc'
    data = generate(root, fallback_only=True)
    if not target.exists() or target.read_text(encoding='ascii') != data:
        target.write_text(data, encoding='ascii')
    return target

if __name__ == '__main__':
    import sys
    sys.path.insert(0,str(ROOT))
    print(build())
