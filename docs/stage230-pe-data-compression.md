# Stage 230 - PE32 initialized data compression

Base: ReactOS_DE_Stage229.zip. Release: REACTOS DE STAGE 230.

`python build.py --stage 30 --native --pack-pe --pack-kernel=lzma --pack-native=lzma`
now packs initialized `.data` as well as `.text` in PE32 EXEs, DLLs and DRVs.
The existing `--pack-pe` switch and ISO/USB forwarding remain unchanged.
PE compression continues to use KCP2 LZSS, independently of boot compression.
CABINET.DLL remains unpacked to avoid a bootstrap dependency.

## Format and loader order

CP20 version 1 (code-only) remains valid and is still emitted for images
without file-backed `.data`. CP20 version 2 retains the same 48-byte header
and code packet, and appends a 16-byte little-endian descriptor followed by
an independent KCP2 data packet. The descriptor contains original data RVA,
raw byte count, total KCP2 data packet length and HIGHLOW relocation count.
Both original sections have zero raw size after packing; their original RVAs,
permissions and mapped spans are preserved. Other sections are unchanged,
except for the existing PE wrapper and its import table changes.

The automatic PE loader calls ul_pack_info120 after ul_pe_map and before
import resolution or mapping the process. Version 2 restores data directly
into the kernel's mapped image, verifies its FNV-1a checksum, and reapplies
HIGHLOW relocations to the restored bytes once (the first mapping pass had
applied them to zeros). Import resolution then takes place normally. The
original `.text` path still uses CABINET.DLL, scratch pages and the restricted
kernel commit gate; executable pages never become user-writable. Data pages
remain private and writable. No extra scratch allocation for data is needed.

Only file-backed data is compressed. The virtual zero-fill tail is retained
and initialized by the mapper, not stored in a packet. The limits are 192 KiB
of raw code and 320 KiB of raw data per PE image. Unsupported layouts such as
a PE data directory overlapping the packed `.data` are rejected explicitly.
A separate `.rdata` section, resources and other sections are not newly
compressed. Existing PE format limitations continue to apply. CP20 v2 needs
the updated kernel; rebuild the complete system instead of replacing only
individual EXEs on an old installation. PE packing does not reduce runtime
memory requirements and may increase small file sizes due to file alignment
and wrapper overhead.

## Tests performed

- `python -m tools.build_shell54 --pack-pe`: 66 PE files packed; 14 have
  initialized data packets. SHELL32 fallback bundle: 84,588 bytes.
- `python -m unittest test_cabinet120 -v`: 9/9 passed, including every
  published packed PE at preferred and alternate bases where relocatable,
  multi-page initialized data and pointer relocation, zero-fill tail,
  descriptor/checksum corruption, old code-only format, the actual kernel
  loader and gate host harness, simultaneous SHELL32/EDIT/DBASEC, DLL attach
  and detach, and private writable data in two processes.
- `python -m tools.build_boot_userland50 --base 0x11faf0 --shell`: i386
  supervisor linked, 142,580 bytes, using the previous representative
  kernel prefix address. Existing ELF RWX-segment linker warning persists.
- `python build.py --strict-sources --audit-sources`: no manifest errors,
  unregistered sources or missing inventory entries.
- NASM and QEMU unavailable: complete boot image, ISO and guest execution
  have not been verified. Host loader callbacks are not a CPU emulator.
