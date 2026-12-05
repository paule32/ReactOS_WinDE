# Stage 153: graphical console wheel, Arial UI and isolated desktop policy

Basis: Stage 152 source archive. The graphical Windows desktop receives the signed
wheel byte of the common PS/2 / USB HID event protocol. Three lines per notch;
positive values scroll towards older text. Only the topmost visible console
client under the pointer consumes the event. Mouse captures, other windows,
menus and the taskbar are not affected. The Stage 152 incremental text-cell
paint path remains in use for the focused console. The unfocused console may
need a full composition to respect overlaps. PS/2 falls back to three-byte
packets when the wheel protocol is unsupported.

## WDM.DLL, USER32.DLL and WDMHOST.EXE

`tools/build_shell54.py` builds the new PE32 images; `net_manifest70` includes
them in the SHA-256-bound ISO image list (`/DBASE`). The desktop-specific
startup path in the supervisor tries to load WDMHOST.EXE from ATAPI/AHCI ISO.
The host has its own user page directory, stack and PE import chain:

```
WDMHOST.EXE -> USER32.DLL -> WDM.DLL -> KERNEL32.DLL
                                      -> private INT 80h version handshake
```

Kernel-to-host calls use a 68-byte value-only wire record. WDM implements
wheel scaling, caption/resize hit tests, maximize/restore geometry, movement
with the Stage 152 eight-pixel threshold, resizing and focus cycling.
The kernel validates replies before applying them. The compositor, graphical
window records, actual z-order, painting, input drivers and existing built-in
programs remain in the kernel. Creation/destruction, other menu/input actions,
application-owned windows and a general Win32 USER32 ABI are not migrated yet.
The isolated host is trusted and cooperatively dispatched; this is not yet a
preemptive desktop server or an API for arbitrary applications. The bootloader
is unchanged; a reduction in kernel image size is not yet achieved because
the legacy path is deliberately retained. An address-space switch can add
latency; a real guest performance comparison is still required.

Debug messages: `WDM153 RING3 READY`, or `WDM153 ISO HOST UNAVAILABLE - KERNEL FALLBACK`
/ `WDM153 HOST FAILED - KERNEL FALLBACK`. The normal BIOS image retains its
existing fallback behavior without the new external files. Stage 153's WDM
name means project-specific Windows Desktop Manager, not the Windows Driver
Model. Existing text-mode TVISION and SHELL32 behavior are not replaced.

## Fonts and menus

The existing native Arial atlas is reused; title bars and task buttons use the
bold style, application menu headings/rows and dialog captions use the regular
style. Start menu rows now have flat grey backgrounds and a navy/white hover
selection instead of individual raised buttons. Application popups draw
separate accelerator labels and embossed disabled text. Dialog button text is
centered by glyph advances. The console keeps fixed-width text cells; icons,
caption symbols and unsupported TrueType glyphs use the existing raster font.

Arial is not distributed in this source archive. If licensed font files are
available locally, stop QEMU and back up the FAT32 image before importing:

```sh
python tools/import_file.py reactos-de-hdd.img /c/Windows/Fonts/arial.ttf --name ARIAL.TTF
python tools/import_file.py reactos-de-hdd.img /c/Windows/Fonts/arialbd.ttf --name ARIALBD.TTF
```

Use the actual disk image path. Do not import duplicates. The font cache is
initialized at the next graphical boot. Debug output from the existing loader:
`UI ARIAL REGULAR AND BOLD READY`, `UI ARIAL READY (SYNTHETIC BOLD)` or
`UI ARIAL UNAVAILABLE - BITMAP FALLBACK`. The atlas is limited to ASCII;
unsupported glyphs fall back to bitmap and are no longer silently dropped.

## Build and verification

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
python tools/build_shell54.py
python -m unittest -v test_wdm153 test_ui_font30 test_workbench_menu30 test_resize_cursor test_compositor test_console_ui30 test_usb_console30 test_shell54 test_iso55
```

PE32 build succeeded; WDM.DLL 4096 bytes, USER32.DLL and WDMHOST.EXE 2560 bytes
each. The freestanding i386 supervisor linked at the test address 0x111180
(90914 bytes; existing RWX ELF segment warning). 45 selected tests ran, 44
passed and one actual xorriso ISO test was skipped. The real PE loader host
harness resolves all four PE images and validates code/stack page permissions;
the policy C harness runs the entry/USER32/WDM chain with a stub syscall. The
wheel dispatch executes translated assembly with mock window records. A stale
SHELL32 test was updated to check TEditorInsert in EDIT.EXE instead; it was
already absent from the Stage 152 shell binary. Full NASM/ISO/QEMU guest build,
actual ring-3 dispatch and visual/performance verification are not confirmed
because the necessary tools are unavailable here. GitHub is not modified.
