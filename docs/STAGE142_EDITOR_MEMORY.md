# Stage 142 - DOS EDIT, document saving and MEM

Base: complete Stage 141 source archive. All original files retained. No
precompiled executable files are distributed. The existing C64 chargen ROM
resource remains present as required by the ISO builder.

## Console and editor

The GUI console title is `DOS Prompt`. `EDIT`, `EDIT.EXE`, `EDIT TEST.PRG`
and `EDIT C:\DBASE\TEST.PRG` are handled by the console. The console sends
an editor launch request to the shell after its callback returns; it does
not recursively call the GUI supervisor. A missing TXT/PRG file may be
opened as a new named document after a successful parent directory listing.
It is not created until Save. EDIT.EXE has its own entry translation unit
(`src/userland/edit/main.c`), process and document state. Shared TextUI
widgets remain shared source; the shell build excludes the internal editor
renderer using REDE_EDIT_EXTERNAL. The legacy experimental EDITOR.EXE build
is not changed.

File -> Open (Ctrl+O), Save (Ctrl+S), Save As ... operate on the selected
editor. The Save As dialog pins the editor ID when opened and reuses the
Open dialog's directory/file columns, scrollbars, drive selector and
context menu. Existing targets require confirmation; cancel leaves the
original file and document association untouched. C: and E: are supported,
with the existing USB generation checks; D: is read-only. The supported
text extensions remain TXT and PRG; document capacity remains 8192 bytes.

The editor stores a byte-exact saved snapshot. An unchanged document is not
rewritten. A changed document within 35 PIT ticks (approximately 350 ms at
100 Hz) is queued for a later GUI callback. No busy waiting or timer sleep.
Saving uses a temporary short-name file in the same directory and the
existing FAT rename/replace operation. Pre-commit write failure leaves the
old target intact. FAT replacement is not power-loss atomic; temporary files
can remain after I/O errors or uncertain commits. No new cross-process file
locking is introduced. The editor title identifies the file and marks a
modified document with `*`. Failed saves keep the editor document dirty.

## MEM.EXE

`MEM` prints the actual PMM-managed pool, allocated/free KiB, active Ring-3
process count, shared physical DLL pages and the largest contiguous run of
free physical pages. The pool excludes boot-reserved memory and is limited
by the existing PMM 256 MiB physical address range. It is not a promise of
a maximum allocation by one process. `/P` reports process IDs, PE image
size, present user mappings and shared mappings. `/D` reports aggregate
actually shared DLL code pages (reference count > 1). `/F` reports free
pages and contiguous run. `/P` streams bounded chunks via the cooperative
application API. `/ ?` without the space (`/?`) prints help.

The kernel verifies the PMM free counter against the bitmap and reads
actual user page tables, without exposing pointers or raw physical
addresses to userland. The memory service has a versioned read-only ABI.

## Build and verification

Rebuild all userland and kernel components together (GUI ABI 4):

    python build.py --stage 30 --native && python build_iso.py --stage 30

Executed successfully in the development container:

- `python test_desktop141.py` (extended Stage 142 integration assertions):
  real FAT32 mock disk, independent editor instances, DOS EDIT launch,
  Ctrl+S, Save As, overwrite cancellation, deferred save and failed-write
  preservation.
- `python test_memory142.py`: actual kernel accounting code with synthetic
  PMM bitmap/page tables, real MEM command formatter, error propagation and
  all 32 process rows across cooperative callbacks.
- `python test_search140.py`: previous menu, search, DBF and GUI behaviors.
- `python -m unittest -q test_open130 test_network127`: five tests, including
  directory management and FTP/TCP integration.
- `python tools/build_shell54.py`: successful normal PE32 build; SHELL32
  59392 bytes, EDIT 28672, CONSOLE 34816, MEM 4096; fallback 73812/131072.
- `python tools/build_boot_userland50.py --shell --base 0x111300 --cc clang --ld ld.lld`:
  supervisor image 83531 bytes.
- `python tools/build_native.py --stage 30 --cc clang --ld ld.lld`:
  image 72912 bytes, BSS 120336 bytes, both within 196608-byte bounds.

The complete packed PE32 build was attempted but reached the execution
limit; not verified. NASM, QEMU and xorriso are not available in the
container; the complete ISO and real Ring-3 execution on the Windows host
were not verified. USB saves are implemented but not exercised on hardware.
No antivirus scan was performed.
