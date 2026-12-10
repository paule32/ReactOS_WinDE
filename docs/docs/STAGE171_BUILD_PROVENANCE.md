# Stage 171 - Build release marker and stale Python bytecode

Basis: complete Stage 170 source archive. No network or UI feature changes.

Reported symptom: `BOOT IMAGE VERIFIED: Stage 168` followed by
`Stage 30 image lacks a valid packed kernel: missing current kernel release marker`.
The Stage 170 archive itself contains matching Stage 170 constants. Python's
normal timestamp/size bytecode validation can accept cached Stage 168 modules
when source-only ZIP upgrades keep those metadata values unchanged. The new
host regression reproduces that mechanism; the original Windows cache was
not available for inspection, so the exact cause on that machine is unconfirmed.

- `build.py`, `build_iso.py`: before any project imports, script entry points
  use a private empty bytecode-cache prefix and disable bytecode writes. The
  environment is inherited by Python subprocesses. Existing caches are untouched.
- `tools/build_stamp160.py`: read the release from `src/kernel/kernel.asm`.
  Verify the complete newline/NUL-terminated marker; reject missing, wrong,
  or duplicate markers with expected and found values.
- `build.py`: validate the expanded kernel before packing and sealing the image.
- `build_iso.py`: keep validation after decompression, source/image SHA-256
  checks and transactional publication. Both scripts expose `--version`.
- Stage 170 IPCONFIG PE32 separation is unchanged.

Build from a fresh extraction or overlay the complete source tree:

```
python build.py --version
python build_iso.py --version
python build.py --stage 30 --native
python build_iso.py --stage 30
```

Both version commands must print `Stage 171`. Stage 30 is still the build selector.

Host tests: `python -m unittest -v test_build171 test_build160_fix1 test_build160_fix2`:
15 passed, 1 failed, 2 skipped. The older `test_window2_controls_on_packed_surface`
also fails on the unmodified Stage 170 baseline (host case 161). Two tests require
built supervisor/PE artifacts. NASM, QEMU and xorriso are unavailable here, so no
full boot image, ISO, or QEMU guest test was performed. Existing source files are
preserved, and the previous ISO is not overwritten by a failed validation.
