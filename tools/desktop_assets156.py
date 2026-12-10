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
    path = source_dir(root, 'REDE_START_ICON_DIR', 'data/icons')
    # Compatibility for older source archives only; new projects use data/icons.
    if not path.is_dir() and not os.environ.get('REDE_START_ICON_DIR'):
        path = Path(root) / 'assets/start'
    icons = files(path, '.ico')
    manifest = path / 'icons.json'
    mapping = json.loads(manifest.read_text(encoding='utf-8')) if manifest.is_file() else {}
    if not isinstance(mapping, dict):
        raise ValueError('icons.json must be an object: role -> ICO filename')
    if any(not isinstance(v,str) or v.casefold() not in icons for v in mapping.values()):
        raise ValueError('icons.json refers to a missing ICO file')
    return icons, {k:icons[v.casefold()] for k,v in mapping.items()}

def ico_pixels(path, extent=16):
    try:
        from PIL import Image
    except ImportError as exc:
        raise RuntimeError('ICO input requires Pillow: python -m pip install Pillow') from exc
    with Image.open(path) as im:
        if im.format != 'ICO':
            raise ValueError(f'Not an ICO file: {path}')
        sizes = im.ico.sizes()
        size = (extent,extent) if (extent,extent) in sizes else min(sizes, key=lambda s: (abs(s[0]-extent)+abs(s[1]-extent), -s[0]))
        rgba = im.ico.getimage(size).convert('RGBA')
        if rgba.size != (extent,extent):
            rgba = rgba.resize((extent,extent), Image.Resampling.LANCZOS)
        for r,g,b,a in (rgba.get_flattened_data() if hasattr(rgba, "get_flattened_data") else rgba.getdata()):
            if a < 128:
                yield 0xf81f
            else:
                color = (r>>3)<<11 | (g>>2)<<5 | (b>>3)
                yield 0xf81e if color == 0xf81f else color

def stage_iso_assets(tree, root=ROOT):
    tree = Path(tree)
    fonts = files(source_dir(root, 'REDE_FONT_DIR', 'data/fonts'), '.ttf')
    icons, mapping = icon_sources(root)
    font_dest = tree/'WIN32/FONTS'; icon_dest = tree/'WIN32/ICONS'
    font_dest.mkdir(parents=True, exist_ok=True); icon_dest.mkdir(parents=True, exist_ok=True)
    for key,p in fonts.items():
        if key == "consolas.ttf":
            continue  # copied below under the canonical ISO name
        shutil.copyfile(p, font_dest/("Microsoft Sans Serif.ttf" if key=="microsoft sans serif.ttf" else key))
    # Windows commonly installs the regular face as consola.ttf. Stage
    # the canonical requested ISO name without replacing a supplied exact face.
    regular = fonts.get("consolas.ttf") or fonts.get("consola.ttf")
    if regular:
        shutil.copyfile(regular, font_dest/"CONSOLAS.TTF")
    else:
        print("EDITOR FONT: /WIN32/FONTS/CONSOLAS.TTF missing; guest uses fallback")
    for key,p in icons.items():
        shutil.copyfile(p, icon_dest/key)
    from tools.desktop_resources157 import build_resources
    build_resources(root, font_dest, icon_dest, fonts, icons, mapping)
    if not any(k in fonts for k in ('microsoft sans serif.ttf','micross.ttf')):
        print('UI157: Microsoft Sans Serif.ttf missing; guest uses bitmap fallback')
    for name in sorted(fonts):
        print(f'ISO FONT: /WIN32/FONTS/{name}')
    if not any(k in fonts for k in ('consolas-bold.ttf','consolas bold.ttf','consolab.ttf',
                                    'courier new bold.ttf','courier-new-bold.ttf','courbd.ttf',
                                    'consolas.ttf','consola.ttf','courier new.ttf','cour.ttf')):
        print('EDITOR FONT: no supported editor TTF staged; guest uses bitmap fallback')
    print(f'UI157 ISO resources: {len(fonts)} TTF, {len(icons)} ICO')
    return len(fonts),len(icons)
