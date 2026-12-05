"""Build-time desktop resources. No proprietary font is distributed here."""
from pathlib import Path
import json
import os
import shutil

ROOT = Path(__file__).resolve().parents[1]

def source_dir(root, env, default):
    value = os.environ.get(env)
    path = Path(value) if value else Path(root) / default
    if value and not path.is_dir():
        raise ValueError(f'{env}: directory not found: {path}')
    return path

def files(path, ext):
    result = {}
    if path.is_dir():
        for p in sorted(path.iterdir()):
            if p.is_file() and p.suffix.lower() == ext:
                key = p.name.casefold()
                if key in result:
                    raise ValueError(f'Case-insensitive resource collision: {p}')
                result[key] = p
    return result

def icon_sources(root=ROOT):
    path = source_dir(root, 'REDE_START_ICON_DIR', 'assets/start')
    icons = files(path, '.ico')
    manifest = path / 'icons.json'
    mapping = json.loads(manifest.read_text(encoding='utf-8')) if manifest.is_file() else {}
    if not isinstance(mapping, dict):
        raise ValueError('icons.json must be an object: role -> ICO filename')
    if any(not isinstance(v,str) or v.casefold() not in icons for v in mapping.values()):
        raise ValueError('icons.json refers to a missing ICO file')
    return icons, {k:icons[v.casefold()] for k,v in mapping.items()}

def ico_pixels(path):
    try:
        from PIL import Image
    except ImportError as exc:
        raise RuntimeError('ICO input requires Pillow: python -m pip install Pillow') from exc
    with Image.open(path) as im:
        if im.format != 'ICO':
            raise ValueError(f'Not an ICO file: {path}')
        sizes = im.ico.sizes()
        size = (16,16) if (16,16) in sizes else min(sizes, key=lambda s: (abs(s[0]-16)+abs(s[1]-16), -s[0]))
        rgba = im.ico.getimage(size).convert('RGBA')
        if rgba.size != (16,16):
            rgba = rgba.resize((16,16), Image.Resampling.LANCZOS)
        for r,g,b,a in (rgba.get_flattened_data() if hasattr(rgba, "get_flattened_data") else rgba.getdata()):
            if a < 128:
                yield 0xf81f
            else:
                color = (r>>3)<<11 | (g>>2)<<5 | (b>>3)
                yield 0xf81e if color == 0xf81f else color

def stage_iso_assets(tree, root=ROOT):
    tree = Path(tree)
    fonts = files(source_dir(root, 'REDE_FONT_DIR', 'data/fonts'), '.ttf')
    icons, _ = icon_sources(root)
    font_dest = tree/'data/fonts'; icon_dest = tree/'data/icons'
    font_dest.mkdir(parents=True, exist_ok=True); icon_dest.mkdir(parents=True, exist_ok=True)
    for key,p in fonts.items():
        shutil.copyfile(p, font_dest/key)
    for key,p in icons.items():
        shutil.copyfile(p, icon_dest/key)
    if 'micross.ttf' not in fonts:
        print('UI156: data/fonts/micross.ttf missing; guest uses bitmap fallback')
    print(f'UI156 ISO resources: {len(fonts)} TTF, {len(icons)} ICO')
    return len(fonts),len(icons)
