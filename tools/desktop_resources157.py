"""ISO-only desktop resource cache: native 16/32px icons and rotated A8 brand.
Original ICO and TTF files remain in /data; no proprietary assets distributed.
"""
from pathlib import Path
import struct
from tools.build_start_icons155 import NAMES, pixels
from tools.desktop_assets156 import ico_pixels

BRAND_W, BRAND_H = 24, 240


def brand_mask(font):
    from PIL import Image, ImageDraw, ImageFont
    text = 'ReactOS DE 2026'
    # Render at 3x and downsample once. Fit the actual outline, without stretching.
    scale = 3
    for size in range(24, 9, -1):
        face = ImageFont.truetype(str(font), size*scale)
        bounds = face.getbbox(text)
        w, h = bounds[2]-bounds[0], bounds[3]-bounds[1]
        if w <= (BRAND_H-4)*scale and h <= (BRAND_W-2)*scale:
            break
    im = Image.new('L', (BRAND_H*scale, BRAND_W*scale))
    x = 2*scale-bounds[0]; y = (BRAND_W*scale-h)//2-bounds[1]
    ImageDraw.Draw(im).text((x,y), text, font=face, fill=255)
    im = im.transpose(Image.Transpose.ROTATE_90).resize((BRAND_W,BRAND_H), Image.Resampling.LANCZOS)
    return im.tobytes()


def build_resources(root, font_dest, icon_dest, fonts, icons, mapping):
    unknown = set(mapping)-set(NAMES)
    if unknown: raise ValueError('Unknown icon role: '+', '.join(sorted(unknown)))
    # Separate sizes retain the genuine 32x32 ICO image instead of doubling 16x16.
    if icons:
        for size in (16,32):
            data=[]
            for name in NAMES:
                ico=mapping.get(name,icons.get(name+'.ico'))
                if ico:
                    data.extend(ico_pixels(ico,size))
                else:
                    bmp=list(pixels(Path(root)/'assets/start155'/f'{name}.bmp'))
                    data.extend(bmp[(y*16//size)*16+x*16//size] for y in range(size) for x in range(size))
            (icon_dest/f'desktop{size}.rgb').write_bytes(b'IC57'+struct.pack('<%dH'%len(data),*data))
    font=fonts.get('microsoft sans serif.ttf') or fonts.get('micross.ttf')
    if font:
        try: mask=brand_mask(font)
        except ImportError as exc:
            raise RuntimeError('System font brand requires Pillow: python -m pip install Pillow') from exc
        # Keep the canonical short path for older guests and exact requested filename.
        (font_dest/'brand.a8').write_bytes(b'BR57'+mask)
