# Stage 28 Fix 4 — native storage and font modules (integration preview)

Based on Fix 3. Existing boot path unchanged. These C modules compile to i386 ELF relocatable objects; they are NOT yet loaded or called by the NASM kernel. No new guest capability is claimed.

## FAT32
`src/native/fat32.c`: mount a FAT32 superfloppy using caller-provided 512-byte sector callbacks (zero means success). Capacity supplied by caller, LBA relative to volume. Supports mirrored FAT layout, nested directories using padded uppercase 11-byte short names separated by `/`, independent file positions, seek, streaming reads and in-place writes to existing files. Reads/writes stop at EOF; partial transfers reported in `done`. No allocation, extension, creation, deletion, VFAT names, partition discovery, FAT repair or ATA backend yet. A malformed cyclic chain is bounded by the cluster count, but not comprehensively detected. Trusted volumes only.

## TrueType
`ttf.c`: callback-based random access, sfnt 1.0 table directory, head/maxp/hhea/hmtx/loca/glyf validation, Unicode cmap formats 4 and 12, glyph offsets and advance widths. No decoded contours, rasterizer, hinting, composite glyph processing, name table or font manager yet. Not a complete untrusted-font validator.

## Registry
`hive.c`: fixed-size payload in two existing preallocated files, CRC32, sequence number, invalidation of target header before writing payload, header committed last. Caller increments sequence (no wrap support) and supplies durable ordered writes. A successful load restores the newest valid slot. Private format RVH1, not Windows REGF. Existing CM registry is not yet attached. No filesystem image generator or ATA write implementation. No crash-safety guarantee on actual hardware without ordered flushes.

## Build and tests
`python tools/build_native.py` requires an ELF-target GCC and GNU ld supporting i386 (on Windows use WSL or suitable cross tools). `python -m unittest test_native -v` uses host GCC and synthetic sector callbacks; real font test uses an existing system font and skips if unavailable. No font files distributed. Existing Stage 28 build remains unchanged.
