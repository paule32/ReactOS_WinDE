# Project 299 - Full-section PE32 compression

Stage 313 uses PE361 by default. It includes a single DEFLATE stream per
application or DLL and still accepts the historical PE299 format described
below. The existing `--pack-pe` and standalone packer commands use PE361.

Base: Project 298 / Stage 254. The normal Stage 30 build option `--pack-pe`
now uses P299. This is a private ReactOS DE transport format, not a Windows
portable compression wrapper or an encryption mechanism.

## What is compressed

All nonempty raw sections of every linked runtime PE32 image in the explicit
shell build list: EXE, DLL (including CABINET.DLL and GMP32.DLL), WINSPOOL.DRV,
all network variants, RDPSRV.EXE when RDP is enabled, and the four import-free
DOS21/TSR samples. The intermediate Amiga WDM.DLL is also packed after linking.
The separately generated native recovery dist/ping.exe is packed too. An
identical older plain recovery PING already installed on C: remains usable.
No automatic rewriting of existing executables on a user's disk is performed.

P299 packs `.text`, `.rdata`, `.data`, `.idata`, `.reloc` and any other raw
section accepted by the current PE32 mapper, not just a list of section names.
Imports, exports, IAT, string constants, tables and initialized padding are
part of those compressed packets. BSS with no file bytes needs no packet.
PE headers, section names and their directory RVAs, MZ/PE signatures and DOS
stub remain readable. Compression cannot guarantee that no recognizable byte
pattern appears, and tiny/incompressible sections may occupy the same number
of aligned disk bytes or grow. The kernel module/driver loader and the legacy
FAT12 boot selftest fixtures intentionally retain their old raw representation:
the latter depend on exact offsets and are not ordinary shell applications.
Host executables and third-party Windows binaries are not modified.

## Transport and load order

* The reserved PE32 `Win32VersionValue` (optional header offset 52) is P299
  (`0x39393250`, little-endian bytes P299). Ordinary PE files use zero.
* Every raw section consists of one `KCD3` packet: LE magic, decoded size,
  stored size including the 16-byte header, FNV-1a checksum of decoded bytes,
  then a raw DEFLATE stream and zero padding to FileAlignment.
* The original VirtualSize, RVA, section flags, EntryPoint, image base,
  SizeOfImage and data directory RVAs remain unchanged. Disk raw pointers and
  lengths describe the compressed packets. Mapping reconstructs the logical
  raw sizes and canonical raw offsets in the in-memory header and clears P299.
* The parser checks disk bounds, logical image bounds, alignment and section
  overlap using the correct (disk or decoded) lengths. The decoder verifies
  exact output size, stream termination and checksum before relocations.
* The kernel mapper restores every section, including `.reloc`, then applies
  the usual HIGHLOW relocations, then the existing import/export binder runs.
  The existing per-section RX/RW page permissions remain unchanged.
* No extra `.loader`, `.packed` or `.scratch` section; no injected CABINET
  import. CABINET.DLL can itself be packed without a bootstrap dependency.
  The legacy v1-v3 CABINET reader remains supported; old legacy executable
  loaders that cannot decode P299 reject it instead of executing packets.
* Cooperative system binaries are still hashed after packing. The standalone
  import-free loader uses its existing unregistered execution policy and can
  map P299 without adding a SHA-256 entry or importing CABINET.DLL.

The P299 packer deliberately rejects unsupported PE directories (TLS, resource
and signature directories, etc.), PE64, COFF symbols and nonzero overlays.
The current runtime supports IA-32 PE32, not arbitrary Microsoft Windows PE
programs. Use the complete matching kernel and PE loader when rebuilding.

## Build and standalone packer

```sh
export REDE_DISKCACHE_MIB=16
python build_iso.py --stage 30 --pack-pe --pack-kernel=lzma --pack-native=lzma --rebuild --rdp 16
python tools/pack_pe120.py HELLO.EXE HELLO_P.EXE
python tools/pack_pe120.py MYLIB.DLL MYLIB_P.DLL
```

Without `--pack-pe` the normal build emits plain PE32 files. The standalone
packer requires a separate target path; the optional `--legacy` CLI switch
produces the historical CABINET wrapper (no .reloc compression).

## Verification

Host build with clang/lld-link and RDP16, GMP from the checked-in NASM source
translated to LLVM assembly solely for testing (NASM unavailable). 109 shell
artifacts including the intermediate Amiga DLL and WINSPOOL.DRV were packed:
2,355,200 -> 1,511,424 bytes. The actual C PE mapper restored all 109 images at
preferred bases and all 103 relocatable images at different bases (212 maps).
Each original section and relocation result matched the uncompressed image.
The recovery bundle was verified at 103,914 bytes (limit 131,072 bytes).
RDPSRV.EXE: plain 271,872; legacy PE244 209,920; P299 166,912 bytes. Its .reloc
raw disk span decreased from 12,800 to 10,752 bytes (packet 10,250 bytes).
The exact size depends on the linker version and generated RDP configuration.

Six new automated tests cover all sections, real C import binding, relocation,
unusual and incompressible sections, malformed packets, all-or-none validation
before packing a directory, and native recovery PING. Another 19 tests passed
for the old CABINET format, GMP, unregistered EXEC (plain and P299), and PING.
Native module and PE-loader KMOD compiled and linked; supervisor with RDP16,
GMP and USB using the actual packed catalog linked at the test base 0x124ea0
(227,496 bytes). Native image 133,196 bytes, BSS 242,556 bytes. The actual
NASM kernel, full ISO build, BIOS compression limit and QEMU runtime are not
verified here; NASM, xorriso and QEMU are unavailable.

```sh
python -m unittest tests.test_project299 tests.test_project286.PackedGmp32 tests.test_project289 tests.test_ping_pe30 tests.test_cabinet120 -v
```
