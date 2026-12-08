# Stage 173 - Workbench scrollbars and AmigaShell

Base: complete Stage 172 source archive. The reference screenshot guides the
blue/white/orange drawing style, Workbench Screen caption and F/E gauge.

- Each drawer owns a viewport, horizontal and vertical offsets, selection,
  geometry and z-order. Up to 16 windows; each drawer double-click allocates
  a new slot when available. Closing frees the slot. The initial two windows
  remain unchanged. Other drawers without modeled contents open empty.
- Four scroll arrows move 16 pixels per click. Track clicks move one viewport;
  dragging proportional thumbs reaches both limits. Wheel scrolls vertically.
  Resizing clamps offsets; rendering and hit-testing use identical transforms.
- F/E labels are white on black, above and below the orange drawer gauge.
  The gauge is decorative, not a filesystem capacity measurement.
- Shell opens on a single click, and a second click focuses the same shell.
  It uses a blue console, white text, orange-red block cursor, 32 output lines,
  88 editable input bytes, backspace, Enter, and German CP1252 glyphs.
  Supported preview commands: HELP, ECHO, CLEAR/CLS, VERSION, EXIT. Unknown
  commands report an error. Scrollback uses the same scrollbars. It is not
  an AmigaOS emulator or a mounted Amiga filesystem, and COPY/DIR are not implemented.
- USB HID and PS/2 key events are forwarded only for the Amiga boot target,
  through a new validated native dispatch extension at 0xdc/0xe0. Existing
  native ABI offsets and memory layout are retained. The static fallback is
  unchanged. The shell uses the existing native Workbench implementation.

Build: `python build.py --stage 30 --native && python build_iso.py --stage 30`.
Host tests: `python -m unittest -v test_workbench172 test_retro30 test_workbench173 test_native_layout119`.
28 test executions passed; native i386 image 76160 bytes, BSS 124596 bytes.
Additional USB console suite: 12 passed, one existing NASM-to-GAS host translation
error (also reproduced on Stage 172). NASM, QEMU and xorriso not available here;
no full ISO build or guest USB runtime verification performed.
