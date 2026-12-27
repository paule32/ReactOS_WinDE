# Stage 321 FTP Fix 4
Basis: Stage321 Fix3 Source.
- FTP write quantum reduced from 32 KiB to 16 KiB, retaining one write per server tick and round robin.
- ATA cursor callback every 128 status polls instead of 4096, including first poll and non-BSY waits; callback also after each data phase. Existing motion-only restrictions remain.
- Added simulated long flush callback regression.
- 36 host tests passed (test_ftp117 test_ftp122 test_native_storage test_project295 test_registry_recovery30).
- No ISO build or QEMU benchmark; synchronous I/O remains. Smaller chunks may reduce throughput; cursor callbacks add overhead.
