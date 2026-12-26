# Stage 273 / Project 320
NASM kernel resource registry, 64 entries, owner tokens, overlap checks,
conservative E820 exclusion and active page-table physical alias scan.
video273_claim_map combines claim and existing MMIO mapping with rollback;
video273_unmap_release checks owner before unmapping and releasing.
Single CPU, non-PAE, no large pages; rejects any large-page PDE and all
E820-listed ranges, including reserved ranges. Caller must independently
validate BAR size, device ownership and quiescence. No automatic boot call.
No FIFO activation. Existing raw mapping functions remain internal and
must not be mixed with the new owned API. No protection against future
aliases created by unrelated kernel code. NASM/QEMU runtime not tested.
