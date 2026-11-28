# Stage 28 Fix 8 - Font switching and preview performance

Based on Fix 7. No disk format changes. Build with `python build.py --stage 28 --native` and `python build_iso.py --stage 28`. Keep existing FAT32 image and attach it as IDE index 1. No font files are included in this archive.

## Font Viewer

- F / OPEN FONT always lists TTF files in the root directory. FONTS / L lists installed files in FONTS. A single result is no longer automatically selected. Click a row or press its digit (0-9).
- A selection is committed only after the TTF parser and the six-size preview both succeed. Failed selection leaves the picker open and preserves the previous font and preview; Escape returns to the previous preview when one exists. CLOSE exits the viewer. Invalid digit selections do not change the active font.
- Empty last pages fall back to the previous page. Missing installed-font directory and directory errors have explicit diagnostics.
- `NATIVE FONT LIST COUNT=<n>`, `NATIVE FONT SELECT BEGIN`, `NATIVE FONT LOAD OK`, and file/format/raster errors identify each operation in the debug log.

## Performance and memory

Eight 4 KiB read-at cache lines replace the previous single 512-byte cache. The cache is invalidated on file switches and failed candidates. Glyph coverage is calculated using winding transitions on each of four subscanlines per pixel row, rather than testing all edges independently at every subsample. The sample locations and 4x4 coverage remain unchanged.

Two 256 KiB compositor surfaces at 0x54380000 and 0x543C0000 hold the last successful and candidate 380x260 RGB565 previews (197600 bytes each). The candidate is copied only on successful rasterization. Subsequent focus changes or window redraws copy the cached client pixels without calling the rasterizer. Existing 4 MiB compositor allocation and 48 KiB NASM kernel budget are unchanged; linker assertions still enforce native code/BSS limits. The fixed ABI appends `native_select_preview` at offset 44; previous entries are retained.

## Verification

44 host tests passed, including repeated root listing after a font switch, two valid fonts, a malformed header, a valid header with non-renderable glyphs, preservation of the old font on failure, and exact comparison of the scanline coverage with the former winding algorithm. GCC/GNU LD and Clang/LLD i386 builds succeeded. A host-only benchmark using the same installed test font and six sizes at -Os measured approximately 0.903 s (Fix 7) and 0.0113 s (Fix 8) with identical RGB565 output. This is not a QEMU measurement. NASM and QEMU are unavailable in the test environment; the guest build and the reported interactive list failure remain to be verified on the user's system.

The viewer continues to display one active font at a time, while the installed-font catalog can store multiple fonts. Composite glyphs, hinting and a general directory browser are unchanged limitations.
