"""Pack the original PNG and a fast RGB565 raster for the BIOS loader."""
from io import BytesIO
from itertools import groupby, islice
from pathlib import Path
import struct
from boot_layout import AMIGA_PNG_MAX, KERNEL_BYTES_30, SECTOR_BYTES

SIGNATURE = b'\x89PNG\r\n\x1a\n'
LOGO_W, LOGO_H = 800, 448


<<<<<<< HEAD
def _rgb565(image):
    pixels = iter(image.tobytes())
    return ((r >> 3) << 11 | (g >> 2) << 5 | b >> 3
            for r, g, b in zip(pixels, pixels, pixels))


def _pad_logo(magic, body):
    blob = magic + struct.pack('<I', len(body)) + body
    return blob.ljust((len(blob) + SECTOR_BYTES - 1) // SECTOR_BYTES * SECTOR_BYTES, b'\0')


def pack_logo(png, *, background='white', compressed=False):
    """Pack RGB565 pixels for the loader, preserving dimensions if they fit."""
    from PIL import Image, ImageChops

    with Image.open(BytesIO(png)) as source:
        image = Image.new('RGBA', source.size, background)
        image.alpha_composite(source.convert('RGBA'))
    image = image.convert('RGB')
    if image.width > LOGO_W or image.height > LOGO_H:
        # A matching matte is supplied by the loader at full screen size.
        bounds = ImageChops.difference(image, Image.new('RGB', image.size, background)).getbbox()
=======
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
>>>>>>> 0fc014fceb9efeecdddac9ba69a2d352062515de
        if bounds:
            image = image.crop(bounds)
        image.thumbnail((LOGO_W, LOGO_H), Image.Resampling.LANCZOS)

<<<<<<< HEAD
    if compressed and image.width * image.height * 2 <= KERNEL_BYTES_30:
        from tools.pack_kernel import pack_kernel_image

        pixels = struct.pack(f'<{image.width * image.height}H', *_rgb565(image))
        dimensions = struct.pack('<HH', *image.size)
        body = dimensions + pack_kernel_image(pixels, 'lz4')
        if len(body) > AMIGA_PNG_MAX:
            body = dimensions + pack_kernel_image(pixels, 'deflate')
        if len(body) <= AMIGA_PNG_MAX:
            return _pad_logo(b'RZ65', body)

    while True:
        body = bytearray(struct.pack('<HH', *image.size))
        colors = _rgb565(image)
=======
    while True:
        body = bytearray(struct.pack('<HH', *image.size))
        pixels = iter(image.tobytes())
        colors = ((r >> 3) << 11 | (g >> 2) << 5 | b >> 3
                  for r, g, b in zip(pixels, pixels, pixels))
>>>>>>> 0fc014fceb9efeecdddac9ba69a2d352062515de
        for _ in range(image.height):
            for color, run in groupby(islice(colors, image.width)):
                body += struct.pack('<HH', sum(1 for _ in run), color)
        if len(body) <= AMIGA_PNG_MAX:
<<<<<<< HEAD
            return _pad_logo(b'R565', body)
        # Very detailed bitmaps may not fit the conventional-memory asset slot.
        image = image.resize((max(1, image.width * 4 // 5), max(1, image.height * 4 // 5)),
                             Image.Resampling.LANCZOS)


def load_reactos_logo(root, *, compressed):
    path = Path(root) / 'src/apps/reactos/boot.png'
    try:
        return pack_logo(path.read_bytes(), background='black', compressed=compressed)
    except (OSError, ValueError) as exc:
        raise ValueError(f'{path}: {exc}') from exc
=======
            blob = b'R565' + struct.pack('<I', len(body)) + body
            return blob.ljust((len(blob) + SECTOR_BYTES - 1) // SECTOR_BYTES * SECTOR_BYTES, b'\0')
        # Very detailed bitmaps may not fit the conventional-memory asset slot.
        image = image.resize((max(1, image.width * 4 // 5), max(1, image.height * 4 // 5)),
                             Image.Resampling.LANCZOS)
>>>>>>> 0fc014fceb9efeecdddac9ba69a2d352062515de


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
