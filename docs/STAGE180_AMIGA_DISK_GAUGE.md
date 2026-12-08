# Stage 180 - Amiga disk occupancy gauge

Stage 179 is the source baseline. In mounted ADF drawer windows the gauge now
renders occupied blocks orange-red and free blocks Workbench blue. The orange
portion grows from the bottom E marker toward the top F marker. Markers are
white on black and no numbers or percentages are drawn inside the gauge.

`amiga_disk_fill180` in the shared Amiga header computes
`floor(height * (total - free) / total)` using exact overflow-safe unsigned
arithmetic, without a 64-bit divide runtime dependency on i386. Unknown totals
or invalid free counts render blue. The renderer uses the drawer's filesystem
counts, not the physical RAM counts; non-disk drawers retain their old behavior.
RGB565 encodes blue #0055AA and existing Workbench #0056AD identically.

The existing shell/ADF bitmap refresh and per-drive propagation remain in use
for DF0 through DF9. The helper is independent of drive index and accepts larger
block counts for future HDF/HD0-HD9 support. HDF mount and driver support itself
is not implemented by this stage. Existing double buffering and clipped dirty
rectangle rendering are retained; directory updates can still trigger full
scene redraws. No new gauge-only invalidation mode is introduced.

Tests: `python -m unittest -v test_amiga180.DiskGauge180 test_amiga174.Workbench174 test_amiga179.Shell179 test_amiga177.Amiga177 test_amiga174.Adf174`.
The new test checks all DF indices, independent window values, endpoints,
markers, actual RGB565 scene and framebuffer pixels, large integer ratios,
clipped compositing and guard regions. The clipped test invokes the existing
renderer through an explicit test damage rectangle, not a new event mode.
Native i386 build with Clang and -Werror passed. Full ISO/QEMU not verified.
