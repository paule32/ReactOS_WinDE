# Stage 160 Fix 2 - Kernel budget and network PING.EXE

Basis: Stage 160 Fix 1. No source files removed. The reported failure was
`Ring-3 module needs 96409 bytes; only 88768 remain`. The preceding NASM
kernel therefore occupied 107840 bytes; the combined image needed 204249
bytes (7641 above the old 192 KiB execution limit).

Stage 30 now separates its 192 KiB compressed BIOS disk/staging slot from
its 256 KiB decompressed kernel execution range. The disk LBA positions
remain unchanged (kernel 17, FAT12 401, native 465). The compressed staging
range is 0x10000..0x40000, the execution range 0x100000..0x140000 (exclusive
ends). The DMA area starts at 0x180000. The loader checks both packed and
unpacked lengths, and verifies the checksum. Python packaging also checks
both lengths and the unpacked content. A packed image over 192 KiB still
fails explicitly; the floppy geometry is not silently enlarged.

The normal ISO stores the existing independent Ring-3 PING.EXE at
`/WIN32/APPS/NET/PING.EXE`. KERNEL32.DLL and WS2_32.DLL are still resolved
from /DBASE. The kernel starts PING using the verified network PE32 loader,
with an independent process and address space. GUI CMD passes the arguments
to the supervisor after returning from its own Ring-3 event; results are
sent back to the console and cancellation stops/reaps the network process.
Examples: `PING -n 2 127.0.0.1`, `PING.EXE 127.0.0.1`, and
`D:\WIN32\APPS\NET\PING.EXE 127.0.0.1` in the GUI DOS Prompt. The existing
text-mode PING dispatch also uses the new ISO location. No unsolicited
network ping is started at boot. The legacy native recovery PING build and
installation remain available separately. No other network app is moved.

Build: `python build.py --stage 30 --native && python build_iso.py --stage 30`.
Or `python build_iso.py --stage 30 --rebuild --output dist/reactos-de-stage160-fix2.iso`.
Use the selected new ISO in QEMU; expected kernel marker is
`REACTOS DE STAGE 160 FIX 2`. The Fix 1 build provenance checks are retained.

## Verification

- PE32 application build completed, including PING.EXE (5632 bytes).
- During development the actual freestanding supervisor linked at 0x11a540
  with size 100302 bytes, fitting within the expanded 256 KiB budget.
  The final combined build repeat completed its PE32 phase but was stopped
  by the tool time limit before supervisor/native completion.
- `python -m unittest -v test_build160_fix2 test_boot_layout test_pack_kernel test_build160_fix1 test_stage160.Launch160`:
  31 tests, 29 passed, 2 skipped (NASM availability and legacy relocation harness).
- New tests check the physical ranges, packing/decoding, ISO resource paths,
  CMD command/output/cancellation model, and actual ISO reader/PE loader
  using a synthetic ISO with the real compiled PING and DLLs. A tampered
  executable is rejected. The tested compression input contains the actual
  supervisor but a zero prefix in place of unavailable NASM kernel bytes.
- NASM, xorriso and QEMU are unavailable in the test environment. No complete
  boot image/ISO or actual guest ICMP transaction was verified. The exact
  final compressed kernel size and successful guest boot must be checked
  on the development machine. No GitHub changes were made.
