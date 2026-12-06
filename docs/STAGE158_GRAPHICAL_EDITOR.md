# Stage 158: graphical editor and controls

Basis: Stage 157 Fix 1 (the early compositor guard is retained).

- Start menu uses the 13-pixel cached title face rather than the 12-pixel menu face when the TrueType cache is available; bitmap fallback is unchanged.
- Main menu captions move 2 pixels right; the 38-pixel tab width is retained. Popup menus use a 24-pixel gutter (16-pixel icons plus padding); shortcuts share a column measured from the longest caption plus 8 pixels. The separator is not selectable.
- WINDOW 2 adds a status bar, panel, group box, two exclusive radio buttons, a dropdown combo box and three independently selectable checklist entries. These are native desktop widgets, not yet generic USER32 classes.
- Programs > Text Editor creates an independent native document in each additional desktop slot. File menu: New, Open (Ctrl+O), Save (Ctrl+S), Save As ..., separator, Close (Alt+F4). The editor owns a 4096-byte buffer (4095 text bytes plus NUL). Keyboard editing includes insertion, deletion, backspace, navigation and fixed-cell wrapping. Edit/Options menu entries are placeholders; the available font is chosen at startup.
- The Open/Save dialogs have paged directory and file lists, Up, a name field and Open/Save/Cancel buttons. The current native FAT32 volume (C:) is used with 8.3 file names. New, Open and Close prompt Yes/No/Cancel on dirty documents. Save As asks before overwriting. Save skips an unchanged named document; failed I/O leaves the in-memory document and dirty flag intact and reports WARNING in the status bar. Disk updates are not transactional: a failed write to an existing file can leave partial contents. No claim of atomic replacement is made.
- Install a licensed Consolas or Courier New TTF in data/fonts (consolas.ttf, consola.ttf, Courier New.ttf or cour.ttf). A dedicated 13-pixel raster cache is loaded from the ISO; cells are 8x16. Bitmap fallback is retained. No proprietary font file is bundled. Full Unicode, long FAT names, CD-ROM documents, clipboard/undo, and mouse positioning of the insertion cursor are not implemented. The dialogs are modal client-area views rather than independently allocated top-level windows.

## Build and tests

```
python build.py --stage 30 --native && python build_iso.py --stage 30
python -m unittest -v test_editor158.GraphicalEditor158 test_desktop158 test_desktop157 test_desktop156 test_desktop155 test_desktop154 test_window_frame test_resize_cursor
```

29 selected host tests pass (9 FAT32/editor fixture tests, 19 previous desktop tests, 1 new real-instruction host menu/control test). Native module built with GCC -Werror: code 74,428/196,608 bytes; BSS 178,820/196,608 bytes. PE32 shell applications and separate freestanding supervisor build succeeded (supervisor 92,290 bytes). The host harness compiles the new editor assembly with a mocked native boundary; it is not a full guest execution. Full NASM kernel assembly, ISO generation and QEMU boot were unavailable. No claim of a successful combined kernel image or guest run.
