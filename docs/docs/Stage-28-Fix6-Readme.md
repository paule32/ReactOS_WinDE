# Stage 28 Fix 6 – Font Viewer startup

Based on Fix 5. Build with `python build.py --stage 28 --native` and `python build_iso.py --stage 28`.

The F key opens the viewer even if the native FAT32 mount failed. In this case it displays an offline message and never calls the unavailable C API. Empty font lists show an explicit message. F also restores the reserved first window slot after destruction.

Debug markers: `NATIVE FONT MODULE ENABLED`, `NATIVE FAT32 MOUNT OK` or `NATIVE FAT32 NOT AVAILABLE`, and `NATIVE FONT VIEWER OPEN`. The disk must be the REDE FAT32 image on IDE index 1. No font files are bundled.

Host regression: 42 tests passed. NASM/QEMU are unavailable in the build environment; guest operation remains unverified.
