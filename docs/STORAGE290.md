# Project 290 - FAT32/IDE I/O throughput

Base: ReactOS_DE_Stage254_Project289_Source.zip. Stage 30 build interface unchanged.

## Changes

* Routine C: attaches from the text shell and GUI reuse an already mounted fixed
  IDE volume (R54_MOUNT with REDE290_MOUNT_REUSE). An explicit MOUNT C: or
  diagnostic request still runs the original validation; the existing swap
  restrictions, format ticket, read-only lock and DOS handle generation remain
  in force. USB media generation checking is unchanged. The fixed disk must not
  be replaced or modified externally while the guest is running.
* The ATA PIO driver now submits ordinary READ SECTORS/WRITE SECTORS with a
  count of up to eight, even when READ/WRITE MULTIPLE is not active. It waits
  separately for every DRQ phase and final completion. Existing enabled
  MULTIPLE mode remains available. A committed batch issues one FLUSH CACHE;
  errors in any phase or in the flush are returned, never retried as writes.
* The supervisor FAT data path submits up to eight full sectors within the
  current cluster as a batch, for native ATA only. Other drivers use the
  existing sector interface. INT 21h file I/O transfers in chunks up to 4 KiB.
  The whole-file STORE path retains temporary-file publication, readback and
  mirrored FAT durability ordering. Unlinked zero-fill allocations may stage
  sectors and flush the run before publishing FAT entries.
* FAT walks use a private one-sector cache for allocation searches, file
  transfers, growth scans and paging chain snapshots. No cache is retained
  across a FAT mutation. Contiguous verified read extents are combined, and
  fragmented links are followed explicitly. Aligned full-sector reads avoid
  the intermediate copy.

## Host evidence

* Fixed IDE test volume: 550 sectors per FAT. Full mount = 1102 sector reads;
  routine cached attach = 0 sector reads and no IDENTIFY. Explicit mount and
  format/write-lock behavior remain tested.
* ATA register model, 4096 bytes without MULTIPLE: 8 -> 1 read commands;
  8 -> 1 data-write commands plus one commit flush. The original bulk path
  already avoided per-sector flushes; the new ordinary file transfer path now
  batches aligned full sectors within a cluster as well. Mid-transfer and
  flush errors tested. Actual FAT-to-ATA 4096-byte round trip tested.
* 200 one-sector clusters: a full sequential read needs 199 FAT link-sector
  reads before caching and 2 afterwards (data reads are separate). Extent
  visitor emits 128 and 72 sectors instead of 200 calls. Fragmented chain,
  partial last sector and truncated chain checked.
* Existing Paint verified-store, DOS21, PE32 EXEC, FAT and registry tests
  exercised. Clang compiled the modified freestanding i386 supervisor units,
  FAT32 PE32 module, text shell and fsproxy objects with -Werror.

## Limitations

The numbers are operation counts from host models, not elapsed times or QEMU
benchmarks. No asynchronous write-back, new DMA driver, or ISO/ATAPI batching
is introduced. The single-sector metadata transactions and all necessary
commit flushes remain. Small fragmented I/O, CD/DVD reads and USB storage can
still be slow. The actual NASM/ISO build and QEMU execution were not possible
in this environment. No file-system format or public request structure changed.

## Build

    python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16

Run host tests:

    python -m unittest tests.test_native tests.test_stage250 tests.test_storage115.Storage115.test_real_supervisor_and_network tests.test_project287 tests.test_project288 tests.test_project289 tests.test_registry_recovery30 -v

For QEMU validation: compare the time needed to open the same directory,
read a large existing file and save a new large file on C: on both builds;
use a copy of the FAT32 image and compare the file contents after shutdown.
