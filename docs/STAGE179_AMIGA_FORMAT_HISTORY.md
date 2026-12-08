# Stage 179 - ADF formatting, drive state and AmigaShell history

Stage 178 is the source baseline. Internal build stage remains 30.

## FORMAT.EXE

- Retains the existence check and FAT32 carrier/mirror validation. Never overwrites an existing image. Images are 901120 bytes, OFS, DOS0.
- `fat_grow` allocates contiguous runs contained in one FAT sector. The allocator compares both copies, zeroes the free data sectors before publishing the allocation, commits the mirrored sector and links the run. The old ATA sector flush policy is unchanged. The supervisor is cooperative; no concurrent allocator may modify the FAT during this transaction. Ambiguous FAT metadata failures still lock writes.
- The Ring-3 FORMAT process is stepped in increments of at most 128 KiB. Once all bytes are allocated, the ADF DLL writes the three metadata blocks and validates the OFS bitmap/root. `adf_format_empty179` requires an already zeroed image; general `adf_format` retains its zero-initialization semantics.
- After the existence check, the tool reports P0, allocation percentages through P95, and P100 after verification. The native renderer presents a modal progress dialog between the cooperative calls. The supervisor retains the PE slot until completion, validates progress and bounds continuation steps. Formatting is synchronous with the input dispatcher, not a background task; cancellation is not provided. Initial carrier validation may itself take time. If an ordinary I/O error occurs, FORMAT attempts to remove the incomplete image and reports when cleanup fails. A crash or power interruption can still leave an incomplete file.

## Shell and Workbench

- Independent current directories for DF0 through DF9. Bare `DFn:` changes drive, prints the remembered path and invokes DIR for that directory; a fresh mount starts at root. Explicit `CD DF1:/test` stores the path for DF1. `DIR DF1:` still means the root of DF1. Unmount clears that drive's saved path. State is session-local.
- Prompt identifies active drive (`1.DF1:>`), or `1.SYS:>` when unmounted. Drive switches display the full saved path.
- 32-entry command recall, Up/Down, original unsubmitted draft restored after newest history entry. Wrapped input retains vertical caret navigation when possible; at the top, Up recalls history. Left/Right/Home/End/Delete retain editing semantics. History is session-local.
- USB mouse wheel scrolls three text lines per notch over the Shell, or with Shell focused and pointer over the desktop; Page Up/Down still work. Other windows keep their original one-step wheel behavior.
- The F/E gauge uses the actual OFS bitmap count, orange-red fill from E toward F. All open drawers of the same volume share updated free/total block values. Unknown ADF capacity no longer falls back to RAM. Non-ADF demo drawers still show RAM.

## Validation

64 MiB RAM FAT32 disk, same source baseline and test driver: Stage 178 8803 writes / 14391 reads; Stage 179 1849 writes / 11064 reads. This measures actual sector callback counts, not elapsed QEMU time. Nine real progress frames (including 0 and 100). Existing-file test confirms zero writes. 54 test executions passed (includes inherited tests collected by unittest). Real FAT32 and OFS integration, PE ISO loader, USB wheel, history/draft, independent drive paths, framebuffer progress updates and existing storage/mirror/VMM regressions. Clang i386 native and supervisor and PE builds succeeded. Native 77816/196608 bytes; BSS 158312/262144 bytes. Supervisor binary at test base 0x11e000: 107006 bytes. Existing RWX linker warnings. NASM, QEMU, xorriso unavailable; no full boot/ISO/guest runtime timing verified. The Amiga .info and HDF work from Stage 178 remains open.

```
python build.py --stage 30 --native && python build_iso.py --stage 30
python -m unittest -v test_amiga179 test_amiga177 test_amiga176.FatAdf176 test_fat_mirror21 test_native_storage
```
