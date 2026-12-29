# Project 295 - wider synchronous storage transfers

Base: `ReactOS_DE_Stage254_Project294_BootLayout_Fix_Source.zip`.
The 448-KiB unpacked kernel layout fix, Project 294 MDI delta transport,
GMP32, PE32 EXEC, RDP and global disk cache are retained.

## Why Project 291 alone is not sufficient

The global cache holds only clean data. A cold read still issues disk
commands; every committed write and required flush still reaches the
storage backend. The previous ordinary ATA path limited batches to eight
512-byte sectors. FAT transfers were further constrained to one cluster
(even a single sector). Verified STORE/FETCH used a 4-KiB scratch buffer,
ATAPI read one 2048-byte ISO block per packet, and PAGEFILE transferred one
sector at a time. Increasing the cache size cannot solve these costs alone.

## Implemented

* The supervisor ATA driver supports batches of up to 64 sectors (32 KiB).
  An ordinary READ/WRITE SECTORS command may transfer all 64 sectors, with
  separately validated DRQ phases. Negotiated MULTIPLE mode still splits
  at its active block size; only the final chunk of a committed batch
  flushes. Existing write-error and timeout semantics remain unchanged.
* `fat_read`/`fat_write` coalesce verified, adjacent FAT32 cluster links
  into a larger ATA request, including volumes with one sector per cluster.
  Fragment boundaries, partial sectors, logical EOF and the existing
  cursor are respected. Non-ATA drivers retain the original generic path.
* Unlinked allocation runs are zeroed using eight-sector ATA batches and
  one flush before FAT publication. The two FAT copies are still compared
  and committed using the existing mirror transaction rules.
* Verified STORE/FETCH dynamically reserve a 32-KiB supervisor buffer when
  available on the fixed ATA path, with a 4-KiB fallback. Existing bounded
  user-memory validation, physical old/new file comparisons, temporary
  filename and verified publication are preserved. Read-abort polling
  remains bounded by the number of sectors processed, not packet count.
* `PAGEFILE.SYS`: validate all eight mapped sector addresses, combine
  contiguous physical sectors and retain separate batches at fragments.
  Page-in/page-out data bypasses the global cache; completed writes are
  still flushed. The generic sector driver remains available.
* The fixed ATAPI boot CD uses READ(12) for up to 16 adjacent ISO blocks
  (32 KiB) on aligned reads. ISO checks the exact file and capacity bounds,
  uses the global cache on complete hits and publishes only fully successful
  physical reads. Unaligned and final partial reads continue through the
  single-block path. Mount clears the optional batch callback. The normal
  text, graphical and Amiga boot paths bind it only for ATAPI, not AHCI.
* The global cache accepts the expanded batches. Data remains clean and
  write-through/invalidation based; failures still discard the device's
  cached data. IA-32 cache copies and legacy native ATA / ATAPI word
  transfers use REP string instructions where appropriate.
* On shutdown preparation and final teardown, the supervisor logs physical
  commands, requested sectors/blocks, flushes and errors to debug port E9.
  Counters are 32-bit cumulative values (may wrap), count attempted commands
  including failed ones, and exclude the separately linked legacy ATA module,
  AHCI, USB and cache-only reads. ATAPI failed attempts include selection
  failures. These are counts, not elapsed time or guaranteed durable bytes.

Example log (format only, values depend on workload):

    STORAGE295 ATA READ CMD ... SECTORS ... WRITE CMD ... SECTORS ... FLUSH ... ERRORS ...
    STORAGE295 ATAPI READ CMD ... BLOCKS ... FAILED ATTEMPTS ...
    DISKCACHE291 HITS ... MISSES ... EVICTIONS ... INVALIDATED ... RESIDENT KiB ... PEAK KiB ... PRESSURE ... BYPASSED ...

## Host evidence

The new LBA-aware ATA task-file model exercises the actual production
ATA/FAT/cache/pagefile and STORE/FETCH code. The simulated disk maintains
separate contents per physical sector. The actual ATAPI register model
checks a 16-block READ(12), including split phases and bounds. These are
operation counts, not timing results:

| Workload | Previous / fallback | Project 295 |
| --- | ---: | ---: |
| 32 KiB ordinary ATA read data commands | 8 | 1 |
| 32 KiB ordinary ATA write data commands | 8 | 1 |
| 64 one-sector consecutive FAT clusters, data writes | 64 | 1 |
| 64 one-sector consecutive FAT clusters, write flushes | 64 | 1 |
| 64 zero sectors, data commands | 64 | 8 |
| 4 KiB contiguous PAGEFILE read data commands | 8 | 1 |
| 4 KiB contiguous PAGEFILE write data commands / flushes | 8 / 8 | 1 / 1 |
| 32 KiB ATAPI READ packets | 16 | 1 |
| 64 KiB verified STORE total ATA commands (4 KiB fallback vs 32 KiB) | 70 | 42 |

The full STORE test compares the 4-KiB allocation-failure fallback of the
new code with the 32-KiB path in the same model, not an actual prior ISO.
The other baseline counts follow from the previous source's batch limits.
The tests also cover 16-sector negotiated MULTIPLE mode, fragmented FAT and
PAGEFILE mappings, a truncated chain, unaligned reads, ATA read/flush errors,
legacy cache coherency, ISO failed batch invalidation, cache pressure and the
fallback path. No speculative read-ahead or delayed write-back was added.

## Build and verification

    python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16

Optional cache budget: `export REDE_DISKCACHE_MIB=16` (otherwise auto).
The cache size is still a build-time maximum; PMM usage grows dynamically.

    python -m unittest tests.test_project295 tests.test_project291 tests.test_native tests.test_stage250 tests.test_stage144.Stage144.test_pagefile tests.test_project287 tests.test_project288 tests.test_project289 tests.test_iso55.Iso55.test_atapi_port_state_machine tests.test_storage115.Storage115.test_real_supervisor_and_network tests.test_registry_recovery30.RegistryRecovery.test_ata_latched_error_and_flush -v

The 24 individual tests listed in this command completed successfully across
host runs. The production storage units compiled as freestanding IA-32 with
-Werror. The Stage-30 native module linked (135588/196608 bytes, BSS
240932/262144). The actual Stage-30 supervisor linked at 0x124ea0 with
RDP=16 and cache=16 MiB (188625 bytes; 118927 bytes remain in the 448-KiB
unpacked kernel region at that test base). The latter uses synthetic PE
catalog metadata, not the actual packed application build. No generated
PE fixtures or binaries are included. NASM, QEMU and xorriso were not
available; no complete ISO, real compressed size or guest wall-clock
timing was verified. The 192-KiB compressed kernel disk limit remains.

## Recommended guest comparison

Use a disposable copy of the FAT32 image and the same QEMU arguments on both
builds. Compare first vs second read of the same large C: file, a new file
save, overwrite of that file, and loading an application from D:. Measure
seconds separately; then shut down normally. Capture E9 debugcon and compare
`STORAGE295` and `DISKCACHE291` lines. If writes are still slow, the next
investigation should measure flush latency on the actual host disk and
consider IDE bus-master DMA or a bounded transaction-aware write-back design.
Do not use unsafe host caching modes or skip filesystem durability barriers.
AHCI hard disks, USB, general background I/O and write-back are not implemented
by this project.
