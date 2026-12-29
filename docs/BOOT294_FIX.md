# Project 294 - Boot memory layout hotfix

Basis: ReactOS_DE_Stage254_Project294_Source.zip. No changes to the MDI delta protocol, GMP, RDP or disk cache.

The reported Stage 30 build has 176480 bytes remaining for a 180517-byte ring-3 supervisor module; the uncompressed 320 KiB kernel region is exceeded by 4037 bytes. The measured NASM prefix is 151200 bytes, so the combined image requires 331717 bytes before padding.

## Layout

- Kernel physical base: 0x100000 (unchanged).
- Kernel output reservation: 448 KiB (458752 bytes), exclusive end 0x170000.
- Remaining space with the reported prefix/module sizes: 127035 bytes.
- Gap before RTL8139 DMA at 0x180000: 64 KiB.
- BIOS compressed kernel staging: 0x10000-0x40000, 192 KiB (384 sectors), unchanged.
- FAT LBA 401, native LBA 465, native load/BSS and PMM reservations unchanged.

The host layout, NASM include, Python packer and bounded boot codec output limit have been synchronized. Bootloader code already consumes the shared KERNEL_BYTES constant. Legacy stages 2-29 remain unchanged. The separate PE/CABINET packer limit is not changed. The 192 KiB compressed slot is still enforced, and the boot checksum remains mandatory.

## Build

```sh
python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16
```

## Tests

```sh
python -m unittest tests.test_boot_layout tests.test_pack_kernel tests.test_stage223 tests.test_stage224 tests.test_stage220 tests.test_build160_fix2 tests.test_project294 -v
```

31 tests run: 25 passed, 6 skipped (NASM, native i386 execution and missing full build fixtures / older host relocation harness). The real C decoder and all four compression algorithms were tested with 448 KiB payloads, and the boot progress harness was updated to cover the larger kernel. The reported overflow was reproduced arithmetically with a synthetic payload; the actual compressed complete kernel was not built here. No NASM or QEMU is available in this environment. Full ISO rebuild and guest boot are not verified.
