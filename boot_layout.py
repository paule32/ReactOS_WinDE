"""BIOS floppy layout, mirrored by src/include/bootlayout.inc.

Stage 30 stages up to 208 KiB of packed kernel data in conventional RAM
and decodes it into a 448 KiB destination in extended RAM. Stages 2-29
keep their original sector positions and addresses.
"""
import struct

from native_layout119 import (STAGE_BASE as NATIVE_STAGE_BASE, LOAD_BASE as NATIVE_LOAD_BASE,
                              RAMDISK_STAGE as RAMDISK_STAGE_BASE_30, SECTORS as NATIVE_SECTORS)
# Retain the public layout imports used by older build scripts and tests.
from tools.boot_api50 import (
    SHELL_BOOT_API_ALIGNMENT, SHELL_BOOT_API_SIGNATURE, SHELL_BOOT_API_VERSION,
    validate_boot_api,
)

SECTOR_BYTES = 512
FLOPPY_BYTES = 1474560
KERNEL_LBA = 17
RAMDISK_SECTORS = 64
KERNEL_STAGE_BASE = 0xC000
KERNEL_BASE_30 = 0x100000
KERNEL_BYTES_30 = 448 * 1024
RAMDISK_BASE = 0x20000


def kernel_sectors(stage):
    if not 2 <= stage <= 30:
        raise ValueError('kernel layout requires Stage 2 through 30')
    return ((NATIVE_STAGE_BASE - KERNEL_STAGE_BASE) // SECTOR_BYTES if stage == 30 else
            96 if stage >= 28 else
            80 if stage >= 23 else 64 if stage >= 16 else
            48 if stage >= 9 else 32 if stage >= 6 else 16)


def kernel_disk_bytes(stage):
    return kernel_sectors(stage) * SECTOR_BYTES


def kernel_bytes(stage):
    return KERNEL_BYTES_30 if stage == 30 else kernel_disk_bytes(stage)


def fat_lba(stage):
    return KERNEL_LBA + kernel_sectors(stage)


def native_sectors(stage):
    return NATIVE_SECTORS if stage >= 30 else 128


def native_lba(stage):
    return fat_lba(stage) + RAMDISK_SECTORS

# Stage 30 Fix 12: optional raw PNG payload after native code.
AMIGA_PNG_BASE = 0x78000
AMIGA_PNG_END = 0x98000
AMIGA_PNG_MAX = AMIGA_PNG_END - AMIGA_PNG_BASE - 8

def amiga_png_lba(stage):
    if stage != 30:
        raise ValueError('Amiga PNG requires Stage 30')
    return native_lba(stage) + native_sectors(stage)

# Fix 15: the original 4096-byte C64 character ROM occupies a fixed
# slot after the maximum PNG window. These two boot targets share RAM.
C64_ROM_BYTES = 4096
C64_ROM_BASE = AMIGA_PNG_BASE
C64_ROM_SECTORS = (8 + C64_ROM_BYTES + SECTOR_BYTES - 1) // SECTOR_BYTES
C64_LOGO_BASE = C64_ROM_BASE + C64_ROM_SECTORS * SECTOR_BYTES
C64_LOGO_MAX = AMIGA_PNG_END - C64_LOGO_BASE - 8

def c64_rom_lba(stage):
    return amiga_png_lba(stage) + (AMIGA_PNG_END-AMIGA_PNG_BASE)//SECTOR_BYTES


def pad_kernel(data, stage):
    """Check the real assembled size before padding a flat kernel image."""
    budget = kernel_bytes(stage)
    if not data:
        raise ValueError('NASM kernel is empty')
    if len(data) > budget:
        raise ValueError(f'NASM kernel needs {len(data)} bytes; budget {budget} bytes; '
                         f'overflow {len(data)-budget} bytes. '
                         'Update boot_layout.py and bootlayout.inc together; '
                         'do not increase TIMES alone.')
    return data.ljust(budget, b'\0')

# Fix 20: independent text UI, embedded inside the existing relocated kernel.
TEXTUI_BASE = 0x120000
TEXTUI_OFFSET = TEXTUI_BASE - KERNEL_BASE_30
TEXTUI_SIGNATURE = b'TUI1\x04\0\0\0'

def embed_textui(kernel, module):
    if len(kernel) > TEXTUI_OFFSET:
        raise ValueError(f'NASM kernel needs {len(kernel)} bytes; text UI starts at offset {TEXTUI_OFFSET}. Update kernel subregion layout.')
    if not kernel or len(module) < 20 or len(module) > 0x10000 or module[:8] != TEXTUI_SIGNATURE:
        raise ValueError('invalid text UI payload')
    if any(not TEXTUI_BASE+20 <= p < TEXTUI_BASE+len(module) for p in struct.unpack_from('<3I',module,8)):
        raise ValueError('invalid text UI entry points')
    return kernel.ljust(TEXTUI_OFFSET,b'\0')+module

# Fix 54: independent PE boot files; share staging RAM with mutually
# exclusive retro assets, never with the protected-mode kernel.
SHELL_BUNDLE_BASE=0x78000
SHELL_BUNDLE_MAX=128*1024
def shell_bundle_lba(stage):
    return c64_rom_lba(stage)+C64_ROM_SECTORS

# Optional Stage 223 codec extension after the maximum PE boot bundle.
BOOTCODEC223_BASE = 0xa000
BOOTCODEC223_SECTORS = 16
BOOTCODEC223_BYTES = BOOTCODEC223_SECTORS * SECTOR_BYTES
BOOTCODEC223_WORKSPACE_BASE = KERNEL_BASE_30 + KERNEL_BYTES_30
BOOTCODEC223_WORKSPACE_BYTES = 16 * 1024
BOOTCODEC223_WORKSPACE_END = BOOTCODEC223_WORKSPACE_BASE + BOOTCODEC223_WORKSPACE_BYTES
def bootcodec223_lba(stage):
    if stage != 30: raise ValueError('boot codec requires Stage 30')
    return shell_bundle_lba(stage) + SHELL_BUNDLE_MAX // SECTOR_BYTES

# Optional dBASE network module. Do not shift the boot codec or BIOS PE window.
NET235_BYTES = 28 * 1024
def net235_lba(stage):
    return bootcodec223_lba(stage) + BOOTCODEC223_SECTORS


def amiga_logo_lba(stage):
    """Early RGB565 logo after the reserved recovery network slot."""
    return net235_lba(stage) + NET235_BYTES // SECTOR_BYTES


def reactos_logo_lba(stage):
    return amiga_logo_lba(stage) + (AMIGA_PNG_END - AMIGA_PNG_BASE) // SECTOR_BYTES


def c64_logo_lba(stage):
    return reactos_logo_lba(stage) + (AMIGA_PNG_END - AMIGA_PNG_BASE) // SECTOR_BYTES
