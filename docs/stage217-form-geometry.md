# Stage 217 - Full-desktop dBASE FORM geometry

Base: ReactOS_DE_Stage216.zip (source only).

## Cause

The shell previously classified DBASEC as a legacy 80x25 GUI process. Its
TWindowInit/Move/Contains/Draw/ToggleMaximize and TCell/TFill/TText/TButtonEx
calls also used fixed 80-column/25-row dimensions. Passing a larger GUI
surface alone would therefore not fix clipping, stride or pointer coordinates.

## Changes

- SHELL32 sends the active geometry and GUI_DISPLAY211 events to DBASEC.
- TVISION exposes additional explicit-surface APIs; original exports are
  unchanged. DBASEC uses the new functions for window frames, log output,
  buttons, shadows, hit tests and maximize/restore.
- Normal FORM bounds retain their logical size; rendering is clipped to the
  workspace (columns 0..cols-1, rows 1..rows-2). Dragging is allowed up to
  x=cols-2, y=rows-2, or x=2-width on the left. At least two columns and the
  title row remain recoverable. Menu/status lines are not overwritten.
- Geometry changes cancel pending drag/button capture and keep existing forms
  and interpreter state. Maximized windows adapt to the new workspace. Normal
  form positions are clamped to remain recoverable when the workspace shrinks.
- The interpreter accepts horizontal property coordinates/sizes up to 132;
  logical form dimensions are capped at 132x58 (largest workspace). The log
  remains fully visible, with its size and scrollbars fitted to the workspace.
- A button release outside the workspace does not invoke its event handler.
- No scaling, registry format or VGA register changes; GUI ABI remains 9.

## Verification

`python -m unittest test_stage217.Stage217.test_form_geometry`

The host regression uses actual EDIT -> SHELL32 -> DBASEC entry points, F2,
mouse routing, parser and TVISION rendering. It checks all seven modes,
right/bottom/left clipping and recovery, menu/status row protection,
maximize/restore, modal continuation, button hits, a 132x58 form with a
button at Left=100/Top=40, a clipped button release, and live mode changes.
Raw HID motion sensitivity and actual VGA output are outside this cell-level test.

Passed existing Stage 145 (log), 146 (zoom), 149 (modal), 199 (inherited
components) tests, plus Stage 144 F2 and Stage 150 exception tests during
the longer regression run. The complete longer regression run timed out.
The final targeted Stage 217 test and PE32 build (including final DBASEC
relink) passed. No NASM or QEMU is installed in the host environment;
complete boot/ISO and guest graphical behavior are not verified.

Rebuild all PE32 programs and the kernel using:

```
python build.py --stage 30 --native && python build_iso.py --stage 30
```
