# Stage 119: Native memory layout

Basis: ReactOS_WinDE_stage117.zip. A complete Stage 118 source archive was not available. The separate source patch can be applied to a local Stage 118 tree after a successful `git apply --check`; it must not be used to replace that tree wholesale with the Stage 117-derived ZIP. No file-locking implementation from Stage 118 has been reconstructed or claimed.

## Physical memory (end addresses exclusive)

| Range | Purpose |
|---|---|
| 0x10000..0x40000 | Packed kernel staging before Protected Mode |
| 0x40000..0x70000 | Native image staging, 192 KiB |
| 0x70000..0x78000 | FAT12 staging (boot only), later native stack |
| 0x78000..0x98000 | Mutually exclusive shell/retro assets |
| 0x100000..0x130000 | Existing relocated NASM kernel and embedded supervisor |
| 0x180000..0x190000 | Legacy RTL8139 DMA reserve |
| 0x190000..0x194000 | UHCI DMA reserve |
| 0x1a0000..0x1d0000 | Native executable image, 192 KiB |
| 0x1d0000..0x200000 | Native BSS, 192 KiB |
| >=0x200000 | Existing PMM-managed pages |

Before protected mode the BIOS reads the native disk slot one sector at a time, recalculating ES from LBA and setting BX to zero. The FAT12 staging range is now above the native staging slot. After validating the E820 range 1 MiB..2 MiB (for native Stage 30), A20, and unpacking the kernel, the loader validates the RDN4 and NL19 metadata, clears the high native reservation, copies the actual initialized image and clears the staging slot. The existing PMM reserves all pages below 2 MiB and rejects freeing them; no new allocator policy is needed. The native stack is unchanged and reused only after FAT12 relocation. The dispatch table offsets remain unchanged; metadata is appended at offset 0xc0, with actual image size and BSS start/end supplied by linker symbols. The code and BSS each have a separate checked maximum. Stages 28/29 retain the original linker script and 64 KiB slot.

Stage 30 disk LBAs: FAT12 401, native 465..848, Amiga PNG 849, C64 ROM 1105, shell bundle 1114. Rebuild all boot artifacts; old and new boot images must not be mixed. `build_iso.py` rejects stale native metadata. There is no change to the user's attached FAT32 disk image format.

`native_layout119.py` is the canonical native layout definition. Generated NASM/C constants and the stage 30 linker script are checked on each native build. To regenerate after an intentional layout change: `python native_layout119.py --generate`. The native build writes `dist/native/rede-native.map` and prints actual image/BSS usage and remaining space.

## Build and verification

From the project directory:

```
python native_layout119.py
python build.py --stage 30 --native
python build_iso.py --stage 30
```

For an existing Stage 118 worktree, save or commit local changes first, then use the patch from the same directory:

```
git apply --check /path/to/ReactOS_WinDE_stage119_layout.patch
git apply /path/to/ReactOS_WinDE_stage119_layout.patch
```

If the check fails, do not force or overwrite the local sources; resolve the overlapping hunks manually. The patch was checked against Stage 117, not against the unavailable Stage 118 worktree.

The native bridge emits `NATIVE119 RELOCATED` to the existing debug log after validating the relocated API. First boot with a copy of the FAT32 disk image, verify `dir`, `diskinfo /dma`, `ipconfig /all`, and FTP foreground/background operation. This is a new memory layout, not a new disk format; do not format C: to test it.

Host tests include the actual relocation and E820 instruction subset translated for GNU assembler on x86-64, all 384 sector addresses, metadata errors, real ELF linker overflow checks, and existing native/retro/network/storage/FTP tests. They do not execute real BIOS INT 13h, NASM full boot images, or QEMU. NASM, QEMU, and xorriso were unavailable. The 192 KiB code and BSS limits remain intentional; the layout is not yet a fully dynamically allocated native loader.
