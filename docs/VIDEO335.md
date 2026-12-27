Stage 288 / Project 335: DMA lifecycle and queue activation helper.
Caller supplies pinned contiguous coherent DMA allocator and exclusive PCI ownership.
Both queues allocated and zeroed before configuration; DRIVER_OK only after both enabled.
Notify uses 16-bit write; reset must be confirmed before freeing DMA. Failed reset quarantines allocations.
No kernel allocator bridge, service ABI integration or automatic hardware activation yet.
Host tests 285-288 passed. No kernel/QEMU runtime validation.
