# Stage 197: Win32 FORMAT and C: diagnostics

Source baseline: Stage 196. No existing source entries removed.

## Commands in the graphical DOS prompt

* `DIR C:`: mounts C: on demand and displays the actual failure reason if the
  mount fails. Unrelated commands and D: directory operations no longer cause
  an unnecessary full FAT32 mount/scan.
* `DISKINFO C:`: read-only geometry, signature and mirror/ATA diagnostics.
* `CHKDSK C:`: read-only FAT allocation/root-chain check; not a full checker.
* `FORMAT C:` (or `FORMAT.EXE C:`): separate 32-bit console PE under
  `/WIN32/APPS/FORMAT.EXE`. Kernel confirmation ticket is tied to the calling
  process. Only explicit YES or JA commits; any other answer, Ctrl+C, Esc or
  closing the application cancels. No `/Y` switch. On completion the volume
  is mounted and its FAT mirrors checked. Formatting is destructive.

The existing format service requires the IDE primary slave, 64 MiB--8 GiB,
blank sector zero or a recognized ReactOS DE FAT32 superfloppy, stable capacity
and boot sector, and no active FTP/other foreground app/editor/pagefile.
A failed format can leave incomplete metadata; preserve the original disk.

## Investigating a missing C: volume without modifying it

With QEMU stopped, run `python tools/diskinfo115.py <image>` on the existing
image. Verify the actual QEMU command uses `-machine pc` and
`-drive file=<image>,format=raw,if=ide,index=1`. Do not create a replacement
image with the same name or format an existing data disk just because mounting
failed. Boot the rebuilt ISO and use `DISKINFO C:`. A missing ATA device,
blank boot sector, foreign signature, bad geometry, inconsistent FAT copies
and hardware read failure are distinct conditions. Existing valid storage
should not be formatted. The primary-slave mapping has not been broadened.

## Verification

PE32 and supervisor builds passed (supervisor module 116314 bytes at 0x110000).
Host models test command routing, on-demand mount, error diagnostics, format
confirmation, cancellation and remount failures. The real supervisor was
also tested with a private empty 64 MiB RAM disk: ownership guards, cancellation,
changed boot-sector rejection, actual FAT32 format, mount and mkdir passed.
ISO staging and PE hash-manifest tests passed. The older graphical pixel test
`test_desktop164.Desktop164.test_system_menu_and_console_pixels` fails at the
host link step due to missing PN_LINES/PN_SELECTED in Stage 196 as well as
Stage 197. NASM/QEMU are unavailable; full boot/ISO and the user's real image
remain unverified. No claim is made that the physical cause of the reported
mount failure has been resolved.
