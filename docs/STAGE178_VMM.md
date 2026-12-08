# Stage 178: on-demand supervisor virtual heap

Based on the full Stage 177 source archive. Build selector remains Stage 30.

## Memory layout

The existing IA-32 non-PAE PMM and VMM (4 KiB pages), process-specific page
directories, private Ring-3 VirtualAlloc/VirtualFree and optional Stage 144
PAGEFILE.SYS are retained. The new implementation concerns the shared,
nonpageable supervisor arena at 0x56000000..0x56400000 (exclusive end).
Previously the supervisor reserved and physically backed 2 MiB at startup.
Now it reserves 4 MiB of virtual addresses with one stable supervisor PDE,
initially commits 64 KiB (16 data pages plus one page table), grows on allocation
in 4 KiB steps and returns complete free tail pages to the PMM on release.
Adjacent free blocks coalesce. Allocation failure rolls back all pages newly
obtained during that growth, preserving old allocations and contents. New
physical pages are zeroed via the supervisor identity mapping. A released
internal hole can be reused; only the trailing free range is decommitted.
The shared PDE remains stable across existing user address spaces; the PTE
changes are supervisor-only. Callers must run on the supervisor directory with
user contexts suspended, as in the previous boot allocator. This is not a
fault-driven or swappable kernel heap, nor an SMP allocator. The separate
assembly bootstrap kmalloc arena remains 64 KiB. Existing Ring-3 pagefile
logic is unchanged; MEM /S, /SWAP and /SWAPOFF are the existing controls in
supported consoles, not new AmigaShell commands.

The native BSS reservation is now 256 KiB at 0x1d0000..0x210000. The PMM
reserves everything below the exclusive BSS end for Stage 30, including
contiguous DMA allocations. Generated C/NASM/linker layouts, E820 bounds and
host regression fixtures agree. Code/staging reservation remains 192 KiB.
No on-disk enlargement of the native code image follows from the BSS change.

## Amiga Workbench

- Ten ADF mount slots DF0: through DF9:, existing-image selection and
  first-free allocation. All ten slots use independent labels, desktop icon
  offsets, hit-test geometry, and existing per-window drive associations.
- Delete (menu or Del) opens a modal confirmation for all selected objects,
  including recursive drawers. Ok or Enter dispatches the existing FILEOP
  request, Cancel or Escape dismisses it without file-system writes. A low
  Workbench viewport cannot display the dialog; move the screen up first.
- Existing OFS functionality and FORMAT no-overwrite check remain unchanged.
- Persistent genuine Amiga .info sidecars and HDF/HD0..HD9 support are NOT
  implemented in this release. They require separate tested on-disk metadata
  and larger-volume filesystem/bitmap handling. No renamed ADF is advertised
  as an HDF.

## Verification

`python -m unittest -v test_vmm178 test_native_layout119 test_amiga177 test_boot_layout`
10 passed, 2 skipped (NASM absent; older host relocation harness unsupported).
The new allocator host harness exercises the production allocator code with
emulated page tables and protected host pages (not actual CPU CR3 switching).
The Workbench integration test uses actual FAT32/OFS data services, ten mounted
images, a full-table mount rejection, and nested-delete Cancel/Ok actions.
Clang i386 native build and supervisor link at test address 0x11e000 succeeded.
Native image 76740/196608 bytes; BSS 158304/262144 bytes. Supervisor 105882 bytes.
Known RWX linker warnings remain. Additional Amiga/loader/memory tests passed;
a long combined suite timed out, and the legacy userland50 auto-load test failed
identically on Stage 177 and Stage 178. No full QEMU, NASM, or ISO build was run.
