# Stage 321 FTP Fix 3

Basis: Stage321 Project369 Source plus all Fix2 source files (Fix2 takes precedence).

Changes:
- FAT32: combine old tail link and complete new extent in one mirrored FAT sector update when both reside in the same sector. Data initialization remains before publication. Partial allocations retain the old rollback path.
- FTP: at most one upload block write per server tick; rotate client traversal. EOF with a deferred write is retried on the next tick.
- Tests: mirrored FAT append checks two FAT writes, data and mirror equality; FTP fixture models server tick boundaries.

Validation: python -m unittest tests.test_ftp117 tests.test_ftp122: 17 passed.
Additional test_stage250: two GUI tests passed; store250 host fixture fails to compile because open_file369 and docx_path369 are not declared in the fixture. No change to that unrelated fixture.
No native ISO build or QEMU benchmark: NASM and QEMU are unavailable in this environment. No throughput guarantee. Full asynchronous disk I/O, tail cache and larger network buffers are not implemented.

Build using existing Windows toolchain and previous options, e.g. python build.py --stage 30 --native --pack-pe followed by python build_iso.py --stage 30.
