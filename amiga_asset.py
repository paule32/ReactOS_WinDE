"""Pack the original PNG and a fast RGB565 raster for the BIOS loader."""
from io import BytesIO
from itertools import groupby, islice
from pathlib import Path
import struct
from boot_layout import AMIGA_PNG_MAX, SECTOR_BYTES

SIGNATURE = b'\x89PNG\r\n\x1a\n'
LOGO_W, LOGO_H = 800, 448


def pack_logo(png):
    """Encode row-bounded RGB565 runs, preserving the original pixels if they fit."""
    from PIL import Image, ImageChops

    with Image.open(BytesIO(png)) as source:
        image = Image.new('RGBA', source.size, 'white')
        image.alpha_composite(source.convert('RGBA'))
    image = image.convert('RGB')
    if image.width > LOGO_W or image.height > LOGO_H:
        # A surrounding white matte is supplied by the loader at full screen size.
        bounds = ImageChops.difference(image, Image.new('RGB', image.size, 'white')).getbbox()
        if bounds:
            image = image.crop(bounds)
        image.thumbnail((LOGO_W, LOGO_H), Image.Resampling.LANCZOS)

    while True:
        body = bytearray(struct.pack('<HH', *image.size))
        pixels = iter(image.tobytes())
        colors = ((r >> 3) << 11 | (g >> 2) << 5 | b >> 3
                  for r, g, b in zip(pixels, pixels, pixels))
        for _ in range(image.height):
            for color, run in groupby(islice(colors, image.width)):
                body += struct.pack('<HH', sum(1 for _ in run), color)
        if len(body) <= AMIGA_PNG_MAX:
            blob = b'R565' + struct.pack('<I', len(body)) + body
            return blob.ljust((len(blob) + SECTOR_BYTES - 1) // SECTOR_BYTES * SECTOR_BYTES, b'\0')
        # Very detailed bitmaps may not fit the conventional-memory asset slot.
        image = image.resize((max(1, image.width * 4 // 5), max(1, image.height * 4 // 5)),
                             Image.Resampling.LANCZOS)


def pack_png(data):
    if not 45 <= len(data) <= AMIGA_PNG_MAX:
        raise ValueError(f'Amiga PNG must be 45..{AMIGA_PNG_MAX} bytes; use a smaller/losslessly optimized PNG')
    if data[:8] != SIGNATURE or data[8:16] != b'\0\0\0\rIHDR':
        raise ValueError('Invalid Amiga PNG signature or IHDR')
    width, height, depth, kind, compression, filtering, interlace = struct.unpack_from('>IIBBBBB', data, 16)
    allowed = {0: (1, 2, 4, 8, 16), 2: (8, 16), 3: (1, 2, 4, 8), 4: (8, 16), 6: (8, 16)}
    if not (1 <= width <= 2048 and 1 <= height <= 2048 and depth in allowed.get(kind, ()) and not (compression or filtering or interlace)):
        raise ValueError('Amiga PNG requires non-interlaced PNG, supported color type/depth, dimensions <= 2048x2048')
    blob = b'APNG' + struct.pack('<I', len(data)) + data
    return blob.ljust((len(blob)+SECTOR_BYTES-1)//SECTOR_BYTES*SECTOR_BYTES, b'\0')


def load_asset(root):
    folder = Path(root) / 'src/apps/amiga'
    path = folder / 'boot.png'
    if not path.is_file():
        path = folder / 'boot-fallback.png'
        print('WARNING: src/apps/amiga/boot.png missing; using the supplied screenshot crop (boot-fallback.png).')
    try:
        return path, pack_png(path.read_bytes())
    except (OSError, ValueError) as exc:
        raise ValueError(f'{path}: {exc}') from exc
