# Stage 141: cooperative desktop

CONSOLE.EXE and EDIT.EXE are separate Ring-3 GUI applications, with independent process state per instance. The existing GUI compositor supports up to ten total external windows. GUI ABI 3 transfers clipboard and editor state by value. Shell and all applications must be rebuilt together.

Console: title and close box, move with two columns/one row visible, resize bottom-right, horizontal and vertical scrollbars, wheel. EXIT and close stop the owned foreground command. Background FTP is deliberately system-wide, not a console child. Shared ping/DNS operations are serialized; simultaneous requests may report busy. This is cooperative multitasking, not a preemptive scheduler; blocking synchronous operations can still delay other windows.

EDIT.EXE retains text editing, selection, clipboard, search and file loading; new programs and PRG files use the byte lexer. Comments are gray, CLASS/OF/ENDCLASS white, PROCEDURE/FUNCTION/RETURN VGA index 6 (brown/orange approximation). Line comment markers inside line comments remain comments; block comments end at the first closing delimiter, without nesting. Quoted strings protect comment markers. Existing editor document limit is 8192 bytes. No new disk-save functionality. Legacy recovery retains its original editor renderer.

Validation: test_desktop141.py (separate child translation units and simulated GUI transport/foreground command service), test_search140.py, test_network127.py, test_ftp122.py passed. Normal and packed PE32 builds succeeded. Ring-3 boot module built with Clang/LLD, 82431 bytes at 0x111300. No full ISO/QEMU runtime validation; NASM, QEMU and xorriso unavailable. Host tests do not establish hardware or actual process isolation at runtime.
