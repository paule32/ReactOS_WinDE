# Stage 306 / Project 353 — Larger compositor surfaces

Base: `ReactOS_DE_Stage305_Project352_ISO_Fix_Source.zip`
(SHA-256 `52c876bc555786c2152e1bd0e28e104fc4cd7ed9d3df93c9ef701f36a1bad2a1`).
The corrected ISO validator from the base archive is included.

## Virtual layout for the Stage 30 build

| Surface | Virtual base | Reserved capacity |
| --- | ---: | ---: |
| Window 1 | `0x55400000` | 4 MiB |
| Window 2 | `0x55800000` | 4 MiB |
| Console window | `0x55c00000` | 4 MiB |
| Generic window caches | `0x56000000` | 4 MiB |
| Drag and repaint scratch | `0x57400000` | 4 MiB |
| Boot scanout scratch | `0x57800000` | 4 MiB |
| Active/inactive title drawing slots | `0x57c00000`, `0x57c12000` | 72 KiB each |
| Taskbar background | `0x57c24000` | 128 KiB |

The desktop and shadow keep their existing separate addresses. The control,
console state, clipboard, font atlas and trusted PING ranges keep their
addresses as well. The retro surfaces still start at `0x54947000`. Window
addresses for feature stages 28 and 29 retain the legacy layout.

The planner accepts even RGB565 widths from 800 to 1920 and heights from 600
to 1080 in the Stage 30 build. It checks full-frame, title, taskbar and cursor
row capacities before publishing any layout values. The per-window backing
limit is derived from the current viewport. The newly mapped Stage 30
taskbar surface paints the background and top highlight using the calculated
width and work height. The controls still use their 800×600 coordinates.

## Physical pages and handoff

The region table maps the page-rounded prefix of each slot. Generic windows
use at least 1 MiB to retain four independent 256 KiB small caches, then use
the full display backing size for a large window. Allocating a region never
replaces an occupied virtual page. A failed region releases its partial
mapping. The caller unwinds earlier regions in reverse order. Page-table
pages remain owned by the existing IA-32 VMM, which retains empty tables.

The temporary boot region is separately released before publishing the first
frame to the physical framebuffer. Boot still uses 235 scratch pages at
800×600. A rejected text-to-GUI handoff frees both persistent and boot
regions and restores the previous drawing target. Leaving the running
desktop frees the persistent regions.

| RGB565 geometry | Visible bytes per frame | Backing pages per frame |
| --- | ---: | ---: |
| 800×600 | 960000 | 235 |
| 1024×768 | 1572864 | 384 |
| 1280×720 | 1843200 | 450 |
| 1920×1080 | 4147200 | 1013 |

## Verification

- `python tests/test_project352.py` executes the planner and sparse mapping code
  with a checked mock PMM. It covers the four geometries above, 832×624,
  invalid geometry, exact mapped prefixes, text/retro/device range exclusion,
  rollback on page allocation and mapping failures, a pre-existing page
  collision and teardown. It also exercises the 800×600 hardware-mode gate.
- The x86 host raster and boot tests cover window geometry, drag, clipping,
  the relocated taskbar background and boot-buffer release/readback against
  a padded RAM-backed LFB.
- The ISO regression uses a v4 supervisor table and a synthetic image with
  the reported LZMA and PE-packing profile. Projects 350 and 351 pass their
  display settings and mode-transaction regressions.
- A full NASM/Windows/MSYS2 ISO build and QEMU boot were unavailable in this
  environment. The larger layouts were exercised without programming a GPU.

The active BIOS/QEMU boot mode is still 800×600 RGB565. A subsequent stage
can migrate the remaining fixed shell and application coordinates and connect
a verified mode-set backend to the Project 351 rollback controller.

    python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16
