---
title: Stage 29 - Explorer
---

# Stage 29 - Explorer

Basis: Stage 28 Fix 8. Native FAT32 module is mandatory for Stage 29 and automatically enabled by build.py. Earlier explicit stage targets are retained.

![Explorer architecture](images/stage29-explorer.svg)

Build: `python build.py --stage 29` and `python build_iso.py --stage 29`.
Use the existing dedicated REDE FAT32 primary slave image (QEMU IDE index=1). No formatting or import is necessary when reusing an existing image. Open Explorer with E, Font Viewer with F. Both share window slot 1; switching preserves the font cache. Explorer is read-only. Select directories/files by clicking rows or pressing 0-9. N/P navigate pages, U goes to parent, R refreshes, Esc leaves preview or closes Explorer. Up to 16 nested short-name directory components, 10 entries per page, file sizes in bytes, first 96 bytes as hex/ASCII preview. No executable launch, copy, delete, long filenames or independent process yet. A missing disk is reported in the window. Bitmap font is limited; ASCII preview is converted to uppercase for legibility in the guest.

Host test creates a nested directory and 70012-byte file on a real FAT32 image with simulated sector I/O, checks size, preview and parent navigation. Actual BIOS/NASM/QEMU run is unverified in this environment. Native ELF module fits existing link regions; kernel flat binary budget still requires NASM validation.
