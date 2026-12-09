# Stage 184 – Interactive Commodore 64 boot screen

Based on Stage 183.

## Added
- Native interactive C64 start screen shortly after boot.
- 40x25 text grid with per-cell character and color storage.
- Blinking block cursor.
- USB/PS2 keyboard input routed to the C64 screen.
- Cursor-key navigation across the 40x25 grid.
- Character entry, backspace/delete and newline handling.
- Persistent retro surface for BOOT_TARGET_C64 instead of one-shot blit.

## Notes
- The startup text is initialized to the familiar BASIC V2 screen.
- The implementation keeps the Amiga Workbench and desktop paths unchanged.
- Mouse input remains disabled for the C64 screen by design.
