# Stage 270 / Project 317
Kernel-only MMIO mapping groundwork: one 16 MiB virtual slot at 0x5b000000,
page-aligned ranges above the PMM identity limit, PCD/PWT PTE flags, rollback
of mapped pages, no physical BAR page freeing. Caller must validate PCI BAR
extent and ownership and exclude cached aliases before use. No automatic
VMware FIFO activation: boot C bridge, BAR extent validation and alias checks
are still required. Existing BIOS display is unchanged. Empty page tables
are not reclaimed. No NASM or QEMU runtime validation performed.
