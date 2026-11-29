OUTPUT_FORMAT(elf32-i386)
ENTRY(ping_entry)
SECTIONS {
 . = 0x54621000;
 .text : { KEEP(*(.text.entry)) *(.text*) *(.rodata*) }
 .data : { *(.data*) }
 .bss : { *(.bss*) *(COMMON) }
 ASSERT(SIZEOF(.text) <= 4096, "PING text exceeds one page")
 ASSERT(SIZEOF(.data) == 0 && SIZEOF(.bss) == 0, "PING requires no global data")
 /DISCARD/ : { *(.comment*) *(.note*) *(.eh_frame*) }
}
