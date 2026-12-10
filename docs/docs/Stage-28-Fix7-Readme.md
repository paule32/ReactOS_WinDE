# Stage 28 Fix 7 - Font Viewer diagnostics

Based on Fix 6. The first page with exactly one font opens automatically. Multiple fonts still require a row click or digit key. Failed selection now exits the picker and reports a file or format error; OPEN FONT returns to the list. Drawing failure reports GLYPH RASTER ERROR. Directory read errors are not displayed as an empty list. No change to disk format or module API. Native build and QEMU guest verification remain necessary.
