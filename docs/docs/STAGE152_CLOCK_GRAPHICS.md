# Stage 152: RTC menu clock and incremental graphics

Base: complete Stage 151 source archive. Build target remains `--stage 30 --native`.

## dBASE / SHELL32

The last eight menu cells (zero-based columns 72..79) show `HH:MM:SS`, with
VGA menu attribute 0x70. At initialization the supervisor reads two stable
CMOS RTC samples, supporting binary/BCD and 12/24-hour modes. An encoded
seconds-since-midnight + 1 travels through the existing initialization and
cooperative idle event; no new syscall or GUI ABI version. The PIT provides
an approximately one-second sampling interval (100 ticks); failed reads
are retried without blocking, retaining the last valid time. Initially an
unavailable RTC displays `--:--:--`. Midnight wraps to 00:00:00. Clock-only
updates change at most eight text cells without rerendering desktop windows;
existing mouse overlay and caret are preserved. The RTC's configured time
is used (no host timezone conversion). Applies to the normal SHELL32 boot
path, not the older embedded recovery text UI.

## Graphical console

The native console already kept logical character-only scrollback and a
reflowed viewport. Stage 152 adds a mapped 16 KiB visible-cell cache
(128 columns * 64 rows * 2 bytes), at COMP_BASE+0x615000. Each word has a
character in the low byte, VGA-like attribute in the high byte (07 normal,
17 selected, bit 7 as an internal caret marker). This does not change the
native console API, history capacity or clipboard format. Black/gray and
selection rendering remain the same RGB565 colors.

On an ordinary foreground-console change, a separate invalidation type 3
updates the existing packed console surface. Changed text rows are cleared
and drawn from the character/attribute comparison, then copied with their
actual stride and clipped bounds to the composition buffer; unchanged rows
are not drawn or copied. The scrollbar is updated separately. On a focus,
geometry or popup change, use the normal full renderer to preserve z-order
and overlay correctness. Pending model changes cannot be lost when a full
paint supersedes a queued partial paint. While any title drag is active,
console model changes are deferred visually until release, but network ticks
continue to update the model.

## Graphical title dragging

Stage 151 already used a packed RGB565 window surface and a separate
stationary desktop snapshot. Stage 152 reuses that surface rather than
allocating a redundant moving-window copy. When capture starts, snapshot the
stationary desktop; normal motion uses only the cached moving surface.
Threshold: at least eight pixels of displacement on either axis from the
last published/requested position. On release apply any remaining delta if
movement started; a small click jitter alone does not move the window.
Restore only the part of the old rectangle not intersecting the new one.
Clipping preserves a visible grip and the taskbar. Release invalidates the
capture and triggers a normal composition; the mapped cache is reusable.
If focus, menu or geometry changes invalidate the capture, fall back safely
to the full compositor. This is not a general arbitrary-z-order damage
region engine: the dragged/focused window is the topmost one.

Publication now compares each affected row with the hardware shadow and
writes only the span from the first to the last changed DWORD to the LFB and
shadow. Cursor-only and damage-band modes still respect old/new cursor rows.
Full initial scanout remains full. Instrumentation: comp_written_bytes152,
comp_move_restored_pixels152, console_fast_frames152. These are debug
counters, not measured FPS. Host case (300 x 260 window, delta 100 x 50)
restores 36,000 rather than 78,000 background pixels.

Build:
```
python build.py --stage 30 --native && python build_iso.py --stage 30
```
Manual tests:
```
python -m unittest -v test_desktop141 test_console_ui30 test_resize_cursor test_compositor test_boot_video30 test_window_frame test_usb_console30
```
