# Stage 185 - C64 screen editor and BASIC interpreter

Base: ReactOS_WinDE_stage184_source.zip. Release marker corrected from 183 to 185.

## Screen editor

The 40x25 display uses the bundled character ROM, 1000 screen-code bytes and 1000 color bytes. The two 256-glyph banks, reverse-video bit and 16-color palette are used. The logical-line table permits two physical rows (80 columns); extending a row inserts a continuation and scrolls the screen when necessary. Cursor movement, editing, scroll and insertion shift both characters and colors. Enter reads the actual logical line from screen RAM. The startup banner is a visual compatibility banner, not a measured BASIC heap size.

Only dirty cells (including old and new cursor positions) are rasterized and copied from the existing backbuffer. A palette/background or character-bank change invalidates the appropriate region. Scrolling redraws the text grid, not the border. No allocation per keystroke or blink. Idle dispatch now reaches the C64 target, including the 100 Hz timer. A phase accumulator models the original 20 jiffies at 60 Hz (333.3 ms per transition), rather than using the VIC refresh rate as the CIA timer rate.

Keyboard: arrow keys, Home, Insert, Backspace, Delete, Enter; USB Shift+Home or F10 clears the screen. F9 toggles character banks. Ctrl+1 through Ctrl+8 select colors 0-7; Ctrl+F1 through Ctrl+F8 select 8-15; Ctrl+9/0 toggles reverse on/off. ESC or Ctrl+C stops a running BASIC program. The existing German USB HID mapping is retained. PETSCII control codes are also accessible through PRINT CHR$(n), including colors, cursor movement, home/clear, reverse, insert/delete and charset selection. Quote-mode entry of control characters is not implemented. Unsupported host glyphs are not a complete C64 keyboard matrix emulation.

## BASIC

Native C interpreter, not an execution of Commodore BASIC/KERNAL ROM or a full 6510 emulator. 128 sorted source lines, line numbers 0..63999, 80 screen characters per logical input line, 32-bit signed integer expressions, two-character numeric variable significance. Direct statements, numbered line insertion/replacement/deletion, LIST (optional range), RUN (optional starting line), NEW, CLR, REM, PRINT and ?, LET/assignment, GOTO, IF THEN, FOR TO STEP NEXT, GOSUB RETURN, END, STOP, POKE, PEEK, CHR$ in PRINT, colon-separated statements. FOR/GOSUB nesting bounded to 16. Strings are literal PRINT items; no string variables or floating point. Spacing between variable names and following keywords may be required. No INPUT/GET, disk operations, SYS, tokenized PRG format, full 64 KiB address space, VIC-II/SID/CIA or cycle-accurate CPU emulation. Syntax and runtime errors are reported in the screen. Programs run at most eight statements per idle tick, and can be interrupted.

PEEK/POKE implement virtual screen RAM 1024..2023, color RAM 55296..56295, border 53280, background 53281 and current color 646. They do not access arbitrary host physical memory. The screen retains its native renderer and interpreter, and not a separate PE32 program.

## Tests

`python -m unittest -v test_c64185 test_retro30 test_retro_pm32 test_amiga182 test_amiga183` (32 passed). The former ROM glyph-grid pixel test now checks the interactive boot image against independent ROM glyph expectations and the current four-argument ABI. `python tools/build_native.py --cc clang --stage 30` passed with a pre-existing RWX linker warning. Native image 95004/196608 bytes; BSS 178456/262144 bytes. `python build.py --version` and `python build_iso.py --version` report Stage 185. NASM, QEMU and xorriso unavailable; no full boot/ISO test.

References for technical behavior: https://www.c64-wiki.de/wiki/Bildschirmeditor ; https://www.c64-wiki.de/wiki/Jiffy-Clock ; https://dusted.dk/pages/c64/C64-programming/files/c64ref/c64mem/ ; https://github.com/rhmoller/commodore64/blob/master/docs/appendix-g-petscii.md .
