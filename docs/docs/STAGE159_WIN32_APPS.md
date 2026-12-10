# Stage 159: separate Win32 applications (incremental migration)

Base: Stage 158. The text-mode `/DBASE/EDIT.EXE` source remains unchanged.
The graphical editor is a new PE32 Windows-subsystem program, built as GEDIT.EXE
and installed as `/WIN32/APPS/EDIT.EXE`. SETTINGS.EXE and HELP.EXE use the same
private serialized process protocol. Each window launches its own PE loader,
process and address space. The supervisor validates presentation snapshots and
reaps processes on close. Window rendering and existing menu/dialog hit-testing
remain in the kernel; this is not yet a general Win32 GUI API or preemptive
multi-process GUI. Existing desktop/Explorer/DOS/Window 2/font viewer/calculator
clients remain kernel-side. Normal SHELL54 builds omit the old editor model;
legacy builds retain the Stage158 fallback. Requires a complete rebuild.

## Resources and launch

ISO: `/WIN32/APPS/{EDIT,SETTINGS,HELP}.EXE`, `/WIN32/FONTS`, `/WIN32/ICONS`,
`/WIN32/HELP/{NETWORK,EDITOR}.HTM`. The source resource directories remain
`data/fonts`, `data/icons`, `data/help`. No proprietary fonts bundled.
DOS Prompt accepts EDIT, EDIT.EXE, SETTINGS, SETTINGS.EXE, HELP.EXE. HELP without
extension remains the console command. These are explicit dispatch aliases,
not an arbitrary executable search path. The dBASE editor remains separate.

## Editor

Document memory lives in the process heap and grows on demand, subject to
virtual-address-space and available memory. The 4095-byte view is a rendering
snapshot, not a document cap. The current heap virtual window is 352 MiB;
contiguous allocation, file size and FAT32 limits can reduce the actual maximum.
Cursor line:column is one-based; wheel scrolls three visual rows per notch.
Layout currently scans the document, so very large documents are not yet
optimized. File dialog retains C: FAT32, short names and nontransactional
writes. Save gate, unsaved confirmation, and failure retention are preserved.

## Settings and help

Settings opens two network adapter icons; double click opens the associated
IPv4 dialog, with IP/mask/gateway/primary and secondary DNS and Automatic.
Automatic disables field editing; OK submits the config, Cancel discards the
local draft. Manual input accepts digits/dots, backspace, Ctrl+A, Tab. Existing
single-default-gateway rule remains. Changes are live, not persisted across
reboots. Secondary DNS is stored; minimal resolver does not yet implement
full secondary fallback. Help opens a separate process with a restricted local
HTML text reader (headings/paragraphs/line breaks; 12 lines per topic), not a
browser or a complete HTML layout engine. No JavaScript or remote content.

## Verification

37 targeted host tests passed (test_panel159, test_editor159, test_desktop156,
test_desktop157, test_desktop158, test_desktop155, test_wdm153, test_compositor,
test_network_ui121). Actual C editor model tested with 10,000 characters, chunked
file I/O, allocation and I/O failure, independent state. Settings/help models
used mock syscalls; existing NIC backend tests ran with native and full resolver.
PE32 build succeeded, native i386 code 70812 bytes / BSS 120612 bytes, supervisor
94830 bytes at test base 0x116000. No NASM/xorriso/QEMU available, so new ASM
integration, real ISO boot, Ring3 execution, disk/network interaction and actual
GUI timing remain unverified. No GitHub changes.
