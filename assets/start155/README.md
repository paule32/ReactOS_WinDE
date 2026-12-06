# ReactOS DE original desktop icons

These 16x16 uncompressed 24-bit BMP files are original pixel art created for this project, not extracted Windows icons. They are distributed under the project's license. Magenta (#FF00FF) is transparent. The kernel draws them at 1x or 2x (32x32) using nearest-neighbor pixels. Edit any BMP in an image editor, preserving the dimensions and format; `python tools/build_start_icons155.py` regenerates the embedded RGB565 include. The regular Stage 30 build performs this conversion automatically.
