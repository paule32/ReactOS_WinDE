%define BI 0x4000
%define BI_MAGIC 0x32454452
%if STAGE >= 30
%define BI_SIZE 44
%else
%define BI_SIZE 40
%endif
%define BI_COUNT 8
%define BI_MAP 12
%define BI_VIDEO 16
%define BI_FB 20
%define BI_PITCH 24
%define BI_WIDTH 28
%define BI_HEIGHT 32
%define BI_DRIVE 36
%define BI_TARGET 40
; Optional Stage 219 VBE descriptor immediately after the unchanged ABI.
%define BI_GUI219_FB 44
%define BI_GUI219_MAGIC 48
%define GUI219_MAGIC 0x39313247
; Optional loader splash handoff after the firmware font pointer at offset 52.
%define BI_AMIGA_SPLASH 56
%define AMIGA_SPLASH_MAGIC 0x474f4c41
%define BOOT_TARGET_TEXTUI 1
%define BOOT_TARGET_DESKTOP 2
%define BOOT_TARGET_C64 3
%define BOOT_TARGET_AMIGA 4
; VBE/DDC base block, below the CP437 font handoff at 0x47fc.
%define BI_EDID 0x4500
%define MAP 0x5000
%define KERNEL KERNEL_BASE
