"""96-DPI Arial Regular strikes for the shared controls and context menus."""
import os
from pathlib import Path

FIRST, END = 32, 256
CELL = 16
STRIDE = 1 + CELL * CELL


def arial_source(root):
    from tools.desktop_assets156 import files, source_dir

    local = files(source_dir(root, 'REDE_FONT_DIR', 'data/fonts'), '.ttf').get('arial.ttf')
    if local or os.environ.get('REDE_FONT_DIR'):
        return local
    windows = os.environ.get('WINDIR') or os.environ.get('SystemRoot')
    if windows:
        installed = Path(windows) / 'Fonts' / 'arial.ttf'
        if installed.is_file():
            return installed
    return None


def rasterize(face, cell=CELL, baseline=12):
    from PIL import Image, ImageDraw

    # 10 * 96 / 72 = 13 1/3 px. Render at 3x so the em size is exactly 40 px.
    scale = 3
    data = bytearray()
    for code in range(FIRST, END):
        ch = bytes((code,)).decode('cp1252', errors='replace')
        if code == 127 or ch == '\ufffd':
            ch = '?'
        mask = Image.new('L', (cell * scale, cell * scale))
        ImageDraw.Draw(mask).text((0, baseline * scale), ch, font=face, anchor='ls', fill=255)
        advance = max(1, min(cell, round(face.getlength(ch) / scale)))
        data.append(advance)
        data.extend(mask.resize((cell, cell), Image.Resampling.BOX).tobytes())
    return bytes(data)


def arial_strike(root, points=10):
    path = arial_source(root)
    if path is None:
        return None
    try:
        from PIL import ImageFont
    except ImportError as exc:
        raise RuntimeError('Arial strikes require Pillow: python -m pip install Pillow') from exc
    face = ImageFont.truetype(str(path), points * 4)
    if face.getname()[0].casefold() != 'arial' or face.getname()[1].casefold() != 'regular':
        raise ValueError(f'Expected Arial Regular in {path}; got {face.getname()}')
    return rasterize(face, 18, 14) if points == 11 else rasterize(face)
