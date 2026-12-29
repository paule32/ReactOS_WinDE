# Project 291 - Global clean disk cache

Base: `ReactOS_DE_Stage254_Project290_Source.zip` (Stage 30 build interface).

## Implementation

`src/kernel/userland/disk_cache291.c` owns a single shared sector cache in the
normal Stage-30 supervisor. The text shell, GUI, and Amiga service use the
same cache for their entire live handoff lifetime. FAT32, directory listings,
file dialogs, INT 21h, PE32 loading, DBF/DBT, and other supervisor file services
benefit without changing their public ABI or on-disk formats.

* C: fixed IDE/ATA PIO, 512-byte sectors: single and batch reads use one cache.
  D: mounted boot ISO9660 (ATAPI or AHCI), 2048-byte blocks, uses the same cache
  pool. The boot media must remain inserted. USB/removable storage and legacy
  recovery builds continue to use their original uncached I/O paths.
* Four-way set-associative cache, 4096-byte data pages, LRU within each set,
  sector-valid bit mask (eight ATA sectors or two ISO blocks per data page).
  ATA bus and device selection are part of the key; ISO uses its mount object
  identity. No stale entries are shared across devices or sector sizes.
* Metadata lives in the supervisor arena (20 bytes per data page on i386).
  Actual data pages are allocated lazily from the existing PMM, using the
  supervisor-only identity map. They do not consume the 16-MiB supervisor
  arena's data capacity and do not become user-addressable mappings.
* A full warm ATA request needs no port I/O. A partially cached batch takes
  the existing multi-sector hardware path, so cold reads retain Project 290
  batching. Only successful complete physical reads populate the cache.
* All writes still issue the original hardware write and required flush.
  Cache sectors are invalidated before single, batched and staged writes;
  errors or an unsuccessful flush discard that device's cached entries.
  No dirty cache pages, delayed writes, write-back timer, or new durability
  assumptions. STORE verification and pagefile data reads bypass the cache.
* Explicit ATA probes, remounts and format preparation invalidate relevant
  entries. CHKDSK with active swap invalidates the mounted ATA device before
  checking. The existing FAT mirror checks, temporary-file publication,
  registry generation ordering and write locks remain in force.
* The separate native registry/font writer exposes a callback through its
  existing retro exchange entry, operation 14. The supervisor binds it to
  invalidate before each legacy physical ATA write and unbinds it during
  teardown. Legacy reads continue to go to the physical disk. The cache is
  disabled if this coherency hook is unavailable. The legacy write and callback
  are serialized with interrupts masked while the hook is active.
* The PMM reserve is the larger of 16 MiB and 25% of initially allocatable
  RAM. Cache pages are reclaimed before normal supervisor/process allocations
  at the reserve threshold; they may be reclaimed on cache access too. Refill
  requires at least 4 MiB above the reserve. Cache allocation failure falls
  back to physical I/O. On final supervisor teardown all data and metadata
  pages are released. Live environment handoffs do not destroy the cache.

## Size and build

Default `auto` selects a data-page limit of 8 MiB for at least 96 MiB of
allocatable PMM memory, 4 MiB for at least 48 MiB, otherwise 2 MiB. The limit
is reduced if there is not enough free memory at startup; it can be disabled
on very low memory. Actual occupancy grows on demand, not all at boot.
At the normal QEMU `-m 128` the auto target is 8 MiB if memory is available.
The build-time setting `REDE_DISKCACHE_MIB` accepts `auto, 0, 1, 2, 4, 8, 16`.
It is included in the verified build source digest. No persistent Registry
setting or GUI configuration page is added in this project.

MSYS2 example (auto):

    python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16

Optional 16-MiB upper limit:

    export REDE_DISKCACHE_MIB=16
    python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16

Disable for an A/B measurement using `export REDE_DISKCACHE_MIB=0` and rebuild.
Restore auto with `unset REDE_DISKCACHE_MIB` and rebuild. Keep the environment
variable unchanged when subsequently packaging an existing boot image.

Debug port E9 prints the actual chosen limit at startup:

    DISKCACHE291 READY: LIMIT 8192 KiB, CLEAN PAGES, WRITE THROUGH

At normal power-off preparation and final teardown, the debug log includes
hits/misses (logical sector/block counts), LRU evictions, individually
invalidated sectors, resident/peak KiB, pressure reclaim count and
pressure-bypassed blocks. A partial batch miss counts its entire physical
request as missed. Explicit physical readback/pagefile bypasses are not
included in the pressure-bypass count. Counters are 32-bit and may wrap.

## Verified host evidence

`python -m unittest tests.test_project291 tests.test_native tests.test_stage250 tests.test_storage115.Storage115.test_real_supervisor_and_network tests.test_project287 tests.test_project288 tests.test_project289 tests.test_registry_recovery30 tests.test_vmm178 -v`

27 tests passed in this environment. The new tests exercise the production
cache and the production ATA PIO driver against its task-file model, including
the separately compiled legacy writer with actual coherence callback; ISO
reads use `iso_read55` with a synthetic medium. They check lazy allocation,
LRU, sector/drive isolation, partial misses, successful write and flush,
failed writes/flush/read, re-probe/remount, bypass, pressure, OOM, and teardown.
25 repeated warm 4-KiB ATA reads required zero additional hardware commands
(200 cache-served sectors). 25 repeated warm 4-KiB ISO reads required zero
additional device reads. These are operation counts, not elapsed times.

The native Stage-30 module linked successfully with Clang (135588 bytes code
of 196608; 240932 bytes BSS of 262144). The actual Stage-30 supervisor C/assembly
sources also linked with 16-MiB cache option and RDP=16 using generated PE
catalog fixture entries and real built kernel modules (188601 bytes at test
base 0x120000). No fixture executables or generated build artifacts are
included in the delivered source archive. The actual NASM kernel, complete
boot ISO and QEMU execution were not possible because NASM, QEMU and xorriso
are unavailable here. No actual wall-clock I/O performance claim is made.

## Limits and QEMU check

This is a read cache with synchronous write-through/invalidation, not a
write-back cache, read-ahead, DMA, asynchronous I/O, or disk scheduler. Cold
reads, compulsory writes, FAT metadata updates and commit flushes still cost
physical I/O. Removable media is intentionally not cached; do not hot-swap
or modify the mounted fixed IDE image or boot ISO while the guest is running.
The earlier ISO one-sector local cache remains; the global cache is for the
fixed mounted boot medium. A future removable-media extension must track
media generations and invalidate on removal/change.

For an A/B test use a disposable copy of the FAT32 disk image. Boot once
with cache=0 and once with auto or 16. Open the same directory repeatedly,
load the same large file/PE32 repeatedly, save a new file, shut down cleanly,
then compare output files and the FAT copies. Compare the debug counters and
wall-clock times. Cache startup messages and normal power-off statistics can
be captured with the existing QEMU debugcon log.
