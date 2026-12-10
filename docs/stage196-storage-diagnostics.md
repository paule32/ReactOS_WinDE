# Stage 196 - C: drive unavailable in graphical file chooser

Base: complete Stage 195 source archive. Stage 30 build argument unchanged.

## Changes

The Stage 195 error occurs before R54_MKDIR, when shell_mount54 fails.
The graphical boot supervisor previously omitted the ata_diag115 callback
already configured by the dBASE supervisor. It now enables ATA error reporting
and the existing single retry for transient ATA command errors/timeouts during
mount. No retry of uncertain writes is introduced. Removed redundant C: mounts
in the editor key/command dispatcher; list/load/save/folder actions still mount
and validate their selected volume. This avoids touching C: when opening a D:
chooser. The actual C: mount result is now reported in the status line and the
Create Folder MessageBoxA, without issuing a second diagnostic mount. USB and
CD-ROM routing and FAT safety checks are unchanged.

## If the issue persists

C: expects the existing dedicated REDE FAT32 raw image on primary IDE slave
(`-drive file=reactos-de-hdd.img,format=raw,if=ide,index=1`). Do not format it.
Shut QEMU down and back up the image before running the read-only inspection:

    python tools/diskinfo115.py reactos-de-hdd.img

Alternatively, in the dBASE DOS console, use `diskinfo c:` and `mount c:`.
Report the exact new MessageBox text, and whether C: can list directories.
The actual user disk image and QEMU are not available here; a persistent mount
failure (missing device, incompatible geometry, or divergent FAT mirrors)
requires diagnosis of that image. No validation bypass or automatic repair is
implemented.

## Validation

- Folder host: 16 existing error cases, 24 specific diagnostic cases in both
  modes, and successful mkdir after simulated mount recovery.
- Dialog host: C/D round trips, no redundant mount for D:, accurate C: error.
- Editor model, dialog raster harness, real supervisor FAT mount/retry and
  offline image inspection passed. PE build and PE/manifest checks passed.
- 32-bit supervisor build: 117223 bytes at test base 0x110000, ISO-only mode.
- Nine distinct unittest cases passed (initial PE-dependent test was rerun
  successfully after building PE images). NASM and QEMU unavailable; no full
  ISO/guest verification.
