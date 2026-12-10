# Stage 183: Amiga icon dragging

Base: Stage 182. No existing source/archive entries removed.

- WDM.DLL computes old/new visible bounds for static drawer icons, ADF
  directory/file icons and utility starters, including their labels.
  Bounds include two pixels of padding, client clipping and screen clipping.
- Snapshot mode `A183_DIRTY_ICON` carries two rectangles and a two-bit
  scrollbar invalidation mask; the supervisor checks their range and slot.
- The compositor uses the existing RGB565 backbuffer, redraws the clipped
  scene in Z-order, merges nearby rectangles only if the bounding area
  costs no more than both rectangles, and transfers affected pixels. It
  restores the previous pointer and draws the new pointer once.
- Scrollbar tracks are damaged only when their visible thumb changes. If
  the viewport itself must be clamped, the existing client damage path
  is used instead. Nonintersecting icon art and glyphs are skipped.
- Repeated stationary drag reports produce no scene redraw. Returning to
  the original position after crossing the drag threshold works. Releasing
  an unchanged starter in its original window does not trigger a full repaint.
- Initial selection/raise, desktop icon drag, actual cross-drawer transfers,
  a shared starter visible in multiple windows and other global changes may
  still use a full repaint. Ctrl file operations retain their existing behavior.

## Validation

`python -m unittest -v test_amiga183.IconDrag183 test_amiga182.Workbench182 test_amiga181.Utilities181 test_amiga174.Pe174`

23 tests passed, including 100 static icon movements, unchanged/outside
framebuffer checks, ADF files and directories (30-character names),
scrollbar damage, starter drag and full-render pixel equality. The three
legacy C64/Workbench renderer tests also passed.

Native Clang i386 build: 86,948 bytes code/image, 159,796 bytes BSS
(196,608 and 262,144 reserved respectively). PE full script hit the
execution time limit before its Amiga tail; all ten Amiga PE binaries
were then built separately using its same compiler and linker flags.
All expected NET_NAMES outputs existed. Supervisor linked at test
base 0x11e000: 108,982 bytes. Both release checks report Stage 183.
Known RWX linker warnings remain. NASM, QEMU and xorriso are not
available here; actual guest speed and full ISO boot remain unverified.
