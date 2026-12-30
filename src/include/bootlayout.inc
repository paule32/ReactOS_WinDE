; Shared NASM boot image layout. Keep boot_layout.py in sync.
; All ranges use an exclusive end. BIOS reads one sector at a time.
%ifndef REDE_BOOT_LAYOUT_INC
%define REDE_BOOT_LAYOUT_INC 1
%define KERNEL_LBA 17
%define DISK_SECTOR_BYTES 512
%define RAMDISK_SECTORS 64
%if STAGE >= 30
 %define KERNEL_SECTORS 416
 ; Project 294 boot fix: 448 KiB, ends at 0x170000, before RTL DMA.
 %define KERNEL_BYTES 0x70000
 %define KERNEL_BASE 0x100000
 %define TEXTUI_BASE 0x120000
 %define TEXTUI_STATE_BASE 0x55000000
 %define TEXTUI_STATE_END 0x55064000
 %define KERNEL_STAGE_BASE 0xc000
 %include "native_layout.inc"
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
%if STAGE < 30
 %define KERNEL_BASE 0x10000
 %define KERNEL_STAGE_BASE KERNEL_BASE
 %define RAMDISK_STAGE_BASE 0x20000
%endif
%define RAMDISK_BASE 0x20000
%if STAGE < 30
 %define NATIVE_LOAD_BASE 0x40000
 %define NATIVE_STAGE_BASE NATIVE_LOAD_BASE
 %define NATIVE_SECTORS 128
 %define NATIVE_CODE_END 0x50000
 %define NATIVE_BSS_BASE 0x50000
 %define NATIVE_BSS_END 0x70000
 %define NATIVE_STACK_TOP 0x78000
%endif
%define NATIVE_STAGE_END (NATIVE_STAGE_BASE + NATIVE_SECTORS * DISK_SECTOR_BYTES)
%define KERNEL_DISK_BYTES (KERNEL_SECTORS * DISK_SECTOR_BYTES)
%ifndef KERNEL_BYTES
 %define KERNEL_BYTES KERNEL_DISK_BYTES
%endif
%define KERNEL_END (KERNEL_BASE + KERNEL_BYTES)
%define KERNEL_STAGE_END (KERNEL_STAGE_BASE + KERNEL_DISK_BYTES)
%define RAMDISK_STAGE_END (RAMDISK_STAGE_BASE + RAMDISK_SECTORS * DISK_SECTOR_BYTES)
%define FAT_LBA (KERNEL_LBA + KERNEL_SECTORS)
%define NATIVE_LBA (FAT_LBA + RAMDISK_SECTORS)
%define NATIVE_END_LBA (NATIVE_LBA + NATIVE_SECTORS)
; Optional Amiga PNG follows native code; separate conventional-memory window.
%define AMIGA_PNG_LBA NATIVE_END_LBA
%define AMIGA_PNG_BASE 0x78000
%define AMIGA_PNG_END 0x98000
%define AMIGA_PNG_MAX (AMIGA_PNG_END-AMIGA_PNG_BASE-8)
%define AMIGA_PNG_MAGIC 0x474e5041
%define C64_ROM_BASE AMIGA_PNG_BASE
%define C64_ROM_LBA (AMIGA_PNG_LBA+(AMIGA_PNG_END-AMIGA_PNG_BASE)/512)
%define C64_ROM_BYTES 4096
%define C64_ROM_SECTORS 9
%define C64_ROM_MAGIC 0x52343643
%define SHELL54_LBA (C64_ROM_LBA+C64_ROM_SECTORS)
%define SHELL54_BASE 0x78000
%define SHELL54_LIMIT 0x98000
%define SHELL54_MAX (SHELL54_LIMIT-SHELL54_BASE)
%define BOOTCODEC223_LBA (SHELL54_LBA+SHELL54_MAX/512)
%define BOOTCODEC223_BASE 0xa000
%define BOOTCODEC223_SECTORS 16
%define BOOTCODEC223_BYTES (BOOTCODEC223_SECTORS*512)
%define BOOTCODEC223_WORKSPACE_BASE KERNEL_END
%define BOOTCODEC223_WORKSPACE_BYTES 0x4000
%define BOOTCODEC223_WORKSPACE_END (BOOTCODEC223_WORKSPACE_BASE+BOOTCODEC223_WORKSPACE_BYTES)
%ifdef NATIVE28
 %define BOOT_HIGH_END NATIVE_BSS_END
