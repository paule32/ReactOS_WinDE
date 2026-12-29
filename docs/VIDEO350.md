# Stage 303 / Project 350 – Display Settings

Basis: Stage 302 / Project 349. New independent Ring-3 PE32 target
`DISPLAY.EXE` (D:/WIN32/APPS/DISPLAY.EXE). The standard catalog,
PE build, ISO and integrity manifest include it. Open from Start >
Settings > Display Settings or run DISPLAY.EXE via the GUI DOS prompt.
The existing generic native panel is keyboard-operated.

## What is implemented

- Active desktop mode is still the compositor's supported BIOS mode:
  800 x 600, RGB565 (16 bpp). The BIOS adapter binding is unknown.
- The panel reports the number of enumerated PCI display-class devices on
  bus 0 and the first vendor/device ID; "+?" means the inventory is
  truncated. Detection is not proof of an active display driver. The
  same bounded PCI snapshot used by Device Manager is refreshed on
  open and R, not on periodic repaint.
- The draft uses the existing versioned VS297 monitor configuration.
  W steps through resolution presets; B cycles 16/24/32 bits. N/P select
  an existing logical monitor; T assigns primary (rebases the origin).
  A/D and I/K move a non-primary monitor by 100 pixels in X/Y.
  The primary remains at (0,0). Up to 16 monitor records are supported;
  no fabricated monitors are added to the inventory. On a stock boot,
  there is one BIOS logical monitor. Additional records can be loaded
  from a valid graphics preference prepared by a future backend/client.
- F sets the draft to the safe 800 x 600/16-bit single-monitor BIOS
  default. R reloads persisted settings and discards the draft.
  S opens confirmation, Enter saves, any other key cancels.
  U copies the prior saved preference back into the draft (within the
  same open window); S then Enter is still needed to persist the undo.
- Separate HKCU\SOFTWARE registry values GraphicsConfig0..7 (REG_BINARY)
  in HIVESA.R32 / HIVESB.R32. The 64-byte maximum value size is preserved:
  the 16-byte header and each used 28-byte record are stored in chunks
  under one atomic CRC-protected hive generation. Unused chunks are
  removed; unrelated values, the VGA text DisplayMode value and FTP
  extension remain separate. Existing hive backup/readback machinery is
  reused. One verified copy plus a failed backup is shown as degraded.
- New appended R54_GRAPHICS_GET350 and R54_GRAPHICS_SET350 requests:
  length exactly 464, no path, validated user buffer; GET returns
  result=0 (stored) or 1 (default), offset=hive generation.
  SET uses that generation to reject a stale draft (result=2, error);
  on success offset is the new generation, flags=1 means backup needs
  repair. SET is refused for readonly/locked media, active transfer,
  pending format, invalid configuration or missing registry capacity.
  Two invalid existing hives are not reset to defaults. A failed
  write requires reload rather than assuming it never committed.

## Deliberate limitations

These are persistent **preferences**, not hardware mode requests.
A saved resolution, bpp or arrangement will not be applied on reboot
by this stage. No EDID discovery, independent physical scanouts,
accelerated backend, actual live preview or GUI mouse controls are
introduced here. The kernel continues using the original BIOS/RGB565
fallback. Registry persistence does not change the legacy VGA text mode.

## Tests

- `python3 tests/test_project350.py`: real FAT32 registry service with
  mapped guest buffer, 16-monitor roundtrip/remount, generation conflict,
  invalid bpp and pointer, locked disk, text-mode isolation, chunk
  cleanup, corrupt-pair refusal; panel model PCI ID, draft/confirmation,
  cancel, undo/reload and failed-save behavior.
- Existing `test_stage214.Stage214.test_unified_registry`,
  `tests/video_settings297_host.c` and `tests/gfxmon302_host.c` pass.
- New app translation unit and shell service compiled to i386 objects
  with GCC -m32 -march=i386 -ffreestanding. The configured PE toolchain
  (Clang/LLD), NASM and QEMU are unavailable in this test environment.
  No PE link, complete kernel/ISO build or QEMU boot was performed.

Windows 11/MSYS2 build, using the existing feature-stage switch:

    python build.py --stage 30
    python build_iso.py --stage 30

The Stage 303 label is the development version, not the build switch.
