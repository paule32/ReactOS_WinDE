# Stage 309 / Project 357 — PE source manifest build fix

The diagnostic `Unregistered PE source: .../src/userland/gdi32/gdi32.c`
means that the GDI32 source path does not belong to the PE build allowlist
loaded from the local project. The original Stage 309 archive already includes
the four required registrations, but several changed files inherited older
ZIP modification times. An update that only extracts newer files can leave
an older manifest next to the new C files.

## Apply the fix

Extract this complete archive into a new directory, or explicitly overwrite
`manifests/reactos_gui.json` in the existing Stage 309 tree. Also replace
`build.py` and `tools/build_shell54.py` for the early consistency check.
Preserve local RDP credentials and disk images outside the archive.

Verify the local source registration from the project directory:

    python -c "from tools.build_shell54 import check_stage309_sources; check_stage309_sources(); print('PE source manifest OK')"

Then rebuild:

    python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16

The PE allowlist is still enforced. The new check detects the four required
Stage 309 registrations before initializing the PE toolchain or setting up RDP
TLS. It prints the actual manifest path when the registration is incomplete.
This release refreshes the archive modification time of every member whose
contents changed since Stage 308, including the GUI manifest and build
recipe. The guest kernel and DLL sources are identical to the original Stage
309 release.

Tests use the complete source layout and a simulated overlay with the newer
sources and an older GUI manifest. The failure is detected before invoking
external tools. The packed ISO host regression and the GDI/USER32 host tests
also pass. A complete Windows/MSYS2 ISO build was unavailable here.