%else
 %ifdef PACK223
  %define BOOT_HIGH_END BOOTCODEC223_WORKSPACE_END
 %else
  %define BOOT_HIGH_END KERNEL_END
 %endif
%endif
%define NET235_LBA (BOOTCODEC223_LBA+BOOTCODEC223_SECTORS)
%define NET235_BASE SHELL54_LIMIT
%define NET235_SECTORS 56
%define NET235_END (NET235_BASE+NET235_SECTORS*512)
; On Amiga boot the early raster reuses the legacy PNG staging window.
%define AMIGA_LOGO_LBA (NET235_LBA+NET235_SECTORS)
%define AMIGA_LOGO_MAGIC 0x35363552 ; R565
<<<<<<< HEAD
%define BOOT_LOGO_PACKED_MAGIC 0x35365a52 ; RZ65
%define AMIGA_LOGO_W 800
%define AMIGA_LOGO_H 448
%define REACTOS_LOGO_LBA (AMIGA_LOGO_LBA+(AMIGA_PNG_END-AMIGA_PNG_BASE)/512)
%if REACTOS_LOGO_LBA+(AMIGA_PNG_END-AMIGA_PNG_BASE)/512 > 2880
 %error Boot logos exceed floppy geometry
=======
%define AMIGA_LOGO_W 800
%define AMIGA_LOGO_H 448
%if AMIGA_LOGO_LBA+(AMIGA_PNG_END-AMIGA_PNG_BASE)/512 > 2880
 %error Amiga boot logo exceeds floppy geometry
>>>>>>> 0fc014fceb9efeecdddac9ba69a2d352062515de
%endif
%if NET235_END > 0x9f000 || NET235_LBA+NET235_SECTORS > 2880
 %error SHELL32 boot bundle exceeds floppy geometry
%endif
%if STAGE >= 30
 ; Stage 30 uses separate BIOS staging and protected-mode execution ranges.
 %if KERNEL_STAGE_BASE < BOOTCODEC223_BASE+BOOTCODEC223_BYTES || KERNEL_STAGE_END > NATIVE_STAGE_BASE || KERNEL_STAGE_END > RAMDISK_STAGE_BASE
  %error Kernel staging overlaps bootloader or other BIOS payloads
 %endif
 %if RAMDISK_STAGE_BASE < NATIVE_STAGE_END || RAMDISK_STAGE_END > NATIVE_STACK_TOP
  %error FAT12 staging overlaps native code or stack
 %endif
 %if KERNEL_BASE < 0x100000 || BOOTCODEC223_WORKSPACE_END > 0x180000
  %error Kernel or boot decoder workspace overlaps low memory or DMA reservation
 %endif
 %if NATIVE_LOAD_BASE < 0x194000 || NATIVE_CODE_END != NATIVE_BSS_BASE || NATIVE_BSS_END > 0x210000 || NATIVE_CODE_END-NATIVE_LOAD_BASE != NATIVE_SECTORS*DISK_SECTOR_BYTES
  %error Native execution overlaps reserved DMA or PMM-managed pages
 %endif
 %if RAMDISK_STAGE_END > AMIGA_PNG_BASE
  %error Native staging overlaps retro or shell boot bundle
 %endif
 ; Registry ends at 0x31280; native staging starts at 0x40000.
 %if PMM_BITMAP_BASE < 0x32000 || PMM_OWNED_BASE < PMM_BITMAP_BASE + 0x2000 || PMM_OWNED_BASE + 0x2000 > 0x40000
  %error Stage 30 PMM layout overlaps reserved physical memory
 %endif
%else
 %if KERNEL_BYTES > 65536
  %error Legacy kernel exceeds the single 64 KiB BIOS load window
 %endif
%endif
%if C64_ROM_LBA+C64_ROM_SECTORS > 2880
 %error Boot payload exceeds floppy geometry
%endif
%endif
