# Stage 169

Base: complete uploaded ReactOS_WinDE_stage168_source(1).zip. The internal
boot stage remains 30; the release stamp is 169. Existing source files and
legacy network programs are retained.

## Global ALT+TAB

Global keyboard routing now runs before application menu, editor and client
modal handlers. An active switcher owns its mouse input as well. Left Alt
make clears a stale Tab latch when the switcher is not active; rejected Tab
presses during capture do not latch. The existing Shift+Alt+Tab reverse order
and activation on Alt release are retained. The system launch-error modal
and real move/resize/capture restrictions are preserved.

## Explorer

Scroll actions 301-306 schedule compositor state 8 and coalesce pane damage.
The focused, unobscured, fully visible Explorer paints only the affected
pane contents and scrollbar(s) to COMP_DESK. The existing compositor
publishes changed spans within the affected row range and restores the
cursor. The cached window is invalidated so subsequent full compositions
cannot reuse stale pixels. If overlays, clipping, focus, capture or other
compositor states make the fast path unsafe, normal full composition is used.
Explorer's PE32 model caches maximum name widths and avoids rescanning a
directory on each scroll operation. A no-op scroll avoids repaint.

## Graphical CMD networking

PING, IPCONFIG and FTP (with optional .EXE suffix) route through the existing
cooperative Ring-3 network process launcher. Canonical ISO locations are
/WIN32/APPS/NET/{PING,IPCONFIG,FTP}.EXE. Legacy IPCONFIG/FTP copies remain in
the dBASE distribution. Each console has its own command state; the GUI
streams output and accepts FTP line input, including a masked password prompt.
Password text is not added to console history and the input buffers are wiped
on submission or stop. Ctrl+C/Esc cancel the active tool. PING's previous
one-shot behavior is retained. FTP remains the existing unencrypted protocol
and inherits its command and local filesystem limitations.

Example commands: IPCONFIG, IPCONFIG /ALL, PING 10.0.2.2, FTP 10.0.2.2.
The FTP session can use the existing client's user, pwd, ls, cd, binary,
get, put and quit commands.

## Build and verification

    python build.py --stage 30 --native
    python build_iso.py --stage 30
    python -m unittest -v test_desktop169

Host regression coverage includes real PE32 model code, masked input/history,
streamed output, Explorer width caching, the x86 pane raster path and fallback,
global dispatch order, and ISO network path staging. Four new host tests
passed; the initial existing regression run reported 24 tests, 3 skipped,
no failures. PE32 shell/application build and the boot userland module build
succeeded. A repeat combined test invocation exceeded the execution limit.
The supervisor link retains its RWX segment warning. No NASM, xorriso or QEMU
is available in the execution environment, so a complete bootable ISO,
interactive ALT+TAB, real FTP transfer and measured guest scrolling latency
have not been verified. Host raster testing is not a guest performance test.
