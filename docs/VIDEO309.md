# Stage 262 / Project 309

Allocate desktop and shadow physical pages according to comp_surface_bytes260, retaining the existing virtual slots and all direct callers. Skip unmapped slot tails during rollback; existing desktop teardown already skips absent mappings. At 800x600 RGB565 each surface uses 235 pages rather than 256, saving 42 pages (172032 bytes). Other compositor allocations and the 800x600 guard remain unchanged. No live resize, PE32 driver loading or NASM/QEMU validation.
