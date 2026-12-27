# Stage 308 / Project 355 — Classic Display Settings controls

Base: `ReactOS_DE_Stage307_Project354_Source.zip`
(SHA-256 `b85a966a4c4be9779c0ee525bd733d9550da961b9b6acfc2771d144636dc863e`).

Display Settings uses a quieter gray RGB565 palette with beveled edges and
the existing ReactOS DE font renderer. Individual raised tabs, the lower
seam of an inactive tab and the continuous edge of the selected page now
have separate raster geometry. A small teal mark identifies the selected tab.
Mouse hit testing uses the visible tab shoulders.

- **Background** and **Appearance** draw a recessed selection list with
  an inset preview screen, raised housing and stand.
- **Screen Saver** draws a recessed animation list, a raised preview
  command and a numeric field with arrow controls for the idle-delay draft.
- **Settings** draws the monitor in a recessed configuration card, and has
  a nine-position resolution scale. Clicking a position selects that
  specific draft resolution using the same preset list and validation as
  the existing W shortcut. The color-depth command and mode-trial buttons
  still use the existing settings path.
- Action buttons use raised bevels and measured, centered captions.
  Close uses the standard window release path on the three preview pages.

The graphic assets are native shapes and previews designed for ReactOS DE.
The ABI and registry schema of Stage 307 are preserved. Background,
appearance and screen-saver state remain dialog-only. The resolution
scale chooses a preference draft. Live testing is still gated by the
driver's verified capabilities.

## Validation

- The native raster test in `test_project354.py` now executes the built-in
  font fallback as well as native drawing and hit testing. It checks tab
  seams, list selection, monitor frame, slider thumb, typed control hit
  boundaries and modal exclusion.
- The Project 351 model test checks direct preset selection, the draft-only
  result and slider rejection during save confirmation. Projects 350 and
  351 also exercised the existing registry and video transactions.
- All four panel surfaces were reviewed in a RAM-backed test render. This
  uses the built-in font and samples of the per-page state.
- The Stage 30 ISO regression, boot raster test and resize/cursor tests
  passed. The updated DISPLAY and supervisor translation units compiled
  as freestanding i386 ELF objects. Full NASM/Windows ISO creation and a
  guest screenshot were unavailable in this environment.

    python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16
