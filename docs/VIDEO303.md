# Stage 256 / Project 303
Read-only Bochs PCI/VBE detection after video255_scan. Existing framebuffer remains active.
The physical BAR0 address is not a virtual address; no VRAM sizing or mapping is performed.
Standalone BOCHS.SYS: python tools/build_bochs256.py (clang/lld-link).
Export BochsProbe is cdecl, Ring 0 only, takes PCI IDs, raw BAR0, pointer to writable 16-byte result (size, ABI=1, physical base, DISPI ID). Returns 0 or -1. Caller must serialize access to DISPI across CPUs. DriverEntry intentionally returns STATUS_NOT_SUPPORTED: no kernel module registration or automatic loading yet. Do not execute in Ring 3.
Kernel probe uses NASM; standalone probe uses LLVM assembler. Neither changes the active display mode. No VRAM mapping, mode setting, ISO integration or full driver ABI yet.
PE32 build verified with clang/lld-link and objdump. NASM and QEMU unavailable; kernel assembly and hardware behavior untested.
