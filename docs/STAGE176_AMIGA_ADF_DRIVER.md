# Stage 176: AmigaShell cursor and ADF.DLL

## Baseline and build

Stage 175 is the source baseline. The internal build stage stays 30; the
kernel release marker is 176. Build with:

```
python build.py --stage 30 --native
python build_iso.py --stage 30
```

The published directory `/AMIGA/APPS` contains `AMISHELL.EXE`, `WDM.DLL`,
`ADF.DLL`, `FORMAT.EXE`, `MKDIR.EXE`, and `DIR.EXE`. The ADF DLL is an i386
PE32 user-mode filesystem driver with a sector I/O callback ABI. The
three tools import it instead of statically embedding OFS logic. ISO
lookup, automatic import resolution and SHA-256 manifest checks use the
existing Amiga namespace. KERNEL32.DLL supplies the FAT32 file service;
the kernel has no new Amiga filesystem code.

## Shell editing

Left/right: one character. Up/down: one visual line (current wrap width).
Home/End: beginning/end of the logical input. Backspace/Delete: remove
before/at the caret. Typed characters are inserted at the caret. Page
Up/Down: scroll the viewport through previous output without changing
input. The WDM scrolls the caret into view after edits or navigation;
USB HID keypad digits remain printable. There are no embedded newlines
from visual wrapping. Limit: 240 input bytes, 32 logical output lines.
The existing native host-only legacy shell remains for older tests.

## Working with an ADF image

The carrier must be the existing writable ReactOS DE FAT32 C: superfloppy.
FORMAT in AmigaShell creates a new file, never formats the carrier itself.
It does not overwrite existing images. Names on C: are root-level 8.3
filenames with the ADF extension. Names inside the ADF are case-insensitive
Amiga OFS names, up to 30 ASCII characters (not FAT 8.3 names).

```
FORMAT C:\DF0.ADF
MKDIR Utilities
CD DF0:Utilities
MKDIR Graphics
DIR
CD DF0:
DIR
UNMOUNT
MOUNT DF0.ADF
DIR DF0:Utilities
```

One image is selected per shell session (logical DF0:). FORMAT selects it
after successful initialization and validation; MOUNT validates the
image size, DOS0 signature, root metadata and bitmap checksum and reserved
bits before switching. Failed MOUNT and CD preserve the previous selection.
`CD ..` moves to the parent; `DF0:` or `/` selects the image root in this
shell; forward slash separates components. UNMOUNT is logical (each tool
opens the backing FAT file for its operation, no persistent file handle).
A mount does not publish an OS-wide block device or desktop disk icon.

The driver exports `adf_probe`, `adf_format`, `adf_isdir`, `adf_dir`,
`adf_mkdir`, `adf_read_file`. The last streams OFS file payload via a
callback, checking block type, header key, sequence, size, next block and
checksum. There is not yet a shell TYPE/COPY command or file creation API.
MKDIR allocates an OFS directory header, sets parent/hash-chain links,
updates free-block bitmap and checksums, and marks the bitmap invalid
during the write sequence. An interrupted update can require repair;
there is no automatic repair or transaction rollback.

OFS DD only (DOS0, 1760 x 512 bytes, 880 KiB). FFS, bootable images,
long FAT filenames, multiple mounted images, HD/extended ADF and foreign
FAT carriers are not supported. The existing FAT signature/mirror checks
are kept. ADF filenames and names are not an AmigaOS emulation.

## Validation

`python -m unittest -v test_amiga176 test_amiga174.Adf174 test_amiga174.Pe174`

The new host integration test runs the actual application sources,
actual supervisor FS syscall dispatcher and native FAT32 implementation
with a 64-MiB RAM-backed disk formatted by the real format routine. The
only shim copies 32-bit syscall requests into simulated user pages; no
actual guest CPU execution is claimed. It checks FORMAT, duplicate
protection, mount, nested MKDIR, CD, DIR after remount, absence of FAT
subdirectories, a two-block independently synthesized OFS file read and
checksum rejection. The USB HID test feeds actual HID reports through
renderer/WDM/Shell host code and checks the viewport with a narrow window.
The ISO/PE loader test validates real images and DLL mappings. Full QEMU
boot and ISO build require NASM, QEMU and xorriso and were not run here.
