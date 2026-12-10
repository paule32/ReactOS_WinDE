# Stage 124 - FTP window and storage latency

Based on the complete Stage 123 source archive. No compiled output shipped.

- Selected FTP user row: VGA attribute 0x2F (white on green).
- FTP Help always selects the FTP topic in the existing modeless cyan viewer;
  built-in fallback text covers missing/old MO catalogs.
- FTP title drag bounds: x=2-width through 80-2, y=1 through 25-2.
  The menu and status bar remain outside the draw and hit-test region.
  Off-screen field carets are suppressed.
- Text-module ATA PIO: bounded 16 million status polls for select, data and
  completion; one retry on read timeout only if status is ready and neither
  BSY, DRQ nor DF is asserted. No reset, write retry or automatic format.
- ATAPI and AHCI optical reads: raise 2 million poll budget to 16 million.
  AHCI refuses to release a DMA page if CI or SACT remain active after stop.
  The existing failed-device latch remains in place for unsafe outstanding DMA.
- FAT32 itself has no idle-expiration timer. These changes address plausible
  delayed hardware responses, not a confirmed guest idle failure. Poll counts
  are not calibrated seconds; an unresponsive device can block longer.
  No periodic disk keepalive, automatic remount or changes to USB transport.
  Legacy non-text-module ATA code unchanged to preserve its size budget.

Tests run: test_ftpui123 (geometry, restart, modeless, missing catalog);
ATA register model including delayed data, safe read retry and no retry while
busy; test_iso55.Iso55.test_atapi_port_state_machine and
 test_iso56.Iso56.test_ahci_packet_dma (delayed data and permanent failure);
 test_fat, test_ftp122, test_fat_mirror21 (16 tests).
Normal and packed PE32 shell builds succeeded; both bundles fit 128 KiB.
No complete ISO/kernel build or real QEMU idle test performed.
