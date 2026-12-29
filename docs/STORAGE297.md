# Project 297 - NC32 writing and mapped Amiga storage

Basis: Stage 254, Project 296. This is an incremental source update.

## NC32 (both PE32 variants)

- C: is the fixed FAT32 carrier; D: is read-only ISO9660. E: through Z: select
  an available removable FAT32 volume from the existing USB service (the
  current controller/media manager determines which letters are available).
- F4 rename (8.3, same directory); F5 copy file to the other panel; F6 move file
  to the other panel; F8 delete file or empty directory. Enter confirms,
  Escape cancels. No overwrite of an existing destination. F3 remains the viewer.
- The two panels can select different drives or different directories.
- Copy uses an exclusive temporary file in the destination directory,
  4096-byte blocks with read-back byte comparison and size validation, then
  a no-replace FAT rename. Move deletes the original only after publication.
  A deletion failure is reported as a successful copy with source retained.
  Failure cleanup attempts to delete only the temporary file. This is not a
  journaled transaction or a guarantee against sudden power loss.
- USB requests pin the media-generation token. Refresh does not automatically
  attach to a replacement disk; explicitly select its drive letter again.
  Read-only or disconnected devices reject writes. Read-back is through the
  filesystem and can use existing disk caches, not a physical surface test.
- Directory rename and removal of empty directories are implemented. Recursive
  directory copying/moving in NC32, multi-selection and long FAT filenames
  are not implemented. Transfers are synchronous; there is no progress dialog.

## Amiga storage namespace

All Amiga image I/O uses ordinary bounded FAT file operations on C: with the
fixed packed directory `AMIGA      /ADF        /`. The virtual namespace
`/AMIGA/ADF` corresponds to `C:\AMIGA\ADF` on the writable carrier, not the
read-only ISO directory. FORMAT creates those directories on demand. The tool
never uses raw-volume format, ATA sector writes or USB raw writes. The FAT32
carrier must already be formatted. Existing legacy root-level ADF files are not
moved automatically; copy them into the new directory, then mount them.

| Virtual drive | Default image | Format |
| --- | --- | --- |
| DF0: - DF9: | DF0.ADF - DF9.ADF | 880 KiB OFS (optional FFS) |
| HD0: - HD9: | HD0.HDF - HD9.HDF | 16 MiB FFS by default; 2-32 MiB selectable |

Mount accepts standard 880 KiB and 1760 KiB uncompressed floppy images,
and flat 2-32 MiB AmigaDOS hardfiles with 512-byte blocks. Filesystems are
DOS\0 (OFS) and DOS\1 (FFS), with multiple bitmap blocks (up to 17), file
extension blocks, checksums, checked block bounds and directory traversal.
OFS and FFS can be copied between one another. Existing Workbench file
operations are retained. The driver supports directory creation/listing,
file reading/creation, subtree copy and removal, and image free-space reporting.

Examples in the Amiga shell:

```text
FORMAT DF0:
FORMAT HD0: 16 FFS
FORMAT HD1: 32 OFS
MOUNT /AMIGA/ADF/DF0.ADF
MOUNT /AMIGA/ADF/HD0.HDF
MKDIR HD0:/Tools
IMPORT C:\HELLO.BIN HD0:/Tools/Hello
EXPORT HD0:/Tools/Hello C:\OUT.BIN
COPY HD0:/Tools/Hello DF0:/
MOVE DF0:/Hello HD0:/
DELETE HD0:/Hello
DIR HD0:
FORMAT DF0: ERASE
```

`FORMAT DF0:` creates a new image only; existing images are refused unless
ERASE is explicitly supplied. ERASE requires a valid existing image, preserves
its geometry and filesystem type, builds a separate temporary image, validates
it, and replaces only the named image. It requires sufficient free space for
both images. Interrupted formatting of a new image may leave an incomplete
image file. The carrier has no journaling, so take backups before formatting.
`FORMAT C:` and paths escaping the image directory are rejected in the Amiga
shell; the existing unrelated dBASE FAT32 formatting command is unchanged.

IMPORT and EXPORT transfer between an ordinary C: 8.3 file outside the image
namespace and a file inside an Amiga image. They do not overwrite existing
files. COPY/MOVE/DELETE operate inside mounted images, including cross-image
transfers. Shell arguments with embedded whitespace are not yet supported.

## Limitations

No physical Amiga floppy-controller driver, raw Amiga hard-disk access,
RDB-partitioned hardfiles, compressed ADZ/DMS, international or directory-cache
DOS variants, long FAT names, Amiga hard links, journaled recovery or full
AmigaOS boot emulation. The ADF driver runs in the existing Ring-3 Amiga tool
architecture, not as a new raw block driver. 32 MiB is the current hardfile
limit. Compatibility with external AmigaOS/emulator implementations has not
been tested. USB writes use the existing supported removable-media service,
not a new USB controller implementation. The Amiga images reside on C:, not USB.

## Validation

- `python -m unittest tests.test_project297 -v`: three new host integration tests
  (real FAT32/USB service with simulated media; real FAT32 carrier with ADF/HDF
  image creation/reformat, sentinel data and import/export; in-memory OFS/FFS
  round trip of 2.2 MB and 32 MiB geometry). All passed.
- Existing Amiga/NC regression run: 18 tests passed; the added
  `test_amiga179.Shell179.test_virtual_image_namespace297` also passed.
- Full PE application build with packing, without GMP/RDP variants, succeeded;
  the four NC/console PE variants were rebuilt after the final stat fix.
- ADF.DLL image size 0xB4000, within its 1 MiB address reservation.
- Native module linked with clang: image 135660/196608 bytes; BSS
  241740/262144 bytes. Supervisor link check using prior unchanged objects and
  kmod metadata, refreshed PE catalogue and RDP16 compile define: 193372 bytes.
  These are build checks, not a boot or full RDP-enabled ISO test.
- NASM, QEMU and xorriso are not available in this test environment.

Build using the normal Project 296 command; rebuild all parts together because
Amiga mount-table and request structure capacity have changed.
