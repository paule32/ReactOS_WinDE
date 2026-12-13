# Stage 220: graphics preflight, autosave and kernel image budget

Basis: complete source archive ReactOS_DE_Stage219.zip. No diskimage migration
or change to HIVESA.R32/HIVESB.R32 is required. Build kernel and PE applications
from the same source revision with `python build.py --stage 30 --native &&
python build_iso.py --stage 30` (on one shell command line).

## Kernel layout

The reported Stage 219 build has a 129776-byte NASM prefix, at physical
0x100000, followed by a supervisor at 0x11faf0. The reported supervisor length
133973 exceeds the remaining 132368 bytes by 1605 bytes. The relocated image
now occupies [0x100000, 0x150000), 327680 bytes. PMM reserves the low physical
range up through NATIVE_BSS_END, and RTL8139 DMA still begins at 0x180000.
The KCP2 expanded-image maximum, NASM KERNEL_BYTES and Python layout agree.
The 384-sector compressed slot, conventional memory staging and all LBAs are
unchanged. Compression and the disk capacity are still checked by the builder.

## Graphics probe

The real-mode loader queries INT 10h AX=4F01h, CX=114h before loading the
kernel, checks success, supported graphics/LFB bits, dimensions, RGB565 masks,
16bpp direct-color model, pitch and non-overflowing framebuffer range. All
three graphics boot choices require this mode. If it is unavailable, the
menu draws them with VGA attribute 18h and prevents direct numeric selection
or arrow navigation. If setting the mode fails at launch, the menu falls back
to the text option and disables the three choices for this boot session.

The live GUI transition is narrower than a BIOS graphics boot: exact 1600-byte
pitch, aligned and bounded high LFB, QEMU/Bochs standard VGA PCI identity/BAR,
DISPI version and inactive graphics mode. The supervisor reports this capability
via the existing SHELL32 INIT argument c. The disabled menu uses the standard
78h attribute, and both mouse and keyboard dispatch respect enabled(). The
hardware check is repeated at the actual transition. A reported hardware failure
disables Start GUI Desktop for the remainder of the shell session. An ordinary
busy or resources error does not disable it.

This is capability detection for the currently implemented VGA/VBE path, not a
universal video-driver framework. The text environment still requires the
existing B8000 color-text console; MDA/Hercules B0000 support is not added.

## Save before switching

EDIT.EXE returns GUI_EDIT_DIRTY220 based on its existing saved revision/content
comparison. This flag is accepted by the kernel RPC validator. The UI will not
attempt a transition when the capability is absent. Other active applications
must be closed normally, since their individual edit/commit protocols vary.
For all open EDIT.EXE windows, the shell requests the existing checked save
path for modified documents, bypassing only the key-repeat debounce. No editors
are intentionally closed until every modified document has successfully saved.
The existing FAT temporary-file and replacement path is reused. Unnamed, CD-ROM
or conflicting new files require Save As; after saving, select Start GUI Desktop
again. Cancelling Save As leaves the document in place. A save error aborts the
transition; already saved documents remain saved. A regular disk-write error
retains the editor and its buffer. Once all documents are clean, the shell
closes them and requests the existing supervisor handoff. The supervisor still
rejects active FTP, paging, format operations and live child processes. If it
rejects a transition after editors have closed, their documents are on disk.
This does not make FAT replacement power-failure atomic or recover crashed
processes. Unsaved settings in other applications must be committed using their
own UI before closing. The existing text clipboard reset remains unchanged.

## Verification

- Actual PE32 build with clang/lld-link: successful.
- Actual 32-bit supervisor build (GCC/ELF i386) at 0x11faf0: 137897 bytes,
  60007 bytes remain in the expanded region; existing RWX linker warning.
- 21 selected unittest cases: 19 passed, 2 skipped (NASM absent; legacy
  uncompressed relocation harness not applicable). Tests include the host
  translation of the actual BIOS query (11 cases), boot menu disabled
  navigation, seven shell display modes, Save As, two dirty documents,
  failed FAT write preservation, KCP2 decoder, layout, large EDIT.EXE buffers
  and VGA register rollback. The tested packer example uses a synthetic prefix,
  not the actual NASM kernel. The baseline reference-file checksum test in
  test_boot2_menu.py also fails against unchanged Stage 219 reference bytes;
  it is not included in the 21 selected cases and was not changed to force a pass.
- NASM and QEMU are not installed in the current test environment. Full
  assembly, actual packed boot-image size, ISO build and hardware/guest boot
  have not been verified. This is a source release, not a tested boot image.
