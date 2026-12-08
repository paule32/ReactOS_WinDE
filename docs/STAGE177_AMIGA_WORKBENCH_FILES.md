# Stage 177 - mounted OFS Workbench drawers and file operations

Baseline: ReactOS_WinDE_stage176_source.zip. Release 177 retains internal build stage 30.

## Mounts and format

All Amiga programs are PE32 user-mode images under `/AMIGA/APPS`. The build adds
`MOUNT.EXE` (internal build name AMOUNT.EXE) and `FILEOP.EXE` (AFILEOP.EXE).
Both use ADF.DLL and the existing FAT32 system service. FORMAT opens the target
first and refuses existing files, including unmounted images; CREATE also
rejects duplicate FAT directory entries. No overwrite/erase confirmation or
force switch is provided. A new OFS image is 901120 bytes. FORMAT selects the
first free mountpoint after a successful format; if both are occupied it creates
the file but does not replace a mount. MOUNT validates the entire basic OFS
mount structure and selects DF0: then DF1:, or reselects an already mounted
image. A third different image requires UNMOUNT DF0: or UNMOUNT DF1: first.
Mounts persist within the running Workbench session, not across reboot.

Examples:

```
FORMAT WORK.ADF
FORMAT DATA.ADF
DIR DF0:
DIR DF1:
UNMOUNT DF1:
MOUNT.EXE DATA.ADF
MKDIR DF0:Utilities
```

The native renderer displays each mounted drive and independent windows for
root/drawer double clicks. The graphical listing uses a typed line protocol
from DIR.EXE (space counter, directory/file names), not a parse of the human
readable DIR output. Opening a drawer calls the real OFS filesystem. The
first 24 entries are shown per window, with a visible overflow notice; DIR
can enumerate the rest. The window count is still 16. Positions are stored
per open window and retained on refresh by name; they are not saved to ADF
.info files. Desktop icons and icons inside drawers can be dragged normally.
WDM.DLL owns mouse/keyboard interaction, selection, context menu and clipboard.

## Context menu

Right click inside an ADF drawer (including the root). Cut (Ctrl+X), Copy
(Ctrl+C), Paste (Ctrl+V), Select All (Ctrl+A), Delete (Del) and New > Folder
are handled by the ring-3 WDM and shell. Select All applies to the displayed
entries. Delete removes selected OFS objects recursively; it respects the
OFS delete-protection bit and has no separate confirmation dialog. New Folder
has an editable ASCII name field (1-30 chars, excluding slash, colon, dot and
dot-dot as whole names), Ok/Cancel/Help. Success creates the actual directory
in the selected ADF and refreshes open windows. Ctrl+drag into another window
copies; Ctrl+drag onto a drawer moves by copy followed by deletion. A drop into
the source subtree is instead a copy and retains the original. Normal drag
changes icon positions, not the underlying filesystem. The two static
Workbench preview trees are not writable filesystems.

## Copy and deletion safety

ADF.DLL preflights the original tree as a finite array of block identities,
checks checksums, ownership, hash chains, allocated bits, directory names,
file data chains and extension blocks, and checks destination free blocks.
A same-image copy into the source subtree uses only this original topology:
FOO can become FOO/FOO without traversing the newly created subtree. The
same case-insensitive name in the destination receives `.1`, `.2`, etc. (the
base is shortened when needed to fit 30 characters). Copies preserve the
ordinary OFS header fields (including owner/group, protection, comments and
modification timestamp), contents and directory tree; block numbers, hash
chains, parent links, checksums and extension chains are regenerated. Hard
links and unsupported filesystem variants are rejected. No overwrite is
performed. A move deletes only after the copy succeeds and leaves the copy
and source in place if deletion is rejected. No-op same-parent moves are
handled without a duplicate. There is no crash-atomic journal: before writes
the bitmap-valid marker is cleared and is restored after successful commit.
If writing fails, the damaged image is rejected by subsequent mount checks.
Keep backups of important images. Operations are serialized and synchronous.
The internal FILEOP request uses an ASCII unit separator between paths;
combined paths that do not fit the 256-byte command ABI are rejected.

OFS file layout reference: https://adflib.github.io/FAQ/adf_info.html (file
header and extension pointer tables, data blocks, bitmap structure).

## Capacity and PMM display

The supervisor sends current physical free/total page counts after each
Workbench event. Workbench Screen displays free bytes, and non-ADF drawer
windows show the RAM fraction between F and E. Mounted OFS drawer gauges
show free filesystem blocks (up to 1756 allocatable 512-byte blocks).
Dirty rectangle window dragging from Stage 174 is preserved; a change to
the global memory value triggers a full repaint. Directory refresh and icon
movement still repaint the scene. The native renderer is still Ring 0;
filesystem operations and WDM policy remain PE32 Ring 3.

## Tests

```
python -m unittest -v test_amiga177 test_amiga176 test_amiga174
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Host integration uses the actual FAT32 filesystem service and OFS driver with
a 64 MiB in-memory FAT32 carrier, real WDM and shell event functions. It covers
existing image rejection, two mounts, mount exhaustion, OFS self-copy,
collision suffixes, 80-block file copy including extension table and metadata,
GUI directory listing and creation, Copy/Paste and Ctrl drag into a drawer
and a different image window. The PE/ISO host loader checks both new programs
and their imports. Native i386 and supervisor builds use Clang with -Werror.
No QEMU, NASM or xorriso in the test environment; actual guest boot and input,
performance and physical disk write behaviour are not verified here.
