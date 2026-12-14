"""Package the user-provided C64 character ROM without changing its bytes."""
from pathlib import Path
import struct
from boot_layout import C64_ROM_BYTES, C64_ROM_SECTORS, SECTOR_BYTES

def pack_rom(data):
    if len(data) != C64_ROM_BYTES:
        raise ValueError(f'C64 character ROM must be exactly {C64_ROM_BYTES} bytes')
    return (b'C64R' + struct.pack('<I', len(data)) + data).ljust(C64_ROM_SECTORS*SECTOR_BYTES, b'\0')

def load_rom(root):
    path = Path(root) / 'src/apps/c64/chargen-901225-01.bin'
    try:
        return path, pack_rom(path.read_bytes())
    except (OSError, ValueError) as exc:
        raise ValueError(f'{path}: {exc}') from exc
