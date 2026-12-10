# Stage 172 - Amiga Workbench

Basis: complete Stage 171 source archive. Build selector remains Stage 30.
Only the interactive native Workbench renderer/input logic, its tests, release
marker and documentation are changed. C64, dBASE and Win32 are unchanged.

## Geometry and composition

- RGB565 surface 800 x 600. All four initial margins are 36 pixels, inherited
  from the previous title-bar Y position. The viewport is [36,764) x [36,564).
- The 23-pixel white title bar starts at y=36 and may slide down to y=541.
  The desktop content is translated by the same Y offset. Windows and icons
  are clipped at the left/right boundaries, below the title bar and above y=564.
  The title bar is rendered above the windows; a dark blue background is
  exposed by sliding it down. This is a visual foreground/background separation,
  not an implementation of arbitrary independent AmigaOS screens.
- Pointer hotspot is clamped to x=36..763 and y=screen_top..563; its sprite is
  clipped at the right/bottom viewport boundary. While dragging the screen,
  the pointer may pull the title back upward. Mouse-only motion still restores
  the old cursor rectangle rather than recomposing the scene.
- Windows retain their logical geometry when the screen moves. Window movement
  permits partial overlap of the viewport edges, retaining a reachable title
  strip at the upper edge when the screen is in its initial position.
- Window edges and corners change geometry; the lower-right size gadget has
  priority. Minimum size 150 x 90 pixels, maximum 800 x 600. Resize uses the
  original geometry at button-down to avoid cumulative drift. Content is clipped
  to the window client rectangle; titles cannot paint over the title gadgets.
- Disk label width is measured as 7*n-2 pixels before positioning the artwork.
  Disk, drawer, shell, preference, trash, pointer, printer and serial artwork
  has been revised with hand-drawn classic-style pixel details. No original
  AmigaOS artwork is bundled or claimed to be pixel-identical.

## Verification

`python -m unittest -v test_workbench172.Workbench172 test_retro30 test_retro_pm32 test_build171`
passed 15 tests, including six new framebuffer/input tests. The native i386
module built successfully with `python tools/build_native.py --stage 30`:
72764/196608 bytes code image; 120676/196608 bytes BSS.
Both build entry points report Stage 172. NASM, QEMU and xorriso were unavailable;
full boot and ISO testing and visual comparison in a guest remain outstanding.
The static emergency Workbench fallback in assembly remains unchanged.
