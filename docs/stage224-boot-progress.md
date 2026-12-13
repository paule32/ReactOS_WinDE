# Stage 224 - Continuous boot decompression progress

Basis: ReactOS_DE_Stage223.zip. Internal release: REACTOS DE STAGE 224.
Build target remains stage 30.

## Build

```sh
python build.py --stage 30 --native --pack-pe --pack-kernel=auto --pack-native=auto
python build_iso.py --stage 30
```

All Stage 223 method choices remain available. No additional CLI flag or
Python dependency is needed. The standard legacy LZSS kernel with raw native
module keeps its existing continuous progress routine. If the extension is
selected, all four codecs use the new reporting path.

## Data and rendering

The freestanding decoder now receives a fifth cdecl argument: a nullable
`void (*notify)(uint32_t done)` callback. It reports 0 on entry into a
validated packet and reports the number of already written output bytes
at 1024-byte boundaries in literals, stored DEFLATE blocks and match copies.
This includes very long LZ4 matches. It reports the exact full length only
after the stream and FNV-1a checksum pass validation. A failed checksum or
truncated/corrupted input cannot emit that final successful notification.
No timer or artificial delay is used. The boot-only decoder is non-reentrant;
its callback state is initialized for each image, independently of prior BSS
contents. The loader callback preserves the cdecl callee-saved registers.

The loader uses the sum of the kernel's 327680 output bytes and, if packed,
the native module's 196608 output bytes as the denominator (524288 bytes).
The second decode starts at the kernel-size offset, without resetting the
bar. A raw native module is not included in the denominator. The callback
is capped at 99% until both relocation calls have succeeded, including
native RDN4/NL19 metadata validation. The final loader update displays 100%.
For both images compressed, completing the kernel therefore shows 62%, and
the native decode advances the bar to completion. The previous legacy
LZSS-only path remains unchanged (100% after kernel checksum verification).

Text mode: 50-character bar, bright green completed cells and dim remaining
cells, fixed-width decimal percentage and existing Load System caption.
Graphics mode: 400-pixel green bar in the native 800x600 RGB565 framebuffer,
using the BIOS pitch. Border/background drawn once; further changes paint
only the newly completed horizontal region. No numeric overlay is added to
the compact graphical extension path. The bootloader redraws only when the
integer percentage changes. This measures decompressed bytes, not compressed
disk-read progress, elapsed time or the speed of checksum calculation.

The extension header magic is changed from B223 to B224 to reject a stale
four-argument decoder. KCP2/KCD3/KCL3/KCM3 data formats, 16-byte header size,
8-KiB bootstrap/extension slots, LBAs and all kernel memory ranges stay fixed.
The extension's entry address remains 0xA010. A full rebuild is required.

## Verification

```
python -m unittest test_stage224 test_stage223 test_pack_kernel test_boot_layout test_native_layout119 -v
```

25 tests: 21 passed, 4 skipped. New tests exercise 18 valid output streams
and the same streams with invalid checksums; they inspect written prefixes
and unwritten suffixes at callback time, including long LZ4 matches and all
DEFLATE block types. The bar test runs the actual extracted NASM instructions
translated to GNU Intel syntax on x86-64, testing both text/graphics and
raw/packed native cases, all percentage steps and framebuffer pitch padding.
The new freestanding i386 decoder links successfully: 4970 bytes of code,
3206 bytes free after the 16-byte header in its 8192-byte slot. No undefined
OS imports. The old native layout instruction tests also pass.

Skipped: actual linked i386 execution (host lacks i386 execution support),
two NASM-dependent tests (NASM unavailable), and the existing relocation
harness not adapted to the packed-kernel boot UI. No actual QEMU execution,
complete NASM bootstrap size verification or ISO build was performed.
The translated instructions are not a BIOS/emulator substitute. The bar
may advance very rapidly on fast systems because no delay is introduced.
