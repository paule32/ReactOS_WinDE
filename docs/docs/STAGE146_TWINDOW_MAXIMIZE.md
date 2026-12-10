# Stage 146: TWindow title double-click

Base: complete ReactOS_WinDE_stage145_source.zip. No baseline files removed.

- Double-click the top frame/title row of any DBASEC TWindow (FORM or log)
  to maximize to the 80-column by 23-row desktop workspace: x=0, y=1,
  w=80, h=23. Menu row 0 and status row 24 are not overwritten.
- A second double-click restores the exact former rectangle. The close
  control [x] remains a single-click close target. While maximized, title
  dragging and manual log resizing cannot change the saved rectangle.
- A double-click is two consecutive left presses on the same title cell
  within 50 PIT ticks (500 ms), with an unmoved completed first click.
  The shell sends its desktop-wide mouse press serial in GUI_MOUSE.field,
  so intervening clicks in other windows or menus invalidate the pair.
  Timer and press serial comparisons use unsigned wrap-safe arithmetic.
- Each window has its own TWindowZoom state, initialized to zero. The
  TVISION.DLL export TWindowToggleMaximize(TWindow*, TWindowZoom*) owns
  geometry save/restore; the existing TWindow layout remains unchanged.
  DBASEC owns mouse input and per-window zoom state. No new GUI wire field
  or ABI version is introduced. Rebuild matching SHELL32, TVISION, DBASEC.
- Log scrollbars and error colors remain active when maximized. Scroll
  offsets are clamped to the changed viewport. F2 retains the log's
  maximized state and saved normal geometry; generated forms are recreated
  from the new source as before. A full-size log has no visible external
  shadow because there is no remaining space inside the workspace.

Build and regression tests:

    python build.py --stage 30 --native
    python build_iso.py --stage 30
    python -m unittest -v test_stage144 test_editor143 test_desktop141

The host integration test uses the real shell mouse dispatcher, TVISION
and DBASEC entry points with a mocked guest GUI transport. A complete
BIOS/QEMU runtime test was not performed (tools unavailable).
