# Stage 163 - Graphical editor font diagnostics and weight

Base: Stage 162 source archive. The prior `EDITOR FONT: CONSOLAS BOLD`
message was not implemented in Stage 162; its font loader only logged
`UI158 MONOSPACE READY` on success and silently fell back otherwise.

## Resources and diagnostics

The host build stages TTF files from `data/fonts` (or `REDE_FONT_DIR`)
under `/WIN32/FONTS` on the read-only ISO (D:). FAT32 C:/WIN32 is used for
persistent registry data, not the ISO resource tree. The graphical DOS
console in the base does not support D: directory navigation. Font Viewer
starts directly at D:/WIN32/FONTS; Explorer supports switching to D:.

The loader tries real bold faces first, then regular faces. It recognizes
Consolas-Bold.ttf, Consolas Bold.ttf, consolab.ttf, Courier New Bold.ttf,
Courier-New-Bold.ttf, courbd.ttf, Consolas.ttf, consola.ttf, Courier New.ttf,
and cour.ttf (case-insensitive ISO lookup). It logs each located path,
failed read/raster attempts and the selected filename role. If no usable
face exists, it explicitly logs bitmap fallback. ISO staging lists all TTF
files and warns when none of the supported editor filenames are present.

The native rasterizer uses 15px masks in the existing 16x16 coverage atlas;
the editor retains its 9x17 cell. Regular faces are expanded by one pixel
horizontally within the visible nine columns without propagation. The real
bold faces are not artificially expanded. The small legacy bitmap fallback
is drawn a second time one pixel to the right, with clipping. Other GUI
text and the independent dBASE editor are unchanged.

## Verification

32 targeted host tests passed (test_editor_font163, test_desktop162,
test_desktop156, test_desktop158, test_desktop157, test_build160_fix1,
test_editor159, test_desktop154). The new tests execute the actual selection
and weight code with a simulated ISO and exercise the real native 15px
rasterizer using local Liberation Mono Regular/Bold. They also verify ISO
staging and warning output. Native image: 71,132 bytes; native BSS: 120,644
bytes. The supervisor linked at 0x11a540 with 101,422 bytes.

Original Microsoft fonts are unavailable in this environment. No font files
are bundled. NASM, xorriso and QEMU are unavailable; full kernel assembly,
compressed size, ISO creation and guest appearance remain unverified.
