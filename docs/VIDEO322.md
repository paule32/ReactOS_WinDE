# Stage 275 / Project 322

Adds cdecl kernel MMIO callbacks to boot_env50 (SHELL54 only), using owner 12 and video273_claim_map / video273_unmap_release. The supervisor's internal vmware_activate275 entry acquires the broker service, re-probes the adapter, invokes the Stage 274 transaction and retains the reference and mode snapshot for active or quarantined hardware. Cleanup refuses to destroy the arena while a binding/reference remains. The linker retains the internal entry; no boot or user command calls it yet. Caller must establish exclusive ownership and obtain the BAR sizing mask offline, use kernel CR3 and serialize access. No hardware acceleration or safe active shutdown yet. Existing VESA path unchanged.

Validation: Stage 274 host transaction test passed. Full supervisor build attempted but timed out; NASM and QEMU unavailable. New assembly callbacks and actual hardware behavior untested.
