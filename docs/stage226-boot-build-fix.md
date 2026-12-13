# Stage 226 - Bootloader build correction

Based on Stage 225; supersedes the boot-loader changes documented for Stage 225.

- The percentage formatter and both rendering routines are outside the PACK223 conditional. Both decoder paths use the same fixed-width ` 54 %  Loading ...` label, centered below the progress bar. At zero percent the label is already visible. Graphics updates only the new green columns and the label rectangle; text updates the bar and label cells.
- Restores loading of the SHELL32 fallback bundle before entering the text environment. The loader accepts SH54 entry counts 3 and 4 (CABINET.DLL for packed PE). Validates the minimum header size (84 or 108 bytes) and the existing 128 KiB upper bound; full entry and checksum validation remains in the kernel. This addresses the specific count mismatch with --pack-pe; other read/memory failures remain errors.
- Release marker: REACTOS DE STAGE 226. No disk layout, codec ABI or registry changes.

Tests: `python -m unittest test_stage223 test_stage224 test_stage226 test_pack_kernel test_boot_layout -v` completed 24 tests, 19 passed, 5 skipped. Host tests executed the translated progress-bar and bundle header instructions, including both decoding paths, both video modes, all percentages, and the reported 84076-byte bundle. The freestanding decoder build and host roundtrips passed. NASM is not installed here, so complete NASM assembly, ISO generation and QEMU boot remain unverified. The new NASM test is available for a machine with NASM installed.
