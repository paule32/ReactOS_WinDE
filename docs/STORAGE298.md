# Project 298 - File Transfer Manager and 256 MiB HDF

Base: Project 297, Stage 254. Build Stage 30 as before.

## Transfer Manager

`transfer298.h` provides shared transfer accounting, progress and verified
chunk copying; `fat_transfer298.h` implements the FAT32/ISO/USB adapter.
The Amiga adapter stages recursive OFS/FFS copies in free image blocks.
Each transfer is cooperative; there is no background job queue.

* NC32 (both editions): F5 copies, F6 moves, F8 recursively deletes after
  confirmation, F4 renames. Escape cancels an active transfer. The progress
  display shows the current file, per-file progress, count and KiB/s.
* Explorer: highlight a destination in the left tree, select the source in
  the right pane, press F5 or F6, confirm with Enter. Escape cancels. The
  status area reports progress. Existing C:/D: support is retained.
* Amiga Workbench: clipboard copy/move and shell COPY/MOVE use the FILEOP
  transfer job. The graphical progress dialog offers Cancel and Escape.
  IMPORT, EXPORT and DELETE retain their existing synchronous paths.

FAT transfers use up to 32768 bytes per chunk, read back each chunk and
publish a temporary target only after verification. Existing destinations
are not overwritten. USB requests retain media-generation checks. Recursive
FAT traversal is bounded to 24 levels and 256-byte paths; names remain 8.3.
ISO9660 can be a source only. Cross-volume move deletes the source after
publication and rechecks the copied content. Cancellation during deletion
cannot roll back already removed entries. An unexpected process termination,
media removal or I/O error may leave a temporary copy. No journaling or
concurrent-writer transaction isolation is provided.

The Amiga adapter transfers up to 64 logical data blocks per step (individual
image I/O callbacks still use 512-byte blocks). It verifies the copy and
publishes the new directory tree after staging. Cancellation before commit
leaves the allocation metadata unchanged; staged bytes in free blocks are
not erased. Commit and source deletion after move are synchronous. No
rollback after commit or protection against power loss is promised.
Rates use the DOS RTC timestamp (2-second resolution); the displayed rate
is zero when a usable time interval is not available.

## HDF image format

Flat, unpartitioned OFS (DOS0) and FFS (DOS1) images from 2 to 256 MiB.
At 256 MiB: 268435456 bytes, 524288 blocks of 512 bytes, root at block
262144, 130 bitmap pages, 25 root bitmap pointers and 105 further pointers
in one bitmap extension block. Block references are 32-bit. ADF DD and
existing HD floppy images remain supported. RDB partition tables and physical
Amiga floppy hardware are not implemented.

All images remain mapped under /AMIGA/ADF = C:\AMIGA\ADF. Examples:

```
FORMAT HD0: 256 FFS
FORMAT HD1: 256 OFS
MOUNT HD0:
DIR HD0:/
```

FORMAT DF0: creates an image file only. Existing images require ERASE to
reformat; that operation preserves the existing geometry/type and uses a
replacement image. It does not resize an existing image. Ensure enough
free FAT32 space (including temporary replacement space). A small existing
FAT32 carrier must be enlarged separately; never format C: to create HDF.

## Verification

Host tests include 256 MiB OFS/FFS images and a verified 34 MiB file copy,
bitmap-extension validation, cancellation before publication, actual FAT32
carrier creation of a 256 MiB HDF, mount and file I/O with unchanged FAT
boot sector, recursive FAT/USB operations, stale media rejection, and
previous NC32/Explorer/Amiga regressions. Run:

```
python -m unittest tests.test_project298 tests.test_project297 tests.test_usb69 -v
```

PE32 applications and native/supervisor components were compiled/linked in
host checks. The supervisor check used USB and the generated PE catalog;
full RDP/GMP packed build and native QEMU execution were not verified.
No native elapsed-time improvement or external emulator compatibility is
claimed. Back up the FAT32 carrier before testing new filesystem code.
