# Stage 258 / Project 305
Kernel-local boot mode descriptor: size, base, pitch, width, height, visible bytes, bpp, format (1=RGB565), all uint32. gfx_init now binds through the descriptor. Boot mode remains 800x600 because compositor and RDP are not migrated. No PE driver loading, hardware mode switching or 24/32-bit drawing. NASM/QEMU tests pending. Existing BIOS address retained.
