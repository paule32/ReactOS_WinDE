# Stage 160 - graphical PE32 launch, registry and editor indexing

Baseline: Stage 159. Build stage remains 30. The original DBASE/EDIT.EXE source is unchanged.

## Launch and process boundaries

WIN32/APPS contains EDIT, SETTINGS, HELP, REGEDIT, EXPLORER, CMD, FONTVIEW, CALC, SYSINFO, WINDOW, NETWORK and RECYCLE (all EXE). The normal desktop start path uses a build-generated application catalog rather than a chain of command-name comparisons. Registered programs retain SHA-256 validation and the graphical event ABI. The GUI resolver prefers WIN32/APPS for unqualified names; it also checks explicit ISO paths and FAT32 paths for text-mode executables. Arbitrary external PE32 GUI programs are not yet supported. PE32 subsystem 3 is rejected before creating a GUI process; subsystem 2 alone does not grant authorization. A rejected text-mode launch opens a modal MessageBox explaining that the program belongs to the text-mode dBASE environment. Enter, Escape and a completed OK click dismiss it; clicking outside does not. The original foreground window is retained.

Separate PE32 instances use separate process page directories. Round-robin dispatch of active graphical processes is cooperative, not preemptive; a non-returning application can still block the dispatcher. Nine PE window slots are available among the twelve desktop handles. The kernel remains responsible for compositing, rendering snapshots, and low-level services. Legacy/demo code is preserved for recovery and compatibility. The newly separated Explorer, console, Font Viewer and utility models do not yet reproduce every legacy feature; in particular console networking/selection and advanced Explorer operations are not fully ported. Network and Recycle windows are informational. No generic Win32 ABI or arbitrary PE execution is claimed.

## Registry

The writable registry is C:/WIN32/HIVES.R32, not on the read-only ISO. The 16 KiB file has two CRC-checked 8 KiB slots; the payload is written before the committed header. Old HIVEA.DAT/HIVEB.DAT are retained and can seed the new file when readable and valid. This is the project's own hive format, not a Windows binary hive. REGEDIT.EXE shows the hierarchy at left and the selected key's values at right, using a bounded read-only registry snapshot (32 keys and 32 values). Editing and unrestricted registry enumeration are not implemented. Legacy migration is implemented but not separately runtime-tested; use a copy of the FAT32 image.

## Editor

The GUI editor keeps its growable document buffer, with dynamically allocated logical line-start and visual-prefix indices. Cursor lookup uses binary search; indices are rebuilt lazily from the affected line. Edits near the beginning can still have linear cost. The dBASE editor is unaffected.

## Verification

32 targeted host tests passed (test_stage160.Launch160, test_stage160.Hive160.test_single_file_two_slots, test_editor159, test_panel159, test_desktop154 through test_desktop158, test_compositor). Includes PE launch classification and modal state, two-slot FAT recovery, and a 600000-byte document with 200001 logical lines. Launch tests use synthetic ISO/FAT fixtures; no real guest process execution is asserted. PE32 and supervisor builds succeeded during development; the last full PE rebuild attempt timed out. Native build succeeded earlier (71196 bytes image, 120644 bytes BSS); supervisor build 97774 bytes, linker RWX segment warning. Full NASM, ISO and QEMU verification unavailable. No GitHub changes.
