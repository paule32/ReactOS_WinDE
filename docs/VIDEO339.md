# Stage 292 / Project 339
Compositor telemetry records publication calls, changed frames, changed scanlines,
CPU-written framebuffer bytes and elapsed PIT ticks (approximately 100 Hz).
Boot RAM scanout excluded. Timing includes optional notification, not CPU time.
Counters are 64-bit modulo; min/max are lifetime ticks, min UINT32_MAX means no frame.
video292_snapshot takes EDI pointing to a writable 60-byte kernel buffer.
The C helper computes interval rates from two snapshots; no GUI or syscall yet.
Single CPU, serialized compositor assumed. No hardware throughput or refresh measurement.
FillRect/BitBlt benchmarks remain pending. NASM/QEMU validation pending.
