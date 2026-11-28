# Stage 28 Fix 3

Stage 28 Fix 2 remains the baseline. Stage 28 now permits window origins up to x=779, y=545 (800-21, 566-21). The compositor copies only visible rows and columns, using the original window width as source stride; the taskbar stays above windows. Earlier stages keep their old bounds.

The 15x19 cursor uses a straight diagonal polygon with a one-pixel black mask and the existing yellow-green fill. It is still a binary pixel mask, not antialiased. The start menu has separate raised/sunken button surfaces, invalidated on hover changes. The navy branding strip stays untouched.

## TrueType preview: host tool, not guest application

Install Python Pillow (`python -m pip install Pillow`) and ensure Tkinter is available. Run `python tools/font_preview.py`. Datei > TTF laden opens a local TrueType font; the preview uses FreeType via Pillow for six pixel sizes. Datei > Font installieren copies the validated font into the project's `fonts/` directory, using a content hash to avoid name collisions. No font files are bundled. This does not install a font into Windows or ReactOS DE, nor embed it into the boot image. A text mask can also be exported as RMK1 (magic, little-endian DWORD width and height, then packed 8-bit coverage). The kernel now has `gfx_alpha_mask` for blending such coverage over RGB565 surfaces, with a guest selftest. No RMK1 loader is wired yet. Native guest TTF parsing/rasterization, guest file picker and font installation remain open.

## Validation

Run `python -m unittest discover -v`, then `python build.py --stage 28` and `python build_iso.py --stage 28`. NASM/QEMU are not available in the authoring environment; guest tests are unconfirmed. Verify dragging both windows to the new limits, menu hover and cursor shape in graphics mode. The 48 KiB kernel budget is unchanged.
