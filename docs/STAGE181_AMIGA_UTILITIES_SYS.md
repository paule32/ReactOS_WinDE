# Stage 181 - Amiga Utilities and SYS: namespace

Stage 180 is the source baseline. The Windows calculator is not replaced.

## PE images

`tools/build_shell54.py` builds the Amiga-specific `ACLOCK.EXE` and
`ACALC.EXE` internally. The existing ISO manifest publishes them as
`/AMIGA/APPS/CLOCK.EXE` and `/AMIGA/APPS/CALC.EXE`, separate from Windows
`/WIN32/APPS/CALC.EXE`. Both are i386 PE32 with an independent entry point
and are verified through the existing SHA-256 gate. WDM remains the
window/input manager. The supervisor keeps one cooperative Ring-3 PE
process per utility type while that type has an open window and exchanges
a small bounded `amiga_util181` state structure for each window. No calculator
arithmetic or RTC hand calculation is executed by the native renderer.

## Workbench

Double-click Utilities in the Workbench1.3 drawer, then double-click Clock or
Calculator. The new starter icons are virtual Workbench objects independent
of the read-only ISO executable files. Drag a starter within its drawer,
onto an existing static drawer's client area, or onto the desktop. Select it
and press Delete to remove the shortcut only. The executable remains
launchable from AmigaShell. Starter positions and deletion last for the
current Workbench session; no `.info` persistence or ADF shortcut storage is
implemented in this release. Workbench Reset restores the defaults.

Clock shows the guest RTC in analog form, AM/PM and hour, minute and seconds
hands. The idle hook polls at 4 Hz when a clock is open, and updates only on
a changed valid RTC sample. Single-window clock updates use the existing
clipped double-buffer/dirty-rectangle path; several clock windows may cause
a full repaint. Polling is skipped during dragging. RTC unavailable is
explicitly shown. The calculator has mouse/keyboard digits, four operations,
three decimal places using integer fixed-point arithmetic, sign, backspace,
CA, CE and equals; overflow/division by zero display Error. The supported
numeric magnitude is 999999.999. It is not a scientific calculator.
Each window has independent state. Window resize uses the shared WDM logic.

## SYS: read-only system namespace

The shell starts at SYS: (ISO `D:/AMIGA/APPS`). `SYS:` or `CD SYS:` switches
back to that root from a mounted DF volume without unmounting DF volumes or
forgetting their current directories. `DIR`, `DIR SYS:` or `DIR SYS:/` when
appropriate uses DIR.EXE and the existing actual ISO CD directory service
`RedeCdNext`, not a synthetic list. Use `CLOCK`, `CALC`, `SYS:CLOCK.EXE`,
`SYS:CALC.EXE` or the supported existing Amiga command names; SYS prefix
resolution is scoped to the registered Amiga applications. SYS: is read-only.
This is the Amiga shell/loader namespace, not a global new VFS mount, and
arbitrary third-party executable loading or a SYS desktop file browser is
not introduced. Existing DF paths, OFS, history and gauges remain.

## Tests

- `python -m unittest -v test_amiga181 test_amiga174.Pe174` (10 passing
  host tests including both new PE images loaded through a real ISO9660
  fixture and checked user pages, and actual ISO root directory enumeration).
- `test_amiga176.FatAdf176` and `test_amiga179.Format179` also passed.
- Native i386 Clang build: 80692 bytes / 196608; BSS 159760 / 262144.
- PE32 builds and supervisor link at 0x11e000 with Clang and -Werror passed;
  supervisor size 108818 bytes. Existing RWX linker warnings remain.
- Both build entry points report Stage 181.
- A longer combined regression run timed out; no full NASM/ISO/QEMU guest
  test was possible because NASM, xorriso and QEMU are absent.
