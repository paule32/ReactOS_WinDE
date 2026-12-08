# Stage 182 - Amiga input, dirty rectangles and OFS disk gauge

Base: Stage 181. No wire-structure size changes. Release marker 182.

## Rendering

WDM.DLL reports dirty mode 0 for cursor-only context-menu motion and
button release; the native renderer restores the old 16x16 pointer area
from the existing RGB565 backbuffer and draws the pointer at its new position.
Mode 4 clips context menu creation/submenu drawing to the overlay rectangle
when the underlying focus and selection are unchanged. Changes to focus,
selection, dialog or file state retain the complete redraw fallback.

Mode 3 clips wheel, scrollbar arrow/page and thumb changes to the window
client/scrollbar region. The existing z-order compositor respects damage
clipping, so foreground windows/overlays continue to occlude the content.
No per-event pixel surface or heap allocation is introduced. Logical shell
lines are stored in the existing fixed 32 x 249-byte buffer, and wrapped rows
outside the visible region are skipped. Unchanged text is not copied a
second time by the native renderer on pointer and RTC events. The full
user-mode snapshot transfer is still required. This is not a proven fix for
all potential guest memory leaks; no guest heap trace was available.

## Mouse wheel

Amiga now enters the existing PS/2 wheel negotiation, which was previously
restricted to dBASE and Windows. Unsupported devices retain legacy packets.
For Amiga USB mice, the UHCI driver requests the HID report descriptor and
selects report protocol only if its layout is verified as three low button
bits plus padding and three signed relative 8-bit X, Y, wheel fields.
Report IDs, other layouts, absolute axes and unsupported descriptors fall
back to boot protocol. Existing common-event wheel semantics are unchanged.
Three lines per wheel notch in the Shell; scroll focus/hover policy unchanged.

## OFS gauge

OFS already reserves one 512-byte header block for every directory,
regardless of name length, in the on-disk bitmap. A fresh 880 KiB ADF has
1756 allocatable blocks. FOO leaves 1755; another directory leaves 1754.
A duplicate name fails without reserving another block. The underlying
block counts remain exact. The renderer shows at least one orange-red pixel
for any nonzero allocation; the rest of the bar is blue, F and E retain
white-on-black markers and there is no numeric overlay. A 122-pixel gauge
cannot represent each individual block with its own pixel; after the first
pixel it grows proportionally. All existing DF0-DF9 windows use the bitmap
of their own image. HDF/HD0-HD9 are not implemented in the baseline.

## Test commands

    python -m unittest -v test_amiga182 test_amiga180 test_amiga179.Format179 test_amiga177.Amiga177
    python -m unittest -v test_amiga181.Utilities181
    python build.py --stage 30 --native && python build_iso.py --stage 30

Host tests include 150 pointer motions over a context menu without changing
the scene, 100 alternating scrollbar-thumb movements, pixel comparisons
against complete redraws, unchanged text and input, HID descriptor validation,
and real FAT32/OFS allocation and workbench gauge refresh. Full guest boot,
actual mouse hardware, and long-duration guest heap profiling remain untested.
