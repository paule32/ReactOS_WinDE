"""Package raw PNG bytes into the BIOS floppy payload (never decode on host)."""
from pathlib import Path
import struct
from boot_layout import AMIGA_PNG_MAX, SECTOR_BYTES

SIGNATURE = b'\x89PNG\r\n\x1a\n'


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
