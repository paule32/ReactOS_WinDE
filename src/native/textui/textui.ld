OUTPUT_FORMAT(elf32-i386)
ENTRY(rede_textui_api)
SECTIONS {
 . = 0x120000;
 .textui_api : { KEEP(*(.textui_api)) }
 .text : { *(.text*) }
 .rodata : { *(.rodata*) }
 .data : { *(.data*) }
 ASSERT(. <= 0x130000, "text UI code exceeds 64 KiB kernel subregion")
 . = 0x55000000;
 .bss (NOLOAD) : { *(.bss*) *(COMMON) }
 ASSERT(. <= 0x55064000, "text UI state exceeds 400 KiB virtual region")
 /DISCARD/ : { *(.comment*) *(.note*) *(.eh_frame*) }
}
