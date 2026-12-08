# Stage 174 - Amiga PE32 desktop and ADF tools

Stage 173 is the source baseline. Stage 30 remains the boot-layout selector.
Build with `python build.py --stage 30 --native && python build_iso.py --stage 30`.

## Separation

The ISO contains `/AMIGA/APPS/AMISHELL.EXE`, `WDM.DLL`, `FORMAT.EXE`,
`MKDIR.EXE`, and `DIR.EXE`. The internal build names AWDM.DLL, AFORMAT.EXE,
AMKDIR.EXE, and ADIR.EXE avoid collisions with other environments. The Amiga
loader resolves the allowlisted applications and WDM at these exact paths and
checks their kernel-bound SHA-256 manifests. KERNEL32 and optional CABINET
are shared system dependencies, not copies of the Windows desktop WDM.
The ISO builder reads back the Amiga application directory before publishing.

AMISHELL is a persistent ring-3 process while the Amiga screen is active.
WDM owns window geometry, stacking, focus, drawer opening, scroll positions,
menu and screen dragging state. The supervisor validates the exchanged
snapshot before passing it to the native renderer. The individual filesystem
tools have separate executable images, preferred bases and command roles;
they are loaded in separate ring-3 processes on demand. The kernel retains
privileged loading, input, FAT32 device services, framebuffer presentation and
validation. The old native interactive handlers remain host-test-only, not a
guest fallback. On load failure, a static Workbench and pointer remain.

## Rendering

The RAM surface is a back buffer. During window motion the renderer restores
and recomposes the union of the old and new window rectangles in Z-order,
clipped to the Workbench. Nonintersecting windows are skipped. Only the damage
rectangle is copied to the physical framebuffer. Cursor damage is handled
separately. Changes outside this optimized path can still use a full repaint.
Shell lines wrap at the current client width; resizing reflows logical lines.
The orange-red block cursor follows the wrapped input. Input is limited to
240 characters and history retains 32 logical lines.

## ADF tools

A writable FAT32 C: is required. Images are regular files in its root directory
with an 8.3 `.ADF` name, not raw drives. New images are classic nonbootable
880 KiB (1760 x 512 bytes) Amiga OFS DD images, labelled Empty. The formatter
initializes the boot block, root block, directory hash table and allocation
bitmap, including checksums. Existing files are never deliberately overwritten
by FORMAT. MKDIR allocates a directory header, inserts it into its parent's hash
chain and updates the bitmap. The root bitmap-valid flag is cleared during
updates to detect interruptions. This is not a journal or recovery utility.
DIR follows directory hashes, lists directory names and file names/sizes and
returns output in bounded chunks. A long listing may exceed shell history.

Examples (commands are case-insensitive):

```
FORMAT DF0.ADF
MKDIR Utilities
CD Utilities
MKDIR Tools
DIR
CD /
DIR Utilities
MOUNT DF0.ADF
```

FORMAT selects the new image on success; MOUNT selects an existing readable
OFS image. CD changes the logical path in that image after validation; `CD ..`
goes up one level and `CD /` selects the root. DIR without arguments uses the
current directory; an initial slash selects an absolute path. Directory names
are restricted to supported printable ASCII (maximum 30 bytes), path length
127 bytes. The prompt remains 1.SYS:>. No physical Amiga disk controller,
FFS/HD image, file COPY, general third-party executable discovery or bootable
AmigaOS installation is implemented. Foreground operations are synchronous;
large FAT32 allocations and listings can temporarily block the desktop.

## Tests

- `python -m unittest -v test_amiga174.Adf174 test_amiga174.Workbench174 test_amiga174.Pe174`
- `python -m unittest -q test_workbench173 test_workbench172`
- `python -m unittest -q test_ipconfig170 test_native_layout119`

Tests exercise actual OFS blocks, nested directory operations, file listing,
collision chains and invalidation on interrupted writes. Native-renderer host
tests compare dirty repaint against full repaint pixel-for-pixel after drags
across overlapping windows. PE-loader tests use a synthetic ISO9660 image and
verify imports, user-mode page mappings, exact paths and tamper rejection.
They do not execute guest PE instructions or validate live FAT32 disk I/O.
The five PE files, native i386 image and supervisor were built successfully.
The supervisor/native linker emitted existing RWX segment warnings. NASM,
QEMU and xorriso were unavailable, so no complete boot or actual ISO run was
verified, and interactive performance has not been measured in QEMU.
