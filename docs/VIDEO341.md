# Stage 294 / Project 341: QXL driver foundation
QXL.SYS is a relocatable native PE32 kernel module publishing service 14 ABI 1 when loaded. Build and SHA256 manifest integration follow existing video modules. Adapter catalog assigns QXL priority 50. No automatic module loading or device activation is introduced.
Probe accepts PCI 1b36:0100 display class and four assigned BARs (32-bit memory RAM, VRAM, ROM; 16-bit I/O). BAR lengths, ownership and mappings must be established separately. Range and QXRO/QXRA magic helpers do not parse full headers. No command/cursor ring, capability negotiation or rendering is implemented. BIOS framebuffer remains unchanged.
Host test: gcc -std=c11 -Wall -Wextra -Werror tests/qxl294_host.c -o qxltest && ./qxltest
