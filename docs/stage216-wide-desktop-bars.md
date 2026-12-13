# Stage 216 - Correct desktop bars at 132 columns

Base: ReactOS_DE_Stage215.zip. No VGA mode timing, glyph, registry, printing,
or GUI ABI changes.

## Cause

TVISION's legacy TMenuBar/TStatusBar routines assume 80 columns and 25 rows.
TStatusBar fills offsets 1920..1999. In a packed 132-column desktop those
indices address row 14, columns 72..131, and row 15, columns 0..19 (zero based).
The old wide-mode workaround copied from row 24, which did not contain the
intended bar. The clock and shortcuts already used the active stride.

## Changes

* textui.c: fill all W cells in row 0 and H-1. Remove the obsolete copy from
  row 24, which also erased real workspace content in the taller modes.
* textui.c: compose the fixed 80x25 TVISION gadget surface by copying each
  row in and out using the appropriate source and destination strides. The
  legacy accessories retain their geometry and clipping; no scaling or ABI
  change is introduced.
* open_dialog.inc: preserve the actual last row and limit the filename caret
  to the current workspace, including rows beyond the old 25-row boundary.
* desktop141_host.c: inspect every cell of both bars and the empty workspace
  in all seven modes, verify guard cells, compare native gadget geometry and
  check the file-dialog caret and clipping below row 24.

## Verification

The new full-width bar assertion fails with the original Stage 215 rendering
and passes with the fix. The real SHELL32 renderer and child compositor are
used in the host test. `python tools/build_shell54.py` succeeds with clang and
lld-link. The combined command

    python -m unittest test_desktop141 test_stage211 test_stage213 test_stage214 test_stage215 test_search140 test_gadgets62 test_gadgets63

runs 16 tests: 15 pass, one fails. The failure is the pre-existing
`test_gadgets63.Gadgets63.test_shell_menu_and_focus` assertion
`of.open&&!of_cd&&of.count[1]==1`, independently reproduced using an untouched
Stage 215 archive. It is not addressed by this display correction.

QEMU and NASM are unavailable in the test environment. Actual VGA output,
complete kernel/ISO build and guest execution remain unverified. Legacy
accessories still use an 80x25 internal surface, without scaling.
