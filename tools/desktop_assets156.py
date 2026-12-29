"""Build-time desktop resources. No proprietary font is distributed here."""
from pathlib import Path
import json
import os
import shutil
import struct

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

def strip_icon_background(pixels, width, height):
    """Remove opaque legacy white/black matte, not interior details.

    An existing authored alpha mask takes precedence. For fully opaque
    images require a corner-supported, substantial border color, then flood
    only pixels connected to the outside (4-neighbor). Work before resize.
    """
    pixels = list(pixels)
    if len(pixels) != width * height or not width or not height:
        raise ValueError('Invalid icon dimensions')
    if any(a < 128 for _,_,_,a in pixels):
        return pixels
    edge = set(range(width)) | set(range((height-1)*width,height*width))
    edge |= {y*width+x for y in range(height) for x in (0,width-1)}
    corners = {0,width-1,(height-1)*width,height*width-1}
    colors = {(0,0,0), (255,255,255)}
    for color in colors:
        matches = {i for i in edge if pixels[i][:3] == color}
        if not (matches & corners) or len(matches)*4 < len(edge):
            continue
        queue = list(matches)
        seen = set(matches)
        while queue:
            i = queue.pop()
            r,g,b,_ = pixels[i]
            pixels[i] = (r,g,b,0)
            x,y = i%width,i//width
            for j in (i-1 if x else -1, i+1 if x+1<width else -1,
                      i-width if y else -1, i+width if y+1<height else -1):
                if j >= 0 and j not in seen and pixels[j][:3] == color:
                    seen.add(j);queue.append(j)
    return pixels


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
        rgba.putdata(strip_icon_background(rgba.get_flattened_data() if hasattr(rgba, "get_flattened_data") else rgba.getdata(), *rgba.size))
        if rgba.size != (extent,extent):
            rgba = rgba.resize((extent,extent), Image.Resampling.LANCZOS)
        for r,g,b,a in (rgba.get_flattened_data() if hasattr(rgba, "get_flattened_data") else rgba.getdata()):
            if a < 128:
                yield 0xf81f
            else:
                color = (r>>3)<<11 | (g>>2)<<5 | (b>>3)
                yield 0xf81e if color == 0xf81f else color

def fallback_ico(role, root):
    """Build original-project BMP fallback as a standard 16/32px ICO.

    No Pillow or Windows assets are required for these four aliases.
    ICO DIB pixels and AND masks are stored bottom-up.
    """
    from tools.build_start_icons155 import pixels
    source = list(pixels(Path(root)/'assets/start155'/f'{role}.bmp'))
    entries, images = [], []
    offset = 6 + 2 * 16
    for n in (16, 32):
        rgba, mask = bytearray(), bytearray()
        for y in range(n-1, -1, -1):
            bits = 0
            for x in range(n):
                c = source[(y*16//n)*16+x*16//n]
                transparent = c == 0xf81f
                r, g, b = (c>>11)&31, (c>>5)&63, c&31
                rgba.extend((b*255//31, g*255//63, r*255//31, 0 if transparent else 255))
                if transparent: bits |= 1 << (31-x)
            mask.extend(bits.to_bytes(4, 'big'))
        dib = struct.pack('<IiiHHIIiiII',40,n,2*n,1,32,0,len(rgba),0,0,0,0) + rgba + mask
        entries.append(struct.pack('<BBBBHHII',n,n,0,0,1,32,len(dib),offset))
        images.append(dib)
        offset += len(dib)
    return struct.pack('<HHH',0,1,2)+b''.join(entries)+b''.join(images)


def stage_iso_assets(tree, root=ROOT):
    tree = Path(tree)
    fonts = files(source_dir(root, 'REDE_FONT_DIR', 'data/fonts'), '.ttf')
    icons, mapping = icon_sources(root)
    font_dest = tree/'WIN32/FONTS'; icon_dest = tree/'WIN32/ICONS'
    font_dest.mkdir(parents=True, exist_ok=True); icon_dest.mkdir(parents=True, exist_ok=True)
    for key,p in fonts.items():
        if key == "liberationmono-regular.ttf":
            shutil.copyfile(p, font_dest/"LIBMONO.TTF")
            continue
        if key == "consolas.ttf":
            continue  # copied below under the canonical ISO name
        shutil.copyfile(p, font_dest/("Microsoft Sans Serif.ttf" if key=="microsoft sans serif.ttf" else key))
    if "liberationmono-regular.ttf" in fonts:
        notice = fonts["liberationmono-regular.ttf"].with_name("OFL-Liberation.txt")
        if notice.is_file():
            shutil.copyfile(notice, font_dest/"OFL-Liberation.txt")
    # Windows commonly installs the regular face as consola.ttf. Stage
    # the canonical requested ISO name without replacing a supplied exact face.
    regular = fonts.get("consolas.ttf") or fonts.get("consola.ttf")
    if regular:
        shutil.copyfile(regular, font_dest/"CONSOLAS.TTF")
    else:
        print("EDITOR FONT: /WIN32/FONTS/CONSOLAS.TTF missing; guest uses fallback")
    from tools.control_font360 import arial_strike
    strike = arial_strike(root)
    if strike:
        (font_dest/'ui10.a8').write_bytes(b'UI10'+strike)
        (font_dest/'ui11.a8').write_bytes(b'UI11'+arial_strike(root, 11))
        print('USER32: Arial Regular 10 pt and 11 pt (96 DPI)')
    elif "arial.ttf" not in fonts:
        print("UI221: Arial.ttf missing; modal dialogs and menus use UI font fallback")
    for key,p in icons.items():
        shutil.copyfile(p, icon_dest/key)
    from tools.build_start_icons155 import CANONICAL_ICO, role_ico
    for role, name in CANONICAL_ICO.items():
        if name in icons:
            continue
        source = role_ico(role, icons, mapping)
        if source:
            shutil.copyfile(source, icon_dest/name)
        else:
            (icon_dest/name).write_bytes(fallback_ico(role, root))
            print(f'UI237: /WIN32/ICONS/{name.upper()} generated from project BMP fallback')
    from tools.desktop_resources157 import build_resources
    build_resources(root, font_dest, icon_dest, fonts, icons, mapping)
    if not any(k in fonts for k in ('microsoft sans serif.ttf','micross.ttf')):
        print('UI157: Microsoft Sans Serif.ttf missing; guest uses bitmap fallback')
    for name in sorted(fonts):
        if name == "liberationmono-regular.ttf":
            name = "LIBMONO.TTF"
        print(f'ISO FONT: /WIN32/FONTS/{name}')
    if not any(k in fonts for k in ('consolas-bold.ttf','consolas bold.ttf','consolab.ttf',
                                    'courier new bold.ttf','courier-new-bold.ttf','courbd.ttf',
                                    'consolas.ttf','consola.ttf','courier new.ttf','cour.ttf','liberationmono-regular.ttf')):
        print('EDITOR FONT: no supported editor TTF staged; guest uses bitmap fallback')
    print(f'UI157 ISO resources: {len(fonts)} TTF, {len(icons)} ICO')
    return len(fonts),len(icons)
