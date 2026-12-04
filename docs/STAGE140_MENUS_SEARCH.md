# Stage 140

Based on Stage 139 buildfix. Main external GUI shell: DOS-Prompt moved to the '=' menu below Network; CONSOLE.EXE runs in its own GUI process. File/New has Table Designer (TBLDSG.EXE) and Program (existing text editor). Edit/Search follows a separator below Select All.

Search is modeless and bound to the selected editor instance. Text search is literal, case-sensitive, wraps once, and selects the match. DBF search selects a field, skips deleted records and scans 32 records per callback, with cancellation. It searches raw field contents, not external memo text. Navigation uses the existing record-save/load behavior. Missing text and errors use a movable modal yellow-on-red message with OK. Search input is limited to 127 bytes. GUI ABI 2 adds field enumeration, search, continuation, cancellation and console state. Rebuild kernel and all GUI programs together. The recovery text module retains its existing interface.

Console synchronizes the working directory with the shell. Format is guarded against open DBF/designer windows and active FTP. C64 font data and source migration tool remain included.

## Verification
- test_search140: one integration test group passed (real shell and child code, FAT32 RAM disk, simulated GUI transport).
- test_network_ui121, test_ftpui123, test_open130, test_open36, test_network127: 17 tests passed.
- Normal and packed PE32 shell builds passed; native Clang/LLD build passed (72912 bytes, BSS 120336 bytes).
- Final supervisor build reached execution time limit; no final full ISO or QEMU test. NASM and xorriso unavailable.
