"""BIOS floppy layout, mirrored by src/include/bootlayout.inc.

Stage 30 Fix 2 increases the flat kernel from 48 to 64 KiB. Older
stages retain their original sector positions and physical addresses.
"""
SECTOR_BYTES = 512
FLOPPY_BYTES = 1474560
KERNEL_LBA = 17
RAMDISK_SECTORS = 64
NATIVE_SECTORS = 128


def kernel_sectors(stage):
    if not 2 <= stage <= 30:
        raise ValueError('kernel layout requires Stage 2 through 30')
    return (128 if stage >= 30 else 96 if stage >= 28 else
            80 if stage >= 23 else 64 if stage >= 16 else
            48 if stage >= 9 else 32 if stage >= 6 else 16)


def kernel_bytes(stage):
    return kernel_sectors(stage) * SECTOR_BYTES


def fat_lba(stage):
    return KERNEL_LBA + kernel_sectors(stage)


def native_lba(stage):
    return fat_lba(stage) + RAMDISK_SECTORS

# Stage 30 Fix 12: optional raw PNG payload after native code.
AMIGA_PNG_BASE = 0x78000
AMIGA_PNG_END = 0x98000
AMIGA_PNG_MAX = AMIGA_PNG_END - AMIGA_PNG_BASE - 8

def amiga_png_lba(stage):
    if stage != 30:
        raise ValueError('Amiga PNG requires Stage 30')
    return native_lba(stage) + NATIVE_SECTORS
