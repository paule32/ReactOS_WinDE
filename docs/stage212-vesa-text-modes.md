# Stage 212 - expanded dBASE Display Settings

Based on the complete Stage 211 archive. The main `=` menu has grown by
exactly three character columns (20 -> 23); its submenu origin, mouse hit
rectangle, borders and arrow position follow the same width calculation.

The selectable modes are 80 x 25, 80 x 50 and 80 x 60. The last has the
geometry of the historical VBE mode 108h, implemented directly with 480-line
VGA CRTC timing and the existing 8-scanline font. No VBE BIOS call is made
in protected mode. Original vertical timing, sync polarity, glyphs and
font-bank selection are restored when returning to the earlier modes.
If the 400-line source geometry or register readback is unsuitable, the
shell returns to its 25-row desktop. Mode selection is session-only.

VBE also defined 109h (132 x 25), 10Ah (132 x 43), 10Bh (132 x 50), and
10Ch (132 x 60). These entries are shown as disabled `(n/a)` menu items,
not as implemented modes. They cannot be selected by mouse or keyboard.
VBE 2.0 and newer do not require these legacy modes; supporting 132 columns
needs a verified video backend and a width-independent text compositor,
window geometry, mouse handling and GUI wire format. Do not infer firmware
support from the historical numbers. 120 x 50 is not a standard VBE text
mode. The current backend continues to use 80 columns throughout.

The wire format now supports 4800 cells and uses GUI ABI 8. The kernel
validates the new 60-row presentation request, including the caret bounds
and caller. EDIT, CONSOLE and PRINTSET receive the current row count;
other legacy children retain their 25-row surfaces. The complete PE suite
and kernel must be rebuilt together. No changes to the host print server
or printing registry file format are needed.

References:
- VBE Core Functions 3.0, historical mode numbers, page 19:
  https://pdos.csail.mit.edu/6.1810/2005/readings/hardware/vbe3.pdf
- Linux VGA mode geometry and 480-scanline implementation:
  https://github.com/torvalds/linux/blob/master/arch/x86/boot/video-vga.c

Verification: six host tests passed (`python -m unittest test_stage211
 test_search140 test_desktop141 test_stage209.Stage209.test_both_managers
 test_stage207.Stage207.test_editor_print`, on one line). These cover the
64 VGA font-bank combinations, 25/50/60 transitions, original timing
restoration, rejection of an unsuitable adapter, menu width and disabled
entries, editor preservation, Print Manager movement and prior print paths.
The complete PE32 build and native i386 build passed. Native image 122092
of 196608 bytes; BSS 241084 of 262144 bytes. Existing RWX warning remains.
NASM and QEMU are unavailable in the test environment: complete ISO boot
and actual 480-line video output are not verified.
