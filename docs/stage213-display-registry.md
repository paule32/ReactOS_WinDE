# Stage 213 - wide text geometry and persistent display configuration

Based on the complete Stage 212 source tree. Release marker: 213; build parameter remains `--stage 30`.

## Display Settings

The `= -> Display Settings` submenu now offers all seven active entries:

| Registry mode index | Columns | Rows | Geometry |
| --- | ---: | ---: | --- |
| 0 | 80 | 25 | VGA mode 03h geometry, original 16 scanline glyphs |
| 1 | 80 | 50 | VGA, reduced 8 scanline glyphs |
| 2 | 80 | 60 | VBE 108h-equivalent geometry |
| 3 | 132 | 25 | VBE 109h-equivalent geometry |
| 4 | 132 | 43 | VBE 10Ah-equivalent geometry |
| 5 | 132 | 50 | VBE 10Bh-equivalent geometry |
| 6 | 132 | 60 | VBE 10Ch-equivalent geometry |

Wide modes are implemented by direct VGA register programming in protected mode, not by calling VBE BIOS functions. The supervisor permits custom 132-column timing only on the emulated standard VGA PCI device (1234:1111 on bus 0), matching `qemu-system-i386 -vga std`. Real hardware and other virtual adapters are not supported for these timings. The 132x43 mode uses 344 visible scanlines with an 8-scanline font. The text pitch is set to 132 words and restored on exit. Register readback and original font restoration are checked in the simulated VGA test. If a mode is rejected, the shell returns to 80x25 and does not commit the rejected selection. A physical monitor-safe timing is not claimed.

The 23-column `=` menu width from Stage 212 is retained. The shell framebuffer and GUI wire format have a maximum of 7,920 character/attribute cells (15,840 bytes). GUI ABI is 9; rebuild the kernel and all PE32 clients together. The shell, editor, DOS Prompt and Print Manager use current columns and rows, including status bar, mouse, clipping, editor zoom and window position limits. Console output wraps at the current display width minus the two border cells; existing completed lines are not reflowed. The compositor handles legacy 80x25 surfaces by their own stride; these older applications (including DBASEC forms, table and network dialogs) still use that internal geometry and can be displayed on the wider desktop. TVISION.DLL's existing fixed-size exports are unchanged; the shell uses dimension-aware drawing routines outside 80x25. The editor text and local spool data are not replaced during mode switches.

## Registry

The authoritative persisted setting is stored in the dedicated registry sub-hive `C:\WIN32\DISPLAY.R32`, analogous to `PRINT.R32`. `HKCU\SOFTWARE\DisplayMode` (REG_DWORD) in the live CM registry mirrors the selected mode if a CM slot is available. The file consists of two 512-byte records with independent CRC32 checksums and sequence numbers. The supervisor selects the newest valid record; a CRC-invalid latest record falls back to the preceding valid record. Ordinary file writes/deletion/renames to the registry path are blocked. Only the shell process can invoke the private `R54_DISPLAY_GET213`/`R54_DISPLAY_SET213` requests; the menu is the supported configuration interface, not arbitrary edits to the mirrored CM value.

The menu persists a mode only after the hardware-present call succeeds. At SHELL32 initialization the stored mode is loaded and applied before the first desktop frame. No valid saved mode or inaccessible C: means default 80x25. A rejected restored mode falls back to 80x25 without overwriting the registry; a user can then explicitly select 80x25 to replace it. A save error is reported to the user; the session remains in its successfully applied mode. No disk is reformatted and existing printing settings are unchanged. The system starts its BIOS/boot menu in its existing mode; the saved mode takes effect when the dBASE shell starts, not in the boot menu.

## Verification

Linux host tests:

```
python -m unittest test_stage213 test_stage211 test_search140 test_desktop141 test_stage209
```

The new VGA test checks 7x7 transitions for each of 64 font-bank maps (3,136 transition pairs), display dimensions and stride, base register/font restoration, and rejection/fallback. The display registry test exercises the actual supervisor and FAT32 on a RAM disk, all seven modes after a remount, CRC fallback, invalid values and protection. Desktop integration tests exercise boot restore, save only after successful present, failed save and rejected mode, and open editors across wide-mode changes. Print Manager tests include the 132-column drag boundary. All eleven listed unittest cases passed. The complete PE32 applications were built (resumed after an initial time limit), and the i386 shell supervisor linked successfully; the existing RWX segment warning remains. NASM and QEMU were unavailable, so ISO assembly/boot and actual visible VGA output have not been verified. This is a source release, not a prebuilt ISO.

Build locally:

```
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Use QEMU standard VGA for testing. A writable FAT32 C: is necessary to retain the selected mode across reboots. Do not format an existing data disk to fix a registry save error.
