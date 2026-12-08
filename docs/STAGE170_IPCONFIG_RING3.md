# Stage 170 - Separate IPCONFIG PE32 console applications

Baseline: Stage 169 source archive. Build stage remains 30.

## Build and ISO layout

| Caller | Build artifact in dist/shell54 | ISO path | Preferred image base |
| --- | --- | --- | --- |
| dBASE text shell / text console | IPCONFIG.EXE | /DBASE/IPCONFIG.EXE | 0x63100000 |
| Graphical DOS Prompt (CMD.EXE) | GIPCFG.EXE | /WIN32/APPS/NET/IPCONFIG.EXE | 0x63e00000 |

Both are separately linked i386 PE32 console-subsystem applications. The command
implementation remains shared in src/userland/netapps/ipconfig.c. Both use the
existing cooperative app_entry/RedeAppCall protocol and the KERNEL32 and WS2_32
DLLs. The kernel selects and verifies the image, launches the user process and
transports output; it does not implement IPCONFIG. Actual driver and network
services remain kernel responsibilities.

Stage 169 redirected text and graphical IPCONFIG invocations to the same
WIN32 ISO path. Stage 170 passes an explicit graphical flag at the two trusted
launch sites. Each image has its own manifest hash; switching the images or
requesting the graphical internal filename under /DBASE is rejected. USB root
storage continues to use the internal artifact names for its flat FAT layout.
The ISO builder rejects a missing IPCONFIG variant and checks both files on
ISO read-back. The old native IPCONFIG implementation is retained only for
host regression compatibility, excluded from freestanding compilation. The
legacy native fallback prints a message directing users to the Ring-3 consoles.
PING and FTP paths are unchanged.

## Build

    python build.py --stage 30 --native
    python build_iso.py --stage 30

Both consoles accept `ipconfig`, `ipconfig.exe`, `ipconfig /all`, and the existing
network application options. Serial log distinguishes the two paths with
`IPCONFIG170 RING3 LOAD /DBASE/IPCONFIG.EXE` or
`IPCONFIG170 RING3 LOAD /WIN32/APPS/NET/IPCONFIG.EXE`.

## Verification

- `python tools/build_shell54.py`: successful PE build, both images 7168 bytes.
- `python tools/build_boot_userland50.py --shell --base 0x11a540`: successful
  standalone supervisor build (103054 bytes; linker reported existing-style RWX
  LOAD-segment warning). This base is a test base, not a NASM-derived final base.
- `python -m unittest -v test_ipconfig170 test_desktop169.Stage169.test_network_iso_layout test_build160_fix2.Fix160_2.test_stage_ping_in_net_not_dbase test_build160_fix2.Fix160_2.test_real_iso_loader_and_hash`: 7 tests passed. Real PE bytes in synthetic ISO fixtures; both images load with correct DLL imports and user executable/nonwritable entry pages; swapped hashes rejected.
- `python -m unittest -v test_network92 test_dns113 test_network30 test_desktop169.Stage169.test_models`: 44 tests passed.
- Freestanding console_net.c compiled with GCC i386 and warnings-as-errors; no
  ipconfig implementation symbol or former DHCP status string in the object.
- NASM, QEMU and xorriso unavailable: no full boot image, actual ISO build or
  execution at CPL3 inside a guest was verified here. Rebuild before testing.
