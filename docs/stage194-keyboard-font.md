# Stage 194 - Global keyboard release and editor font

Base: complete ReactOS DE Stage 193 source archive. The existing Stage 30
build command is unchanged; the kernel release marker now identifies Stage 194.

## Shared input

- `input_key` tracks PS/2 normal and E0 scan-code identities separately and
  distinguishes new makes from hardware typematic makes. A break clears the
  held state. Repeated Caps Lock makes no longer toggle Caps Lock.
- USB HID emits a break (ASCII zero) for ordinary keys and extended cursor
  keys on release; the repeat timer is stopped for the released usage. Existing
  Alt+Tab and Ctrl release handling remains in place.
- The common 32-entry ring coalesces pending repeats of a matching scan code
  and extended bit. Key-up removes those repeats before the consumer sees them.
  First makes, unrelated keyboard events and mouse events are normally kept.
  On exceptional full-ring overflow a break is prioritized over the oldest
  event. The internal bit-4 repeat marker is stripped before dispatch, so the
  original consumer flag ABI is unchanged.
- All four boot targets use this shared ring: graphical desktop, dBASE text UI,
  C64 and Amiga Workbench. The system-modal MessageBox USB path now also uses
  the common ring rather than dispatching USB events directly.
- This is not a blanket clearing of typed application text or the C64 BASIC GET
  character buffer. It removes pending hardware repeats for the released key.

## Editor font

The graphical text editor loads the regular `/WIN32/FONTS/CONSOLAS.TTF` first,
without synthetic bold. Existing alternate editor fonts remain fallbacks.
Place a licensed `CONSOLAS.TTF` or `consola.ttf` in `data/fonts`, or point
`REDE_FONT_DIR` to the font directory. The ISO builder stages the canonical
uppercase filename, preferring the exact regular face over the short alias.
No proprietary TTF binary is included. Other GUI control fonts are unchanged.

## Validation

`python -m unittest -v test_input194 test_usb_console30 test_editor_font163 test_hid192 test_c64_mouse191 test_c64185 test_c64186 test_workbench173 test_amiga174 test_folders193`

68 tests: 67 passed, one PE/ISO loader test skipped due to missing PE build.
The real HID decoder and UHCI register/DMA model cover a hold exceeding four
seconds and the subsequent release on all four boot targets. The assembly
queue test covers 500 repeated PS/2 makes, wrap-around, mouse preservation,
ordinary key release, Caps Lock and saturated queue break priority. For that
host-only test NASM instructions are translated to GNU as, privileged CLI
is omitted and ELF64 register saving is used if ELF32 execution is unavailable.
The actual boot kernel, ISO and QEMU guest were not built/run here because
NASM and QEMU are unavailable. The proprietary Consolas raster itself was not
visually verified; selection/staging and native rasterizer tests passed.
