# Stage 291 / Project 338
Read-only kernel adapter catalog built from video255_scan, max PCI_MAX records.
32-byte records: size, BDF, PCI IDs, class/revision, candidate driver ID,
prospective broker service ID, priority, verified capabilities (zero).
Bochs 11/300, VMware 12/200, VirtIO 13/100. Ties retain enumeration order.
Cirrus/QXL/unknown are inventoried without a service or priority.
Preferred candidate is not a primary scanout or proof of a loaded module.
BIOS LFB is marked active only after gfx_init succeeds. No PCI ownership
is inferred for it. No hardware writes or driver loading added.
Kernel-local video291_get and video291_status are not user-mode APIs.
No live capability queries, secondary scanout or GUI yet. NASM/QEMU unavailable.
