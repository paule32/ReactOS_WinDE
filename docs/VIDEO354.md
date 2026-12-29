# Stage 307 / Project 354 — Native Display Settings tabs

Base: `ReactOS_DE_Stage306_Project353_Source.zip`
(SHA-256 `17f013e07a566251aac30265eba24e1b6bc76c70bc6cc2f28a90a5a318bf5aac`).

Open **Settings → Display Settings** from the Start menu. DISPLAY.EXE owns
the active page and its draft values. The native window manager draws a
shared register strip with the selected tab connected to its content
surface. Tabs use their own hit geometry and selection state. Page commands
are routed through an independent table for each page. Click a tab, use
Tab and the horizontal arrows, or use keys 1 through 4.

| Page | Controls |
| --- | --- |
| Background | Three built-in patterns and a monitor preview. |
| Screen Saver | Off, Orbit and Pulse. Start or stop the in-window preview. The adjustable idle delay is a draft value for this window. |
| Appearance | Slate, Ocean and Copper, with a preview of the scheme. |
| Settings | Draft resolution, bit depth, monitor selection and position, verified driver mode, test mode, defaults, reload and save. |

The background, color scheme and screen saver values are session previews
within the dialog. Wallpaper files, desktop-wide application of these
schemes, permanent storage of their drafts and idle/monitor-power activation
are outside this implementation. The Settings page continues to persist
display preferences through the registry. A live test requires a backend
that advertises mode switching. The Stage 306 BIOS binding remains fixed.

## Integration

- `display_tabs354.asm` draws a ReactOS-DE palette and original compact
  previews. It uses the same page-action rectangles for paint and mouse
  input. Short windows show a request to enlarge the dialog.
- The 804-byte panel ABI is unchanged. The supervisor uses the authenticated
  DISPLAY registration to choose the custom renderer for kind 10. Only
  bounded state is sent to the renderer. Other kind-10 applications keep
  the generic list renderer.
- The saver preview takes its phase from the existing PIT clock via the
  supervisor. View polling has no registry write or hardware side effect.
  Save and live confirmation retain the existing command and ownership paths.

## Tests

`python tests/test_project354.py` executes the real native rectangle renderer and
hit testing with a mock font boundary. `python tests/test_project351.py` covers
mouse and keyboard tab switching, isolated page values, saver timing,
save/cancel and the verified mode-trial path. Project 350 persistence, the
packed ISO verification profile, boot publication and resize regressions
were also checked. DISPLAY and the supervisor C translation units compiled
as freestanding i386 ELF objects using generated fixture headers for the
supervisor. A Windows PE link, NASM full ISO build and QEMU visual test
were unavailable in this environment.

    python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16
