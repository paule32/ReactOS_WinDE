OUTPUT_FORMAT(elf32-i386)
ENTRY(rede_native_api)
SECTIONS {
  . = 0x40000;
  .native_api : { KEEP(*(.native_api)) }
  .text : { *(.text*) }
  .rodata : { *(.rodata*) }
  .data : { *(.data*) }
  ASSERT(. <= 0x50000, "native module exceeds 64 KiB load region")
  . = 0x50000;
  .bss (NOLOAD) : { *(.bss*) *(COMMON) }
  ASSERT(. <= 0x70000, "native BSS exceeds 128 KiB")
  /DISCARD/ : { *(.comment*) *(.note*) *(.eh_frame*) }
}
