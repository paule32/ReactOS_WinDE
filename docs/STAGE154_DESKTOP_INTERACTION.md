# Stage 154: Graphical interaction

Baseline: ReactOS_WinDE_stage153_source.zip. No files removed. The public PE32
and GUI ABIs remain unchanged. The graphical kernel desktop still manages at
most three live windows; this stage does not move additional kernel state into
WDM.DLL or change the text-mode dBASE task switcher.

## Appearance

Application menu tabs use `APP_MENU_TAB=38` (formerly 48 pixels); the 20-pixel
bar height and popup row height remain unchanged. Draw, mouse hit testing,
hover and popup positioning share that width. The menu caption is painted twice
with the second pass one pixel to the right, with a shared exclusive clipping
bound. The technique applies both to cached Arial Regular and bitmap fallback.
System menus and Start menu rows use the same ink treatment. The actual fonts
are not shipped; existing Arial loading and fallback are unchanged.

Caption minimize, maximize, restore and close symbols are strengthened by one
pixel while retaining their 16x16 rectangles. The check mark has a second stroke
one pixel lower within its original recessed 13x13 square.

## WINDOW 2 button

Mouse-down on OK captures the gesture and invalidates only the cached window 2
surface (the existing compositor publishes changed pixel spans). Its border is
sunken and its caption shifts one pixel right and down. While held inside, no
WM_COMMAND is posted. Leaving the visible button viewport permanently cancels
that gesture, restores the normal appearance and prevents activation even when
the pointer comes back before release. A valid release inside restores the
normal appearance and posts exactly one command. A release outside, a hidden or
destroyed owner, or a covered button cancels. Checkbox activation and menu
commands retain their prior behavior.

## Graphical task switching

- Left Alt+Tab opens a centered titleless overlay above the shell. Open live
  windows, including minimized ones, are snapshotted in most-recently-used
  order. Closed slots are excluded; the first forward selection is the next
  live window. A single window remains selected; no windows means no overlay.
- Icons are generated at 32x32 pixels, with an application-dependent icon
  (generic window, Explorer folder, font viewer, settings, console). Labels
  start below each icon and have its exact 32-pixel exclusive clipping width;
  long titles are truncated without ellipsis. A double navy outline marks the
  selected icon.
- Tab-up keeps the overlay open; the next Tab-down changes selection. Holding
  Tab does not repeatedly step, so PS/2 typematic and USB behave alike.
  Shift+Alt+Tab steps backwards, Escape cancels without changing focus.
- Left Alt-up clears the overlay and publishes the original desktop before
  `sh_activate` restores/raises the selected live window. No process or window
  is created. Mouse and application keys are consumed while the overlay is
  visible. Activation is suppressed while an existing mouse capture is active.
- PS/2 already emits release edges; the graphical keyboard consumer intercepts
  Alt+Tab before menu and console dispatch. USB HID now emits Tab-up with the
  Alt flag and left-Alt-up, in that order if both are released in one report.
  Right Alt/AltGr is excluded; plain Tab never cycles graphical windows.
- The console fast-paint path falls back to full composition while the overlay
  is visible so a blink or text update cannot paint over the selection.

## Build and tests

`python build.py --stage 30 --native && python build_iso.py --stage 30`

`python -m unittest -v test_desktop154 test_workbench_menu30 test_resize_cursor test_ui_font30 test_usb_console30 test_compositor test_wdm153 test_window_frame test_boot_video30 test_console_ui30`

The host tests assemble selected routines through the existing GNU x86 bridge;
the new harness uses real window hit-testing, z-order, command queue, rectangle,
line and bevel routines. Publication and font-call boundaries are instrumented.
This is not a guest/QEMU or complete NASM kernel build. Original Arial TTF files
are not included. No performance or visual fidelity claim is made for a real
VESA device without a guest test.
