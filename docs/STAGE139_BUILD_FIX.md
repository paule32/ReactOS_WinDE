Stage 139 build migration fix (based on Stage 138)

Extract into an empty directory whenever possible. Overlay extraction cannot
remove the 144 renamed Stage 132 paths. build.py and tools/build_native.py
now stop before invoking compilers if any old mapped source paths exist.

For overlay upgrades, preview with:
    python tools/source_migration.py
Then explicitly back up the old files with:
    python tools/source_migration.py --apply
The new mapped sources must already exist. Review and merge any local edits
from the backup manually. No old file is deleted or overwritten.

The original 4096-byte C64 character data from Stage 120 is restored at
src/apps/c64/chargen-901225-01.bin. This is a glyph data asset, not a compiled
EXE/DLL/SYS or kernel module. The build checks it early. The original Amiga
fallback PNG remains unchanged.

Build: python build.py --stage 30 --native && python build_iso.py --stage 30
