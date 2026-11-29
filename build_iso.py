"""Package the selected stage floppy image as an El Torito BIOS CD."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import argparse
from export_fixtures import export_fixtures
from boot_layout import native_lba, amiga_png_lba, AMIGA_PNG_MAX, SECTOR_BYTES, c64_rom_lba, C64_ROM_BYTES
from amiga_asset import SIGNATURE
import struct

ROOT = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stage', type=int, choices=(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30), default=30)
    parser.add_argument('--test-fault', action='store_true')
    parser.add_argument('--test-pagefault', action='store_true')
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    if args.test_pagefault and (args.stage < 5 or args.test_fault):
        parser.error('--test-pagefault requires Stage 5 or later and excludes --test-fault')
    if args.test_fault and args.stage not in (3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30):
        parser.error('--test-fault requires Stage 3 or later')
    suffix = '-pagefault' if args.test_pagefault else '-fault' if args.test_fault else ''
    output = (args.output or ROOT / f'dist/reactos-de-stage{args.stage}{suffix}.iso').resolve()
    image = ROOT / f'reactos-de-stage{args.stage}{suffix}.img'
    data = image.read_bytes()
    if len(data) != 1474560 or data[510:512] != b'\x55\xaa':
        raise SystemExit('Invalid 1.44 MB boot floppy image')
    if args.stage >= 30:
        offset = native_lba(args.stage) * SECTOR_BYTES
        if data[offset:offset+8] != b'RDN4\x01\0\0\0':
            raise SystemExit('Stage 30 image uses an obsolete layout or lacks native modules; rebuild with build.py --stage 30')
        asset_offset = amiga_png_lba(args.stage) * SECTOR_BYTES
        length = struct.unpack_from('<I', data, asset_offset+4)[0]
        if data[asset_offset:asset_offset+4] != b'APNG' or not 45 <= length <= AMIGA_PNG_MAX or data[asset_offset+8:asset_offset+16] != SIGNATURE:
            raise SystemExit('Stage 30 boot image lacks Amiga PNG; rebuild with build.py --stage 30')
        rom_offset = c64_rom_lba(args.stage)*SECTOR_BYTES
        if data[rom_offset:rom_offset+8] != b'C64R'+struct.pack('<I',C64_ROM_BYTES):
            raise SystemExit('Stage 30 image lacks C64 ROM; rebuild with build.py --stage 30')
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="iso-tree-", dir=output.parent) as temp:
        tree = Path(temp)
        shutil.copyfile(image, tree / 'boot.img')
        if args.stage >= 8:
            export_fixtures(data, args.stage, tree)
        if args.stage >= 30:
            (tree / "amiga").mkdir()
            (tree / "amiga/boot.png").write_bytes(data[asset_offset+8:asset_offset+8+length])
            (tree / "c64").mkdir()
            (tree / "c64/chargen-901225-01.bin").write_bytes(data[rom_offset+8:rom_offset+8+C64_ROM_BYTES])
        subprocess.run(['xorriso', '-as', 'mkisofs', '-V', f'REACTOS_DE_STAGE{args.stage}',
                        '-b', 'boot.img', '-c', 'boot.cat', '-o', output.name, tree.name],
                       cwd=output.parent, check=True)
    subprocess.run(['xorriso', '-indev', output.name, '-report_el_torito', 'plain'],
                   cwd=output.parent, check=True)
    print(output)


if __name__ == '__main__':
    main()
