# Stage 165 - DIR masks and compact Window 2 controls

Base: Stage 164 source archive. The text-mode dBASE editor and shell are unchanged.

## Graphical CMD.EXE

`DIR` supports `*` (zero or more characters) and `?` (exactly one non-dot byte), case-insensitive for ASCII. A final `.*` may also match a name without an extension, so `DIR *.*` includes directories and extensionless files. The final path component alone may contain a mask. Examples: `DIR *.TXT`, `DIR FILE?.TXT`, `DIR C:\\*.EXE`, `DIR D:\\WIN32\\FONTS\\*.TTF`. An explicit drive does not change the active drive or its working directory. Paths are still resolved by existing FAT32/ISO services; matching is done on FAT short names or ISO names as returned by those services. The same semantics are used on both drives. Ordinary DIR without a mask is unchanged. The GUI HELP command documents the syntax.

A directory job consumes one candidate per cooperative slice and counts only matching entries. A skipped candidate advances the enumeration cursor and emits no row. Existing cancellation, error reporting, viewport updates and bounded history remain. No recursive globbing, wildcard directory components, wildcard expansion for TYPE/CD or other commands, DOS 8.3 padding rules, or Unicode case-folding is added. FAT still uses 8.3 names.

## WINDOW 2

Positions below are window-local pixel coordinates. Outer frames and 13x13 indicators remain unchanged. Radio buttons move from X=220 to X=217, first Y=84 to Y=81, second Y=108 to Y=102 (row pitch 24 to 21). CheckList indicators move from X=220 to X=217. First Y=166 stays unchanged; second Y=186 to Y=183 and third Y=206 to Y=200 (row pitch 20 to 17). Captions move with their indicators, retaining the indicator-to-label gap. Hit testing uses the same row constants and preserves radio exclusivity and independent check states. The packed-surface regression assertion is moved to the new radio border location; the remaining assertions are retained.

## Verification

33 targeted unittest cases passed: `test_desktop165 test_desktop164 test_desktop158 test_build160_fix1 test_desktop162 test_editor_font163 test_desktop155 test_desktop154`. The new host tests execute the actual GUI CMD entry point with mocked FAT/ISO services and the actual x86 control raster/hit-test routines. Tests cover wildcard matching, drive-prefixed/relative masks, no matches, invalid wildcard paths, row-by-row filtering, cancellation, and control hitboxes/pixels. All PE32 programs built successfully via `python tools/build_shell54.py --output /tmp/rede165-pe`; CMD.EXE is 15872 bytes. The older `test_console_ui30` host assembler harness fails with unhandled NASM percent directives, reproduced on the exact Stage 164 archive; unchanged. No NASM/xorriso/QEMU available, so the complete boot kernel, ISO and guest runtime were not tested. No GitHub changes.
