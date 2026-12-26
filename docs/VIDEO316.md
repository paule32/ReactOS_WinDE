# Stage 269 / Project 316
VMWARE service ABI 3 appends initialize_fifo and sync. Existing probe and
command submission remain unchanged. Initialization requires an exclusive,
uncached kernel mapping of the entire FIFO and refuses configured, busy or
extended-FIFO devices. It initializes the four legacy header words and checks
CONFIG_DONE. Synchronization writes SYNC and polls BUSY at most the requested
number of iterations (1..100000); this is not a wall-clock timeout.
Return codes: -1 invalid arguments, -2 unsupported device/state, -3 hardware
readback failure or polling budget exhausted. Caller must serialize all access.
No automatic MMIO mapping or boot activation is added: the BIOS display remains
active. A failed initialization readback is not a guaranteed hardware rollback.
Host tests cover header initialization and command submission, not port I/O.
Driver compiled with LLVM; NASM/QEMU runtime validation remains outstanding.
