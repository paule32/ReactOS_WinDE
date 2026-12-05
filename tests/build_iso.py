"""Package the selected stage floppy image as an El Torito BIOS CD."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import argparse
from export_fixtures import export_fixtures
from boot_layout import KERNEL_LBA, TEXTUI_OFFSET, native_lba, amiga_png_lba, AMIGA_PNG_MAX, SECTOR_BYTES, c64_rom_lba, C64_ROM_BYTES, kernel_bytes
from amiga_asset import SIGNATURE
from tools.pack_kernel import unpack_kernel_image, packed_info
import struct

ROOT = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stage', type=int, choices=(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30), default=30)
    parser.add_argument('--test-fault', action='store_true')
    parser.add_argument('--test-pagefault', action='store_true')
    parser.add_argument('--userland-test', action='store_true')
    parser.add_argument('--iso-only', action='store_true')
    parser.add_argument('--legacy-textui', action='store_true')
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    if args.legacy_textui and (args.stage!=30 or args.userland_test or args.test_fault or args.test_pagefault):
        parser.error('--legacy-textui requires Stage 30 and excludes test variants')
    shell_mode=args.stage==30 and not (args.legacy_textui or args.userland_test or args.test_fault or args.test_pagefault)
    if args.iso_only and not shell_mode:
        parser.error('--iso-only requires the normal Stage 30 shell build')
    shell_files=None
    if args.test_pagefault and (args.stage < 5 or args.test_fault):
        parser.error('--test-pagefault requires Stage 5 or later and excludes --test-fault')
    if args.test_fault and args.stage not in (3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30):
        parser.error('--test-fault requires Stage 3 or later')
    if args.userland_test and (args.stage != 30 or args.test_fault or args.test_pagefault):
        parser.error('--userland-test requires Stage 30 and excludes other fault tests')
    suffix = '-userland-test' if args.userland_test else '-pagefault' if args.test_pagefault else '-fault' if args.test_fault else '-legacy-textui' if args.legacy_textui else '-iso-only' if args.iso_only else ''
    output = (args.output or ROOT / f'dist/reactos-de-stage{args.stage}{suffix}.iso').resolve()
    image = ROOT / f'reactos-de-stage{args.stage}{suffix}.img'
    data = image.read_bytes()
    if len(data) != 1474560 or data[510:512] != b'\x55\xaa':
        raise SystemExit('Invalid 1.44 MB boot floppy image')
    if args.stage >= 30:
        kernel_offset = KERNEL_LBA * SECTOR_BYTES
        kernel_blob = data[kernel_offset:kernel_offset + kernel_bytes(args.stage)]
        try:
            info = packed_info(kernel_blob)
            kernel_image = unpack_kernel_image(kernel_blob[:info.packed_size])
            if len(kernel_image) != kernel_bytes(args.stage):
                raise ValueError('incorrect expanded kernel size')
        except ValueError as exc:
            raise SystemExit(f'Stage 30 image lacks a valid packed kernel: {exc}') from exc
        if shell_mode:
            from boot_layout import shell_bundle_lba, SHELL_BUNDLE_MAX
            from tools.shell_bundle54 import parse_bundle
            at=shell_bundle_lba(args.stage)*SECTOR_BYTES
            try:
                if args.iso_only:
                    from tools.iso_manifest55 import verify_manifest
                    shell_files=verify_manifest(data[at:at+SHELL_BUNDLE_MAX], ROOT/'dist/shell54')
                    if b'SH55 ISO REQUIRED' not in kernel_image:
                        raise ValueError('kernel lacks ISO-only shell startup')
                else:
                    shell_files=parse_bundle(data[at:at+SHELL_BUNDLE_MAX])
                if b'ULB5\x03\0\0\0' not in kernel_image or kernel_image[TEXTUI_OFFSET:TEXTUI_OFFSET+8]==b'TUI1\x04\0\0\0':
                    raise ValueError('kernel lacks SHELL32 supervisor API v3 or contains legacy UI')
            except (ValueError, OSError) as exc:
                raise SystemExit(f'Stage 30 shell image invalid: {exc}; rebuild with build.py --stage 30') from exc
        elif kernel_image[TEXTUI_OFFSET:TEXTUI_OFFSET+8] != b'TUI1\x04\0\0\0':
            raise SystemExit('Legacy Stage 30 image lacks text UI; rebuild matching variant')
        offset = native_lba(args.stage) * SECTOR_BYTES
        if data[offset:offset+8] != b'RDN4\x01\0\0\0':
            raise SystemExit('Stage 30 image uses an obsolete layout or lacks native modules; rebuild with build.py --stage 30')
        from native_layout119 import image_info, CODE_BYTES
        try:
            image_info(data[offset:offset+CODE_BYTES])
        except ValueError as exc:
            raise SystemExit(f'Stage 119 native image invalid: {exc}; rebuild boot image') from exc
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
        if shell_files:
            from tools.net_manifest70 import verify_kernel
            try: shell_files.update(verify_kernel(ROOT/'dist/shell54',kernel_image))
            except (ValueError,OSError) as exc: raise SystemExit(f'Network PE images invalid: {exc}') from exc
            from tools.kmod_manifest91 import verify_kernel as verify_kmods
            try: modules=verify_kmods(ROOT/'dist/kmods',kernel_image)
            except (ValueError,OSError) as exc: raise SystemExit(f'Kernel modules invalid: {exc}') from exc
            if modules:
                (tree/'MODULES').mkdir()
                for name,payload in modules.items(): (tree/'MODULES'/name).write_bytes(payload)
            (tree/'DBASE').mkdir()
            for name,payload in shell_files.items():
                (tree/'DBASE'/name).write_bytes(payload)
            # Read-only sample: exercise the full UTF-8 repertoire in SHELL32.
            from tools.utf8_sample60 import write_sample
            write_sample(tree/'DBASE/UTF8TEST.TXT')
        subprocess.run(['xorriso', '-as', 'mkisofs', '-V', f'REACTOS_DE_STAGE{args.stage}',
                        *(['-R', '-J'] if shell_files else []), '-b', 'boot.img', '-c', 'boot.cat', '-o', output.name, tree.name],
                       cwd=output.parent, check=True)
    subprocess.run(['xorriso', '-indev', output.name, '-report_el_torito', 'plain'],
                   cwd=output.parent, check=True)
    print(output)


if __name__ == '__main__':
    main()
