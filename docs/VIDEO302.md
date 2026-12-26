# Stage 255 / Project 302 - PCI video discovery

The existing VESA RGB565 boot framebuffer, compositor, dirty rectangles and RDP remain unchanged. The new kernel NASM manager enumerates PCI class 03 devices after HAL initialization. It records BDF, vendor/device, class/revision, candidate driver ID and six raw BAR values. Invalid BAR slots are represented by FFFFFFFF. Raw BARs are not sizes or mapped addresses; 64-bit BAR pairs are not decoded yet. The candidate ID does not imply a driver is loaded. The existing HAL already provides read-only pci_get_bar.

Internal API: video255_scan, video255_get_adapter (EAX index, EAX record pointer, CF on invalid index). Records are 40 bytes. Discovery is boot-only. No PCI configuration writes, no mode changes, no new DMA or MMIO mappings. Unknown adapters remain visible with candidate ID zero. The PCI inventory is limited to 64 devices; its overflow counter remains available.

Build as before: python build.py --stage 30 --native --pack-pe; python build_iso.py --stage 30. Debug marker: VIDEO255 PCI DISPLAY SCAN COMPLETE. Try -vga std first. Other adapters may not support the existing boot VESA mode. Next: versioned PE32 Ring-0 driver ABI, resource mapping and Bochs driver; not implemented in this stage.

Validation: source integration only; NASM/QEMU and external resource archive unavailable in the authoring environment.
