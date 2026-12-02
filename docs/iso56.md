# ReactOS DE Stage 30 Fix 56: optical filesystem and D: API

## Build and ISO

Normal build (IDE/AHCI CD preferred, boot bundle fallback):

```sh
python build.py --stage 30 --native && python build_iso.py --stage 30
```

To require the optical filesystem to load the actual PE32 files from
`/DBASE/` rather than the boot bundle:

```sh
python build.py --stage 30 --native --iso-only && python build_iso.py --stage 30 --iso-only
```

The resulting ISO is `dist/reactos-de-stage30-iso-only.iso`. Stage 30 shell
ISO builds use Rock Ridge and Joliet extensions (`-R -J`).

### IDE / legacy ATAPI CD-ROM

```sh
qemu-system-i386 -m 128 -boot d \
  -drive file=dist/reactos-de-stage30-iso-only.iso,if=ide,index=2,media=cdrom,readonly=on \
  -drive file=userland-test.img,if=ide,index=1,format=raw \
  -debugcon file:iso56-ide.log -global isa-debugcon.iobase=0xe9
```

### SATA / AHCI CD-ROM (experimental guest test)

```sh
qemu-system-i386 -m 128 \
  -device ich9-ahci,id=ahci \
  -drive file=dist/reactos-de-stage30-iso-only.iso,if=none,id=cd56,media=cdrom,readonly=on \
  -device ide-cd,drive=cd56,bus=ahci.0,bootindex=1 \
  -drive file=userland-test.img,if=ide,index=1,format=raw \
  -debugcon file:iso56-ahci.log -global isa-debugcon.iobase=0xe9
```

Keep the writable FAT32 C: drive at primary IDE slave (index 1). Use a
separate test disk or a copy of existing data. The AHCI support is for optical
ATAPI devices only; it is not an AHCI hard-disk driver. Select the dBASE boot
mode. The intended (not yet guest-observed) log messages include:

```
SH54 LOAD /DBASE/SHELL32.EXE
SH56 AHCI CD OK
SH55 ISO9660 MOUNT OK
SH56 ROCK RIDGE
SH54 IMPORTS OK
SH54 RING3 READY
```

`SH56 AHCI CD OK` is expected only if the AHCI backend was used. A Joliet-only
CD instead logs `SH56 JOLIET`.

## Console commands

```
C:\>D:
D:\>DIR
D:\>CD DBASE
D:\DBASE>DIR *.DLL
D:\DBASE>TYPE D:\README.TXT
D:\DBASE>CD ..
D:\>C:
C:\>DIR D:\DBASE\*.EXE
```

The examples assume the referenced file exists; the built ISO does not
necessarily include README.TXT. Absolute D: paths work without changing the
current drive. Relative paths use the selected drive's current directory.
D: is read-only. File creation/deletion, format and write redirections are
not supported on the CD. Existing C: GUI dialogs remain unchanged.

## Public KERNEL32.DLL interface

Header: `src/userland/shell32/abi54.h`. Import library (MSVC COFF):
`dist/shell54/KERNEL32.lib`. The PE32 DLL exports these C-callable functions:

```c
uint32_t RedeCdStat(rede_cd56 *request);
uint32_t RedeCdRead(rede_cd56 *request);
uint32_t RedeCdNext(rede_cd56 *request);
```

These functions set the ABI version and operation and issue system call
`INT 80h`, EAX=`0x0144`, EBX=request virtual address. They return 0 on success
or `REDE54_ERR` (`0xffffffff`) on error. The structure is 544 bytes, with
32-bit fields and two 256-byte zero-terminated arrays. The kernel checks all
request and user-buffer mappings. No hardware ports or raw sector addresses
are exposed to applications.

* `path`: absolute `D:/...` or `D:\\...`, at most 255 bytes including the
  drive and separators but excluding NUL. Joliet names are UTF-8. Rock Ridge
  byte names are preserved. ASCII case-fold fallback is supported; complete
  Unicode case-folding/normalization is not implemented.
* `RedeCdStat`: `size` and `attr` describe the object; bit 0 is read-only,
  bit 4 is directory. No file handles are required in this initial API.
* `RedeCdRead`: input `offset` (file byte offset), `length` (0..4096), and
  `buffer` (32-bit writable user pointer). Output `result` gives bytes read,
  `size` the file size. Requests extending past EOF are shortened, a read at
  EOF returns 0, offset beyond EOF is rejected. Directories cannot be read as
  byte files. Repeated calls permit larger transfers.
* `RedeCdNext`: input `path` to a directory and `offset=0` initially. On
  success `result=1` provides `name`, `size`, `attr` and an advanced opaque
  byte-offset cursor. Keep `path` and returned `offset` for the next call.
  `result=0` means end of directory. Invalid entries/read failures return an
  error. Dot and parent records, relocated physical entries and unsupported
  special files are not exposed.

Example (freestanding i386 PE32 C application):

```c
#include "abi54.h"

uint32_t read_shell_header(unsigned char header[64])
{
    rede_cd56 r = {0};
    const char path[] = "D:/DBASE/SHELL32.EXE";
    for (unsigned i = 0; i < sizeof path; ++i)
        r.path[i] = path[i];
    if (RedeCdStat(&r) || (r.attr & 16))
        return REDE54_ERR;
    r.offset = 0;
    r.length = 64;
    r.buffer = (uint32_t)(uintptr_t)header;
    if (RedeCdRead(&r))
        return REDE54_ERR;
    return r.result;
}
```

The old FAT32 `RedeFsCall`, `RedeReadFile`, `RedeWriteFile` ABI remains
unchanged. This is a public ReactOS-DE-specific API, not the complete Windows
CreateFileW/ReadFile/CloseHandle interface. No D: write entry point exists.

## Validation and limitations

Host regression tests use generated ISO primary/Rock Ridge/Joliet trees with
checked extents, cross-block continuation areas, Japanese and German names,
private user page tables, EOF and invalid user pointers, actual PE32 imports
and DLL exports, and a simulated AHCI MMIO/DMA engine. They also exercise the
D: console path handling with API stubs and existing FAT32 console functions.
The real QEMU DMA/PCI and Ring-3 execution have not been tested; NASM, xorriso
and QEMU were unavailable here. The kernel-module builds are measured at the
standalone test base 0x110000; actual NASM kernel placement remains to verify.

Rock Ridge is a read-only subset: NM/CE/CL/RE and PX type checks; no complete
POSIX mode/UID/GID/time API, symbolic-link resolution, sparse files or device
nodes. Joliet is UCS-2BE to UTF-8 and does not implement full Unicode case
folding or supplementary-plane code points. Single-extent ISO volumes only,
2048-byte sectors, maximum 255-byte path/name buffers. CE chain bounded to
five areas of up to 4096 bytes each. No media-change/hotplug or multisession
support. AHCI requires a firmware-initialized active ATAPI link, DMA below
4 GiB, and uses one polling command slot. No AHCI disk writes or NCQ.
