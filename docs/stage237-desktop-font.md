# Stage 237 - Desktop icons and Font Viewer

Base: ReactOS_DE_Stage236.zip. The existing network close correction is retained.

## Desktop

- Window 1 is an internal boot self-test fixture only. It is destroyed before the first visible desktop frame and before handoff from the text desktop.
- All five desktop shortcuts share a 104 x 66 pixel cell, centered caption lines, hit testing, drag capture and double-click dispatch.
- A button-down highlights the icon with a 50% RGB565 alpha blend. Dragging shows a 50% ghost over the cached desktop. The final mouse-up position is clamped to the desktop above the taskbar. Escape aborts without committing and consumes subsequent pointer events until release.
- During a drag, only the old/new ghost scanline range is recomposed and changed framebuffer spans are published; dropping recomposes the clean scene once. Icon positions are session-local.
- Double-click actions: My Computer and My Documents -> Explorer; Network Neighborhood -> Network Settings; Recycle Bin -> existing Recycle Bin window; MS-DOS Prompt -> console. No new deleted-file storage is implemented.

## Icons

Canonical resource names take precedence: /WIN32/ICONS/PC.ICO (My Computer and Shut Down ...), GLASS.ICO (Find ...), FONT.ICO (font rows), RBIN.ICO (Recycle Bin). The input archive does not contain these original ICO files. When no original is provided in data/icons or REDE_START_ICON_DIR, ISO staging creates valid 16/32-pixel ICOs from the existing BMP artwork. The RGB565 caches use the resolved artwork.

## Font Viewer

The native ListBox-style control displays TTF filenames and FONT icons with a vertical scrollbar. The Ring-3 application indexes up to 4096 TTF files once, with up to 12 visible rows, and scrolls the cached index. Mouse wheel, arrows, thumb drag, keyboard navigation and double-click/Enter preview are supported. The list and scrollbar redraw into the existing software backbuffer; changed framebuffer spans are published. If the window is occluded or its geometry changes, full composition is used to preserve correctness.

## Verification

- 15 targeted host regression tests passed (including real x86 instruction harnesses and the Ring-3 C font model).
- Complete PE32 application build with --pack-pe passed; FONTVIEW.EXE: 11264 -> 10240 bytes.
- Ring-3 supervisor compiled and linked at 0x120000: 148660 bytes.
- NASM and QEMU were unavailable. The complete kernel assembly, final ISO and live guest behavior were not verified in this environment.

Build from MSYS2:

```sh
python build.py --stage 30 --native --pack-pe && python build_iso.py --stage 30
```
