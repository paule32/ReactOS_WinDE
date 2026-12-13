# Stage 222 - GUI and network settings

Based on Stage 220, including the intervening Stage 221 work. The release
marker is Stage 222; the build target remains Stage 30.

## Dialogs and environment switching (221)

- `modal221.asm`, `frame221.asm`: movable executable warning and Shut Down
  dialogs, captured press/release, cancellation when leaving the control,
  caption buttons and keyboard activation.
- `environment221.inc`, `desktop219.asm`: idle-loop transition to dBASE,
  C64 or Amiga. Existing kernel, registry and mounted disk are retained;
  active GUI applications block the transition. Retro targets require their
  existing ISO resources. The text restore path requires supported VGA.
- Supply a locally licensed regular `arial.ttf` in `data/fonts` or in
  `REDE_FONT_DIR` to use Arial. Otherwise the UI font fallback is used.

## Network settings (222)

`settings159.c` formats each IPv4 field as 15 characters plus NUL. The
existing panel ABI uses the first two otherwise unused line bytes for the
caret offset and changed-field mask. Digit input overwrites the current
position; arrows skip separators; period advances to the next octet; Home
and End select the beginning/end, Backspace/Delete clear a digit, Ctrl+A
clears the address and Tab changes fields. Invalid octets are rejected when
applying the settings. Automatic configuration disables manual input.

`panel159.asm` paints the field and the caret using the actual font advance.
`netfields222.asm` coalesces changed fields, uses the software desktop buffer
and publishes the dirty scanline range (including old/new pointer rows).
Covered, clipped, modal or otherwise unsafe cases use a full repaint instead.
This is a fixed mask, not a general text edit control; the caret is steady,
and a field click selects its first digit.

## Verification

`python -m unittest test_panel159 test_stage221` passed all three host tests
(settings input/validation, help panel, modal/caption mouse capture).
These tests do not verify framebuffer output or actual environment transitions.
NASM and QEMU are unavailable in the packaging environment; a complete
kernel/ISO build and live GUI tests remain outstanding.

Build locally: `python build.py --stage 30 --native && python build_iso.py --stage 30`.
