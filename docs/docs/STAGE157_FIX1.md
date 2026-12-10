# Stage 157 Fix 1 - Startmenu page fault before compositor initialization

Reported guest log: `STOP: VECTOR=0x0000000E ERROR=0x00000000 EIP=0x001128F0 CR2=0x54079180` immediately after `DIALOG SELFTEST OK`.

`sh_selftest` runs before `gfx_init` and `comp_init` in `src/kernel/kernel.asm`. A synthetic click opens Start and calls `sm_cache_capture157` with `comp_dirty=0`. Its first read is `COMP_DESK + SM155_Y*1600 = 0x54000000 + (566-256)*1600 = 0x54079180`. The compositor pages are not yet mapped. This matches the reported fault exactly; the guest EIP has not been disassembled because the failing binary/listing is unavailable.

Fix: `sm_safe157` now requires `comp_ready=1` and `gfx_active=1` before accepting a cache capture or fast repaint request. `sm_fast_paint157` independently rejects a premature call, invalidates the snapshot and requests a later full redraw without touching either surface. No new memory allocations or changes to the boot ordering. The Stage 157 performance paths and ISO font/icon resources are preserved.

Regression: `test_desktop157.Desktop157Instructions.test_boot_menu_before_compositor_mapping` protects the first source page with Linux mprotect(PROT_NONE), opens the Start menu before compositor readiness, and tests both the stale-cache guard and re-enabling the fast path after initialization. The original Stage 157 implementation fails this test with SIGSEGV (-11); Fix 1 passes. The existing twelve targeted modules ran 54 tests, 52 passed, 2 skipped, no failures.

Build on the development host:

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
```

Full NASM kernel assembly, ISO creation and QEMU guest boot remain unverified in this environment (tools unavailable). No GitHub changes.
