# Stage 305 / Project 352 — Viewport geometry and boot surface lifecycle

Base: ReactOS_DE_Stage304_Project351_Source.zip (unmodified archive),
SHA-256 b352a8864867b0cc87357237cce7a82cdb8b0c47c37b8c8bd354ff8efc93657a.

## Runtime viewport

The kernel's compositor now validates its viewport in comp_layout352 before
allocation, using the existing checked RGB565 surface-size primitive. It
derives packed pitch, DWORDs per scanline, visible bytes, page-rounded bytes,
work-area height (34 pixels reserved for the taskbar) and the maximum window
origin with a 21-pixel visible grip. Rejected layouts do not change these
values. The physical scanout pitch remains independent of the packed
compositor pitch.

The existing 1 MiB window / drag / boot regions, 32 KiB title cache and even
width requirement bound this planner to widths 800..862 and heights >=600
that fit the checked 1 MiB allocation. For now it is only a geometry planner
within the legacy memory layout, not a catalog of supported hardware modes.
The current compositor initialization separately rejects anything other
than 800x600 and physical pitches shorter than 1600 bytes.

The runtime dimensions replace fixed screen limits in window creation,
movement, maximizing, resizing, caption-width limits, window clipping,
stationary drag snapshots, drag span addressing, damage-band clipping and
cursor clipping. The existing Ring-3 WDM wire ABI 1 and supervisor validation
still assume 800x600; the kernel bridge refuses its policy calls for other
viewport dimensions and uses the existing native fallback paths. No change
to the WDM DLL wire format or existing window records is required.

## Boot surface allocation

The reserved boot scanout address interval and all following retro surface
addresses stay unchanged. Only the required page-rounded prefix is backed
by pages, and the same exclusive endpoint is used for allocation,
failed text-to-GUI handoff cleanup and final boot scratch release. Desktop
and shadow use the same validated size. The permanent compositor allocation
before the boot slot is unchanged.

At 800x600 (RGB565):

- Packed pitch: 1600 bytes.
- Visible bytes: 960000.
- Allocated size per full surface: 962560 bytes (235 pages).
- Boot scratch: 235 instead of 256 mapped pages; 21 fewer pages (84 KiB)
  until the first-frame reveal. This is not a permanent RAM saving; the
  boot scratch is released in both implementations.
- Working height: 566; maximum visible-grip origin: (779,545).

Boot readback checks first and last visible pixels using runtime width,
height and visible-byte count. The actual LFB keeps its own pitch. The
text-to-GUI handoff initializes the geometry explicitly before compositor
initialization and restores its previous drawing target on rejection.

## Validation

- test_project352.py: executes the actual assembly planner and compositor
  allocator in an x86 GNU assembler harness. Checks 800x600 and offscreen
  832x624, rejected odd/oversized/overflowing dimensions, atomic rejection,
  rejection of alternate hardware geometry and insufficient physical
  pitch before mapping, allocation and mapping failure at six points
  including region boundaries and the last boot page, no leaked physical
  or mapped pages, exact tail of the boot mapping and untouched retro slot.
  The PMM is mocked and CLI is omitted.
- test_window_frame.py: executes maximize/restore at 832x624 in addition to
  the inherited frame geometry cases.
- test_resize_cursor.py: executes actual cached blits, cursor/drag paths,
  and an alternate 832x624 packed drag span, right/bottom clipping and
  grip-boundary rejection. Uses actual RGB565 conversion; telemetry is
  stubbed.
- test_boot_video30.py: actual boot binding and RAM-backed scanout
  publication/readback (1632-byte padded physical pitch); verifies exactly
  235 boot pages released, padding/guards intact, normal dirty publication.
- test_project350.py and test_project351.py: previous settings, DISPLAY
  panel and transaction regressions.

Legacy host raster harnesses were updated for the geometry symbols and
previously introduced pixel conversion/binding dependencies. The Linux
environment uses the existing x86-64 bridge when executing ELF32 is not
supported. NASM, QEMU and Windows PE/ISO build tooling are unavailable here.
No full kernel build, ISO build, QEMU boot, real hardware register mode-set
or actual high-resolution desktop was verified.

## Next development step

Move the legacy window, drag, title, taskbar and boot scratch pools to
independent capacity-checked larger virtual slots. Migrate remaining fixed
taskbar/start menu/desktop icon and application partial-repaint coordinates
and RDP/UI consumers. Extend the WDM protocol with trusted work-area
geometry. Only then integrate a backend-specific hardware mode-set and
transactional compositor rebind with the Project 351 controller.

Windows 11/MSYS2 feature-stage build (unchanged):

    python build.py --stage 30
    python build_iso.py --stage 30

The Stage 305 development label is not the build feature-stage switch.

## Stage 305 ISO packaging fix

The reported build produced a verified Stage 305 boot image with the v4
SHELL32 supervisor. ISO packaging then rejected it because its check still
looked for v3. This also affected the normal shell with other kernel
compression methods.

The ISO builder and the supervisor linker now share the host-side API header
and entry-address validation. The ISO builder checks for the v4 table at a
32-byte aligned position in the expanded kernel and continues to reject
legacy text UI at its reserved offset. No guest-side assembly or C source
changed in this fix.

Extract the corrected archive and rebuild from the project directory:

    python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16

To apply just the build fix to an existing Stage 305 source tree, replace
`build_iso.py`, `boot_layout.py` and `tools/build_boot_userland50.py` from
this archive. Rebuild once because the boot-image stamp includes the build
scripts in its source digest.

The reported command profile was exercised through the real ISO validation
and up to filesystem staging using a synthetic Stage 305 image with a v4
supervisor table, LZMA kernel and native module, and a PE-packed recovery
bundle. The original validator reproduces the reported error with this image.
The focused host suite passed 33 tests and skipped 7. A full Windows/MSYS2
build and actual ISO creation were unavailable in this environment.
