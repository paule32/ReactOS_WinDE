# Stage 145: DBASEC interpreter log window

Base: complete uploaded ReactOS_WinDE_stage144_source(1).zip. All original
files are retained. The parser and Stage 144 paging logic are unchanged.

## Window behavior

- Initial log remains green with white text (VGA 0x2F). Its right and bottom
  shadow uses the existing shell compositor shadow convention (0x0700),
  preserving underlying character glyphs. Initial editor layout reserves
  the extra shadow row; the shadow is clipped at workspace boundaries.
- Drag the title to move; drag the bottom-right corner to resize. Minimum
  16 columns x 6 rows; maximum is the available 80 x 23 workspace.
  Menu and status rows are excluded. Both scrollbars remain inside the frame.
- Right vertical and bottom horizontal scrollbars support arrow clicks,
  track/page clicks and thumb dragging. Wheel and arrow keys also scroll;
  Page Up/Down moves vertically by one viewport. Logical lines are not wrapped,
  so long class names and errors can be read using horizontal scrolling.
  Scroll positions are clamped after resizing and reset for a new run.
- A syntax error changes the whole client/text area to white on red (0x4F).
  The title, frame and scrollbars remain green. An allocation failure is still
  reported separately, not misclassified as a syntax error.

## F2 and lifecycle

SHELL32 finds the existing DBASEC GUI process before allocating a new slot.
With an editor available it sends a fresh snapshot of the focused (or last
focused) EDIT document. The first GUI_SOURCE_APPEND chunk sets pressed=1;
DBASEC frees any previous source, clears old parse results and generated FORM
windows, restores the green client area, resets the scroll offsets and raises
its log. The user-chosen position and size are preserved. GUI_RUN parses the
new snapshot and paints it red again if the new source is still invalid.
The green transition is an internal state update, not a guaranteed visible
flash, because parsing and transfer are synchronous. If no editor remains,
F2 raises/reopens a surviving DBASEC log via GUI_REFRESH without parsing or
changing its last result. Closing the log while FORM windows remain allows
F2 to reopen it in the same process; closing all DBASEC windows terminates
that instance. A subsequent run then creates a new process as usual.

The GUI wire layout/ABI remains 6. The pressed field carries the first-chunk
and explicit refresh semantics; no new kernel syscall, DLL export or wire
field is needed. Build the matching set of applications and the ISO together.

## Build and tests

    python build.py --stage 30 --native
    python build_iso.py --stage 30
    python -m unittest -v test_stage144 test_editor143 test_desktop141

Host tests exercise actual C entry points with an isolated mocked guest GUI
transport; real QEMU execution is not established by these tests.
