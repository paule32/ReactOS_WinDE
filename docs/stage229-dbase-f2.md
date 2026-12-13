# Stage 229 - dBASE F2 loader resources and diagnostics

Base: ReactOS_DE_Stage228.zip. Release: REACTOS DE STAGE 229.

The Stage 228 screenshot reports the generic GUI-start failure before executing
an editor program. That message alone does not distinguish an exhausted loader
arena, an ISO/hash error, an import error, or a child RPC failure. No guest log
or QEMU reproducer was available here. The following resource limitation and
lack of specific diagnostics were addressed, without treating the exact guest
failure as proven.

* A real packed DBASEC.EXE built here is 56,320 bytes on disk but its PE
  SizeOfImage is 3,125,248 bytes (plain image 3,018,752 bytes). Its separate
  interpreter stack is 2 MiB. The root loader temporarily needs a contiguous
  supervisor allocation for the whole mapped PE; other supervisor state,
  persistent DLL images and fragmentation reduce the previous 4 MiB arena's
  usable space.
* The supervisor arena now reserves 16 MiB at 0x58000000..0x58ffffff, separate
  from the existing AHCI/USB/HDA mappings. All four supervisor-only PDEs are
  installed before any process CR3 is cloned. Physical pages are committed on
  demand, zeroed, and released when the free tail is trimmed. The small probe
  arena still uses 512 KiB. The DMA auditor and KMOD protection paths cover
  all arena page tables. The boot disk layout, PE format and GUI wire size
  are unchanged.
* F2 has a dedicated modal with the failure stage/reason: source, process
  slots, PE validation, allocation, imports, mapping, interpreter stack,
  entry call or invalid GUI reply. GUI_FAILED.field carries a reason without
  changing GUI ABI 9. Normal dBASE parser errors remain in the interpreter log.
* A simulated DBASEC launch allocation failure leaves the editor and its
  unsaved source available; retry after dismissing the modal is tested.

## Verification

- test_vmm178: multi-PDE growth, zeroing, rollback, trim, stable cloned PDEs,
  full allocation limit and teardown.
- test_storage115.Storage115.test_dma_audit: DMA overlap in the fourth PDE.
- test_cabinet120.Cabinet120.test_actual_kernel_loader: actual packed DBASEC,
  WINSPOOL and other DLLs, 2 MiB stack, simulated allocation failure and
  successful retry with live SHELL32 and EDIT processes. The Ring-3 invocation
  is modeled by the existing host callback, not a guest CPU execution.
- test_stage144.Stage144.test_editor_run: three scenarios including F2 launch
  failure, actual modal rendering, retry, unsaved multi-chunk source and
  interpreter syntax error.
- test_stage217 and test_stage218: seven display modes and preprocessor tests.
- test_storage115: full five-test suite.
- test_stage227.Stage227.test_audit_partition: source inventory remains valid.
- Actual packed PE32 shell/app build and freestanding i386 supervisor link at
  0x11faf0: 141,428 bytes, within the current kernel budget at that base.
  Existing linker RWX segment warning remains.

NASM and QEMU are not installed here. Full bootloader, ISO assembly, and the
reported guest F2 behavior are not verified. If the warning persists, report
its new detail line and whether the guest is running the newly built ISO.
