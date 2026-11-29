; Shared NASM boot image layout. Keep boot_layout.py in sync.
; All ranges use an exclusive end. BIOS reads one sector at a time.
%ifndef REDE_BOOT_LAYOUT_INC
%define REDE_BOOT_LAYOUT_INC 1
%define KERNEL_LBA 17
%define DISK_SECTOR_BYTES 512
%define RAMDISK_SECTORS 64
%define NATIVE_SECTORS 128
%if STAGE >= 30
 %define KERNEL_SECTORS 128
 %define PMM_BITMAP_BASE 0x32000
 %define PMM_OWNED_BASE 0x34000
%elif STAGE >= 28
 %define KERNEL_SECTORS 96
 %define PMM_BITMAP_BASE 0x1c000
 %define PMM_OWNED_BASE 0x1e000
%elif STAGE >= 23
 %define KERNEL_SECTORS 80
 %define PMM_BITMAP_BASE 0x1a000
 %define PMM_OWNED_BASE 0x1c000
%elif STAGE >= 16
 %define KERNEL_SECTORS 64
 %define PMM_BITMAP_BASE 0x18000
 %define PMM_OWNED_BASE 0x1a000
%elif STAGE >= 9
 %define KERNEL_SECTORS 48
 %define PMM_BITMAP_BASE 0x16000
 %define PMM_OWNED_BASE 0x18000
%elif STAGE >= 6
 %define KERNEL_SECTORS 32
 %define PMM_BITMAP_BASE 0x16000
 %define PMM_OWNED_BASE 0x18000
%else
 %define KERNEL_SECTORS 16
 %define PMM_BITMAP_BASE 0x12000
 %define PMM_OWNED_BASE 0x14000
%endif
%define KERNEL_BYTES (KERNEL_SECTORS * DISK_SECTOR_BYTES)
%define FAT_LBA (KERNEL_LBA + KERNEL_SECTORS)
%define NATIVE_LBA (FAT_LBA + RAMDISK_SECTORS)
%define NATIVE_END_LBA (NATIVE_LBA + NATIVE_SECTORS)
; Optional Amiga PNG follows native code; separate conventional-memory window.
%define AMIGA_PNG_LBA NATIVE_END_LBA
%define AMIGA_PNG_BASE 0x78000
%define AMIGA_PNG_END 0x98000
%define AMIGA_PNG_MAX (AMIGA_PNG_END-AMIGA_PNG_BASE-8)
%define AMIGA_PNG_MAGIC 0x474e5041
%if KERNEL_BYTES > 65536
 %error Kernel exceeds the single 64 KiB BIOS load window
%endif
%if STAGE >= 30
 ; Registry ends at 0x31280; native C load starts at 0x40000.
 %if PMM_BITMAP_BASE < 0x32000 || PMM_OWNED_BASE < PMM_BITMAP_BASE + 0x2000 || PMM_OWNED_BASE + 0x2000 > 0x40000
  %error Stage 30 PMM layout overlaps reserved physical memory
 %endif
%endif
%endif
