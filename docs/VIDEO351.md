# Stage 304 / Project 351 – Driver mode catalog and safe preview

Basis: Stage 303 / Project 350. This is a new, separate runtime graphics
mode interface; the existing persistent preference and legacy VGA text
DisplayMode paths are unchanged.

## DISPLAY.EXE

Start > Settings > Display Settings. The active geometry/depth now
comes from the kernel's bound video-mode descriptor rather than a fixed
literal in the PE app.

- M selects/cycles a **verified backend mode** into the single-monitor
  draft. W and B still edit logical preferences as before.
- V tests a matching single-scanout draft. A configuration that cannot
  be matched to the catalog is rejected before a mode request.
- During an owned trial: Enter keeps the mode, Esc restores the old mode;
  the panel shows the remaining seconds. Other keys do not save or edit
  the draft while the trial is active.
- S and Enter still save the independent graphics preference to the
  registry. Confirming a mode does not write the registry.
- A separate window sees a busy trial but receives no owner token.

## ABI and safety

`src/drivers/video/video_modes351.h`: versioned 416-byte catalog and
440-byte view, up to 16 modes. Each entry has ID, width, height, bpp,
pitch and pixel format. ABI 1 accepts RGB565, BGR24 and XRGB8888;
mode IDs and geometry/depth tuples must be unique (refresh-rate
selection is not yet represented). Dimensions, depth, pitch,
overflow, scanout and every catalog entry are validated. Unused modes
are zeroed before exporting. Physical addresses and callback pointers
never cross the guest ABI.

The appended R54_VIDEO_QUERY351 / BEGIN351 / CONFIRM351 / CANCEL351
operations use an exact 440-byte writable view buffer and empty path.
QUERY requires zero offset/flags. BEGIN uses offset=catalog generation
and flags=mode index. CONFIRM/CANCEL use offset=owner's preview token
and flags=0. The return code of the syscall denotes successful
transport; r.result denotes V351_* operation status. No disk or
registry mount is required. Invalid pointers, lengths and overlapping
request/payload memory are refused before mutation. Only the
hash-bound DISPLAY.EXE loader's scoped syscall extension may begin,
confirm or cancel a live change.

`video_control351.h` contains the kernel-only serialized transaction
controller. Future drivers must provide a query returning the actual
verified scanout/compositor binding and a set callback that safely
and synchronously commits both, with enough resources reserved to
restore the previous mode. The same adapter context must stay bound
throughout a trial. The controller checks the observed catalog
generation, snapshots the previous mode, rejects a competing owner,
requires successful readback, and uses a 1500-tick (15 sec at 100 Hz)
deadline with unsigned wrap-safe arithmetic. Confirm and cancel
require the owner and trial token. Timeout, window/process teardown
and failed/partial switch invoke rollback; unexpected active-mode
changes also trigger rollback. Recovery must be verified; if it fails,
the controller latches FAULT and refuses subsequent changes rather than
claiming success or trying a different adapter. The ordinary cooperative
desktop tick services the deadline. The inherited ul_graph_tick160
fall-through into ul_video_present280 was corrected so the ordinary
entry actually dispatches API offset 44. A watchdog-only call runs while
drag/resize suppresses the normal graph tick. No PIT interrupt executes
the backend or guest code. A blocked/hung kernel cannot guarantee a
wall-clock deadline.

## Current real backend

The only registered backend is the existing BIOS LFB. Its callback
returns the 800x600 RGB565 mode bound by video258_bind_boot, including
the actual recorded pitch. This is a verified kernel binding snapshot,
not a new hardware-register read or an EDID/VBE mode enumeration.
The callback returns unavailable outside initialized graphics mode.
There is deliberately **no registered set callback**. Thus V on the
current mode returns "already active", and other preferences cannot
be applied. In particular neither Bochs/QEMU, VMware, VirtIO nor QXL
advertises a hardware switch solely on the basis of PCI detection.
The compositor's fixed geometry and framebuffer allocation still need
migration before enabling true hardware switches. Stored preferences
are not automatically applied at boot.

## Validation

- `python3 tests/test_project351.py` – actual shell-service transport and mock
  backend: fixed/invalid catalogs, stale generation, unauthorized
  mutation, malformed and overlapping pointers, confirm/cancel,
  15-second deadline including counter wrap, teardown, failure after
  partial apply, inconsistent readback, recovery after query loss,
  failed recovery latch. DISPLAY panel model: driver-mode selection,
  mock countdown, confirm, abort, timeout and independent registry save.
- `python3 tests/test_project350.py` – existing preference/registry and panel
  regressions including fixed backend presentation.
- i386 freestanding compilation: shell_service.c, DISPLAY app TU,
  boot_shell.c (synthetic generated manifest headers for compile-only
  validation; no synthetic artifacts included in this archive).
- Clang/LLD, NASM and QEMU are unavailable in this environment.
  No PE link, NASM assembly, whole-system ISO build or actual QEMU
  screen-mode change was performed.

Windows 11/MSYS2 feature-stage build as before:

    python build.py --stage 30
    python build_iso.py --stage 30

The Stage 304 label is the development version, not the build switch.
