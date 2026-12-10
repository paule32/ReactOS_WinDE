# Stage 161: window menus and graphical editor

Base: Stage 160 Fix 2. Existing source paths retained; no GitHub changes.

## Rendering

Window menu headings measure the actual system-font advances and add 4 px
at either side. The same geometry is used for painting and hit testing.
Popup entries use a single regular 12px draw (9pt at 96dpi); shortcuts start
8px after the longest caption, with 3px gaps around the plus sign. Existing
icon gutter and Win95-style backgrounds are retained. The selected heading
and popup's bounding rectangle is saved in COMP_MOVE_BG; changing menus
restores that rectangle and captures the new one. The existing compositor
publishes changed spans in the affected scanlines. Invalid caches, overlapping
modal overlays, dragging, startup without mapped compositor memory and other
conflicting operations use the full repaint path. Dirty modes 5 and 6 are
window-menu and focused-editor updates respectively. Editor mode 6 redraws
its focused window surface, not the entire desktop; the actual framebuffer
publishes changed spans. No QEMU performance benchmark has been performed.

## Graphical editor

The graphical /WIN32/APPS/EDIT.EXE uses ABI 0x16101 and separate PE32 process
state. The text-mode /DBASE/EDIT.EXE is unchanged. The mono atlas uses 14px
instead of 13px, with 9x17 cells in the PE client. The text and logical/visual
line index remain dynamically allocated. Word Wrap defaults on, breaks at
whitespace where possible, splits overlong words, never inserts a document
newline. No-wrap supports horizontal scrolling. Vertical/right and
horizontal/bottom scrollbars appear on overflow. Scrollbars accept track
clicks/drag; mouse wheel moves viewport, not caret. Left mouse drag and
Shift+arrows select text; right click in editor with selection opens context
menu. Ctrl+X/C/V/A/Z/Y dispatch edit commands. Clipboard uses existing system
services with the desktop host as backing owner. Undo/redo stores changed
bytes and revision numbers; a new edit clears redo; undo to saved revision
restores the clean state. History is memory-limited, not fixed-count.
Undo and redo enabled state is sent to the menu. Snapshots contain only
visible rows, selection spans and scroll metadata; no user-space pointers.
Editor window painting reuses the latest snapshot; idle editor polling is
removed. Existing file dialogs, save gate, close warning and PE32 paths remain.

Current limitations: byte-oriented text (not full Unicode), existing ASCII
TTF atlas/fallback, no automatic scrolling during selection drag outside the
viewport; a contiguous buffer and suffix index updates can still cost O(n)
for middle-of-document edits, and no-wrap maximum line width may be rescanned
after edits. Clipboard integration with legacy clients was not verified.
The window-menu fast path and PE editor changes are for regular SHELL54;
legacy recovery uses its old editor. No independent new GUI scheduler or WDM
migration is part of this stage.

## Verified host tests

`python tools/build_shell54.py`: success, GEDIT.EXE 18432 bytes, EDIT.EXE
33792 bytes; independent PE32 subsystem checks passed. `python tools/build_native.py
--stage 30`: native image 71132 bytes, BSS 120644 bytes. `python
tools/build_boot_userland50.py --base 0x11a540 --shell`: 100590 bytes; supervisor
fit checked at that reported prior base (not the final assembled kernel).

`python -m unittest -v test_editor159 test_stage160 test_desktop158 test_desktop154
 test_desktop155 test_desktop157 test_usb_console30 test_compositor
 test_build160_fix1 test_build160_fix2`: 61 pass, 1 initially skipped. The
skipped test `test_build160_fix2.Fix160_2.test_actual_supervisor_fits_reported_base`
passed separately after building the supervisor. Total 62 distinct methods
passed. Editor host uses mocked heap/file/clipboard services; existing FAT
and PE tests are separate. x86 host test exercises actual menu instructions,
checks dynamic heading measurement, opens and switches popup, closes and
verifies every pixel of the restored desktop, and checks startup guard.
The host harness is not a full NASM or guest CPU execution environment.
NASM, xorriso and QEMU unavailable; full boot image, compressed size and
actual guest UI/input behavior are unverified.

Build: `python build.py --stage 30 --native && python build_iso.py --stage 30`.
Or `python build_iso.py --stage 30 --rebuild --output dist/reactos-de-stage161.iso`.
Use a copy of the HDD image and the correct ISO in QEMU. Guest marker:
`REACTOS DE STAGE 161`.
