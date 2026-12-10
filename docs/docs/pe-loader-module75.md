# PE loader kernel component

The existing boot supervisor was already an ELF-linked privileged binary appended
at the aligned end of the NASM kernel. Its PE loader was linked as ordinary
individual object files. The loader remains trusted ring-0 code, not a PE32 DLL.

`tools/build_boot_userland50.py` now partially links `pe40.o`, `dll42.o` and
`loader50.o` as `pe_loader.kmod.o` (ELF32/i386 ET_REL), then resolves its imports
against the supervisor at the final boot-image link. The loader's retained sections
are placed in the final `.pe_loader` output section. The build extracts:

- `supervisor.kmod.bin`: the supervisor without the PE loader section;
- `pe_loader.kmod.bin`: the linked PE loader section;
- `pe_loader.kmod.map`: component load addresses and byte lengths;
- `boot50.bin`: the combined image with the original ULB5 entry header.

The build checks byte-for-byte reconstruction, including any alignment padding.
This preserves the current boot ABI and compressed kernel format, and applies to
both the shell and ring-3 boot selftest. The binary loader component is fixed at
the final link address, so it is not a dynamically loadable/unloadable driver.
The bootloader still loads the combined kernel image. Separate boot-media loading,
a relocator/module resolver, and independent page-permission enforcement remain
future work. The separation does not reduce total resident kernel size.
