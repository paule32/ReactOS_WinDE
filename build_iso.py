"""Package the selected stage floppy image as an El Torito BIOS CD."""
# Source ZIP upgrades can preserve both mtime and size, making timestamp-based
# .pyc validation accept obsolete modules. Isolate bytecode reads for this
# invocation AND all Python subprocesses, without deleting the user's caches.
import os
import sys
import tempfile
if __name__ == '__main__':
    _build_cache = tempfile.TemporaryDirectory(prefix='rede-build-cache-')
    sys.pycache_prefix = _build_cache.name
    sys.dont_write_bytecode = True
    os.environ['PYTHONPYCACHEPREFIX'] = _build_cache.name
    os.environ['PYTHONDONTWRITEBYTECODE'] = '1'

from pathlib import Path
import shutil
import subprocess
import argparse
from export_fixtures import export_fixtures
from boot_layout import (
    KERNEL_LBA, TEXTUI_OFFSET, TEXTUI_SIGNATURE, KERNEL_BASE_30,
<<<<<<< HEAD
    native_lba, amiga_png_lba, amiga_logo_lba, reactos_logo_lba, AMIGA_PNG_MAX, SECTOR_BYTES, c64_rom_lba,
=======
    native_lba, amiga_png_lba, amiga_logo_lba, AMIGA_PNG_MAX, SECTOR_BYTES, c64_rom_lba,
>>>>>>> 0fc014fceb9efeecdddac9ba69a2d352062515de
    C64_ROM_BYTES, kernel_bytes, kernel_disk_bytes,
)
from tools.boot_api50 import (
    SHELL_BOOT_API_ALIGNMENT, SHELL_BOOT_API_SIGNATURE, SHELL_BOOT_API_VERSION,
    shell_rdp_accounts, validate_boot_api,
)
<<<<<<< HEAD
from amiga_asset import SIGNATURE, load_reactos_logo, pack_logo
=======
from amiga_asset import SIGNATURE, pack_logo
>>>>>>> 0fc014fceb9efeecdddac9ba69a2d352062515de
from tools.pack_kernel import unpack_kernel_image, packed_info, METHODS, MAGICS
import struct
import hashlib
from tools.build_stamp160 import verify, KERNEL_MARKER, RELEASE, validate_kernel_release

ROOT = Path(__file__).resolve().parent


def stage_win32_apps(tree, shell_files):
    """Place trusted graphical applications and the graphical console network tools."""
    apps=tree/'WIN32/APPS'; apps.mkdir(parents=True,exist_ok=True)
    from tools.build_shell54 import (GRAPH_APPS, GRAPH_DBASE350, NET_IMAGES232, NET_DIRS232,
                                     DOS21_IMAGES386, GUI_KERNEL386)
    if GUI_KERNEL386 in shell_files:
        (tree/'WIN32/KERNEL32.DLL').write_bytes(shell_files.pop(GUI_KERNEL386))
    dbase_gui = tree/'DBASE/GUI'
    dbase_gui.mkdir(parents=True,exist_ok=True)
    for internal,name,_,_ in GRAPH_APPS:
        image = shell_files.pop(internal)
        if internal in GRAPH_DBASE350:
            (dbase_gui/name).write_bytes(image)
        (apps/name).write_bytes(image)
    if 'RDPSRV.EXE' in shell_files:
        (apps/'RDPSRV.EXE').write_bytes(shell_files.pop('RDPSRV.EXE'))
    for name,(sub,_) in DOS21_IMAGES386.items():
        if sub==2 and name in shell_files:
            (apps/name).write_bytes(shell_files.pop(name))
    text_apps=tree/'DBASE/APPS'
    text_apps.mkdir(parents=True,exist_ok=True)
    for name in ('DBASEC.EXE','DBRUN.EXE'):
        if name in shell_files:
            (text_apps/name).write_bytes(shell_files[name])
    if 'NCT32.EXE' in shell_files:
        (text_apps/'NC32.EXE').write_bytes(shell_files.pop('NCT32.EXE'))
    project=tree/'WIN32/PROJECT'
    project.mkdir(parents=True,exist_ok=True)
    for item in (ROOT/'data/project').iterdir():
        if item.is_file(): shutil.copyfile(item,project/item.name)
    for index,area in enumerate(NET_DIRS232):
        net=tree/area/'NET'
        net.mkdir(parents=True,exist_ok=True)
        for public,variants in NET_IMAGES232.items():
            internal=variants[index]
            if internal not in shell_files:
                raise ValueError(f'Missing {area}/NET/{public} ({internal}); rebuild with build.py')
            (net/public).write_bytes(shell_files.pop(internal))
    from tools.build_shell54 import GRAPH_FORMAT, FILE_TOOLS261
    for name in FILE_TOOLS261:
        if name in shell_files:
            (apps/name).write_bytes(shell_files.pop(name))
    if GRAPH_FORMAT in shell_files:
        (apps/GRAPH_FORMAT).write_bytes(shell_files.pop(GRAPH_FORMAT))
    for name in ('DISKINFO.EXE','CHKDSK.EXE','PRINT.EXE','SPOOLSV.EXE'):
        if name in shell_files:
            (apps/name).write_bytes(shell_files[name])
    if 'AUDIOTST.EXE' in shell_files:
        (apps/'AUDIOTST.EXE').write_bytes(shell_files['AUDIOTST.EXE'])


def stage_dbase_tui(tree, shell_files):
    tui = tree/'DBASE/TUI'
    tui.mkdir(parents=True,exist_ok=True)
    for name,payload in shell_files.items():
        if name.endswith('.EXE') and name != 'WDMHOST.EXE':
            (tui/name).write_bytes(payload)
    for folder in ('APPS','NET'):
        for app in (tree/'DBASE'/folder).glob('*.EXE'):
            shutil.copyfile(app,tui/app.name)


def rdp_rebuild280(root, image, requested):
    """Reuse only a verified build of this exact image. Never use a stray PE
    or a stale access file to decide whether to enable the service."""
    if requested is not None:
        return requested
    try:
        count = verify(root, image).get('rdp_accounts', 0)
    except ValueError:
        return 0
    if type(count) is not int or not 1 <= count <= 16:
        return 0
    try:
        at = KERNEL_LBA * SECTOR_BYTES
        blob = image.read_bytes()[at:at + kernel_disk_bytes(30)]
        kernel = unpack_kernel_image(blob[:packed_info(blob).packed_size])
        if validate_shell_kernel(kernel) != count:
            return 0
    except (OSError, ValueError):
        return 0
    print(f'RDP280: retaining --rdp {count} from verified boot image. Use --rdp 0 to disable.', flush=True)
    return count


def validate_shell_kernel(kernel_image):
    """Validate the supervisor table and return its RDP account count."""
    if kernel_image[TEXTUI_OFFSET:TEXTUI_OFFSET + len(TEXTUI_SIGNATURE)] == TEXTUI_SIGNATURE:
        raise ValueError('SHELL32 kernel contains embedded legacy text UI')
    module = memoryview(kernel_image)
    for offset in range(0, len(module), SHELL_BOOT_API_ALIGNMENT):
        if module[offset:offset + len(SHELL_BOOT_API_SIGNATURE)] != SHELL_BOOT_API_SIGNATURE:
            continue
        try:
            validate_boot_api(module[offset:], KERNEL_BASE_30 + offset, shell=True)
        except ValueError:
            continue
        return shell_rdp_accounts(module[offset:])
    raise ValueError(f'kernel lacks a valid SHELL32 supervisor API v{SHELL_BOOT_API_VERSION} table')


def validate_rdp_build(kernel_accounts, record, requested, verified, server_dir):
    from tools.net_manifest70 import rdp_accounts
    count = record.get('rdp_accounts', 0)
    if type(count) is not int or not 0 <= count <= 16:
        raise ValueError('Invalid RDP account count in build stamp')
    if requested is not None and count != requested:
        raise ValueError(f'Boot image has {count} RDP accounts. Use --rebuild --rdp {requested}.')
    if kernel_accounts != count:
        raise ValueError(f'RDP account mismatch: supervisor has {kernel_accounts}, build stamp has {count}')
    server_accounts = rdp_accounts(server_dir)
    if server_accounts != count:
        raise ValueError(f'RDP account mismatch: server build has {server_accounts}, build stamp has {count}')
    if bool(count) != ('RDPSRV.EXE' in verified):
        raise ValueError(f'RDP server PE mismatch for {count} accounts; rebuild with build.py')
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", action="version", version=RELEASE)
    parser.add_argument('--stage', type=int, choices=(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30), default=30)
    parser.add_argument('--test-fault', action='store_true')
    parser.add_argument('--test-pagefault', action='store_true')
    parser.add_argument('--userland-test', action='store_true')
    parser.add_argument('--compress-help', action='store_true', help='Compress HTML in WIN32/HELP/HELP.MO')
    parser.add_argument('--iso-only', action='store_true')
    parser.add_argument('--legacy-textui', action='store_true')
    parser.add_argument('--output', type=Path)
    parser.add_argument('--rdp',type=int,choices=range(17),metavar='N',
                        help='Stage 30: forward N accounts to --rebuild, or verify an existing build (0 disables RDP)')
    parser.add_argument('--gmp',action=argparse.BooleanOptionalAction,default=None,help='Enable/disable GMP32 for --rebuild, or verify existing mode')
    parser.add_argument('--rebuild', action='store_true', help='Build the matching boot image from current sources first')
    parser.add_argument('--pack-pe', action='store_true', help='Enable PE compression when using --rebuild')
    parser.add_argument('--pack-kernel', type=str.lower, choices=METHODS, default=None, help='Kernel compression for --rebuild')
    parser.add_argument('--pack-native', type=str.lower, choices=('none', *METHODS), default=None, help='Native module compression for --rebuild')
    args = parser.parse_args()
    if args.legacy_textui and (args.stage!=30 or args.userland_test or args.test_fault or args.test_pagefault):
        parser.error('--legacy-textui requires Stage 30 and excludes test variants')
    shell_mode=args.stage==30 and not (args.legacy_textui or args.userland_test or args.test_fault or args.test_pagefault)
    if args.rdp is not None and not shell_mode:
        parser.error('--rdp requires the normal Stage 30 shell')
    if args.gmp and not shell_mode:parser.error('--gmp requires the normal Stage 30 shell')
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
    if output == image.resolve():
        parser.error('ISO output must not overwrite the boot image')
    if (args.pack_pe or args.pack_kernel is not None or args.pack_native is not None) and not args.rebuild:
        parser.error('compression options require --rebuild')
    if not shutil.which('xorriso'):
        raise SystemExit('xorriso not found in PATH; ISO was not updated.')
    if args.rebuild:
        flags = [name for name, enabled in (
            ('--test-fault', args.test_fault), ('--test-pagefault', args.test_pagefault),
            ('--userland-test', args.userland_test), ('--iso-only', args.iso_only),
            ('--legacy-textui', args.legacy_textui), ('--pack-pe', args.pack_pe)) if enabled]
        if shell_mode:
            args.rdp = rdp_rebuild280(ROOT, image, args.rdp)
            flags += ['--rdp', str(args.rdp)]
        if args.gmp is not None:flags += ['--gmp' if args.gmp else '--no-gmp']
        if args.pack_kernel is not None: flags += ['--pack-kernel', args.pack_kernel]
        if args.pack_native is not None: flags += ['--pack-native', args.pack_native]
        subprocess.run([sys.executable, str(ROOT/'build.py'), '--stage', str(args.stage), *flags], cwd=ROOT, check=True)
    try:
        record = verify(ROOT, image)
    except ValueError as exc:
        raise SystemExit(str(exc)) from exc
    data = image.read_bytes()
    if hashlib.sha256(data).hexdigest() != record['image_sha256']:
        raise SystemExit('Boot image changed after verification; ISO was not updated.')
    if len(data) != 1474560 or data[510:512] != b'\x55\xaa':
        raise SystemExit('Invalid 1.44 MB boot floppy image')
    if args.stage >= 30:
        kernel_offset = KERNEL_LBA * SECTOR_BYTES
        kernel_blob = data[kernel_offset:kernel_offset + kernel_disk_bytes(args.stage)]
        try:
            info = packed_info(kernel_blob)
            kernel_image = unpack_kernel_image(kernel_blob[:info.packed_size])
            validate_kernel_release(kernel_image)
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
                kernel_accounts = validate_shell_kernel(kernel_image)
            except (ValueError, OSError) as exc:
                raise SystemExit(f'Stage 30 shell image invalid: {exc}; rebuild with build.py --stage 30') from exc
        elif kernel_image[TEXTUI_OFFSET:TEXTUI_OFFSET + len(TEXTUI_SIGNATURE)] != TEXTUI_SIGNATURE:
            raise SystemExit('Legacy Stage 30 image lacks text UI; rebuild matching variant')
        offset = native_lba(args.stage) * SECTOR_BYTES
        from native_layout119 import image_info, CODE_BYTES
        from boot_layout import bootcodec223_lba, BOOTCODEC223_BYTES
        from tools.build_bootcodec223 import verify as verify_codec223
        try:
            native_blob = data[offset:offset+CODE_BYTES]
            native_packed = native_blob[:4] in MAGICS.values()
            if native_packed:
                native_image = unpack_kernel_image(native_blob)
                if len(native_image) != CODE_BYTES: raise ValueError('incorrect expanded native size')
            else: native_image = native_blob
            image_info(native_image)
            at = bootcodec223_lba(args.stage)*SECTOR_BYTES
            extension = data[at:at+BOOTCODEC223_BYTES]
            if native_packed or info.method != 'lzss' or any(extension):
                verify_codec223(extension)
        except ValueError as exc:
            raise SystemExit(f'Stage 119 native image invalid: {exc}; rebuild boot image') from exc
        asset_offset = amiga_png_lba(args.stage) * SECTOR_BYTES
        length = struct.unpack_from('<I', data, asset_offset+4)[0]
        if data[asset_offset:asset_offset+4] != b'APNG' or not 45 <= length <= AMIGA_PNG_MAX or data[asset_offset+8:asset_offset+16] != SIGNATURE:
            raise SystemExit('Stage 30 boot image lacks Amiga PNG; rebuild with build.py --stage 30')
        logo_offset = amiga_logo_lba(args.stage) * SECTOR_BYTES
        logo = pack_logo(data[asset_offset+8:asset_offset+8+length])
        if data[logo_offset:logo_offset+len(logo)] != logo:
            raise SystemExit('Stage 30 boot image lacks the matching RGB565 Amiga logo')
<<<<<<< HEAD
        logo_offset = reactos_logo_lba(args.stage) * SECTOR_BYTES
        try:
            logo = load_reactos_logo(ROOT, compressed=any(extension))
        except ValueError as exc:
            raise SystemExit(str(exc)) from exc
        if data[logo_offset:logo_offset+len(logo)] != logo:
            raise SystemExit('Stage 30 boot image lacks the matching RGB565 ReactOS logo')
=======
>>>>>>> 0fc014fceb9efeecdddac9ba69a2d352062515de
        rom_offset = c64_rom_lba(args.stage)*SECTOR_BYTES
        if data[rom_offset:rom_offset+8] != b'C64R'+struct.pack('<I',C64_ROM_BYTES):
            raise SystemExit('Stage 30 image lacks C64 ROM; rebuild with build.py --stage 30')
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="iso-tree-", dir=output.parent) as temp:
        workspace = Path(temp)
        tree = workspace / 'tree'
        tree.mkdir()
        (tree / 'boot.img').write_bytes(data)
        (tree / 'BUILD.ID').write_text(
            f"{RELEASE}\nSource SHA256: {record['source_sha256']}\nBoot SHA256: {record['image_sha256']}\nBuilt UTC: {record['built_utc']}\n", encoding='ascii')
        if args.stage >= 8:
            export_fixtures(data, args.stage, tree)
        if args.stage >= 30:
            from tools.desktop_assets156 import stage_iso_assets
            stage_iso_assets(tree, ROOT)
            (tree / "AMIGA").mkdir()
            (tree / "AMIGA/boot.png").write_bytes(data[asset_offset+8:asset_offset+8+length])
            (tree / "c64").mkdir()
            (tree / "c64/chargen-901225-01.bin").write_bytes(data[rom_offset+8:rom_offset+8+C64_ROM_BYTES])
        if shell_files:
            from tools.net_manifest70 import verify_kernel
            try:
                verified = verify_kernel(ROOT/'dist/shell54',kernel_image)
                for name in shell_files.keys() & verified.keys():
                    if shell_files[name] != verified[name]:
                        raise ValueError(f'Boot bundle and ISO disagree on {name}')
                shell_files.update(verified)
                gmp_enabled=record.get('gmp32',False)
                if bool(gmp_enabled)!=('GMP32.DLL' in verified):
                    raise ValueError('GMP32 DLL/build stamp mismatch')
                if args.gmp is not None and args.gmp!=bool(gmp_enabled):
                    raise ValueError('GMP32 build option mismatch; use --rebuild')
                if b'RDP280 TRAY PIXEL OK' not in kernel_image:
                    raise ValueError('Missing Project 280 taskbar code. Check the kernel sources.')
                count = validate_rdp_build(kernel_accounts, record, args.rdp, verified, ROOT/'dist/shell54')
            except (ValueError,OSError) as exc: raise SystemExit(f'Network PE images invalid: {exc}') from exc
            from tools.kmod_manifest91 import verify_kernel as verify_kmods
            try: modules=verify_kmods(ROOT/'dist/kmods',kernel_image)
            except (ValueError,OSError) as exc: raise SystemExit(f'Kernel modules invalid: {exc}') from exc
            if not args.iso_only and 'network.kmod' in modules:
                from boot_layout import net235_lba, NET235_BYTES
                at = net235_lba(args.stage)*SECTOR_BYTES
                if data[at:at+NET235_BYTES]!=modules['network.kmod'].ljust(NET235_BYTES,b'\0'):
                    raise SystemExit('Stage 235 recovery network.kmod differs from ISO')
            if modules:
                (tree/'MODULES').mkdir()
                for name,payload in modules.items(): (tree/'MODULES'/name).write_bytes(payload)
            stage_win32_apps(tree, shell_files)
            from tools.build_shell54 import AMIGA_APPS
            amiga_apps=tree/'AMIGA/APPS';amiga_apps.mkdir(parents=True,exist_ok=True)
            for internal,name in AMIGA_APPS.items():
                (amiga_apps/name).write_bytes(shell_files.pop(internal))
            stage_dbase_tui(tree, shell_files)
            shutil.copytree(ROOT/'data/help',tree/'WIN32/HELP',dirs_exist_ok=True)
            from tools.help_editor import compile_po
            compile_po(ROOT/'data/help/help258.po', tree/'WIN32/HELP/HELP.MO', compress=args.compress_help)
            (tree/'WIN32/HELP/help254.po').unlink()
            (tree/'WIN32/HELP/help258.po').unlink()
            (tree/'DBASE').mkdir(exist_ok=True)
            for name,payload in shell_files.items():
                (tree/'DBASE'/name).write_bytes(payload)
            # Read-only sample: exercise the full UTF-8 repertoire in SHELL32.
            from tools.utf8_sample60 import write_sample
            write_sample(tree/'DBASE/UTF8TEST.TXT')
            from tools.audio_demo189 import write_sample as write_audio_demo
            write_audio_demo(tree/'DBASE/TONE189.WAV')
            from tools.audio_demo190 import write_samples
            write_samples(tree/'DBASE')
        # Create and verify a candidate beside the final ISO. Never overwrite
        # the previous ISO if mkisofs or the El Torito/read-back check fails.
        candidate = workspace / 'candidate.iso'
        candidate_rel = candidate.relative_to(output.parent).as_posix()
        tree_rel = tree.relative_to(output.parent).as_posix()
        subprocess.run(['xorriso', '-as', 'mkisofs', '-V', f'REACTOS_DE_STAGE{args.stage}',
                        *(['-R', '-J'] if shell_files else []), '-b', 'boot.img', '-c', 'boot.cat', '-o', candidate_rel, tree_rel],
                       cwd=output.parent, check=True)
        subprocess.run(['xorriso', '-indev', candidate_rel, '-report_el_torito', 'plain'],
                       cwd=output.parent, check=True)
        # Read back the exact boot payload using xorriso, not the staging tree.
        check_boot = workspace / 'verified.img'
        check_id = workspace / 'verified-build.id'
        extract = ['-extract', '/boot.img' if shell_files else '/BOOT.IMG', check_boot.relative_to(output.parent).as_posix(),
                   '-extract', '/BUILD.ID', check_id.relative_to(output.parent).as_posix()]
        if shell_files:
            from tools.shell_bundle54 import RECOVERY235
            for name in (*RECOVERY235,*(('GMP32.DLL',) if 'GMP32.DLL' in shell_files else ())):
                extract += ['-extract', '/DBASE/'+name, (workspace/name).relative_to(output.parent).as_posix()]
            from tools.build_shell54 import DOS21_IMAGES386
            for name,(sub,_) in DOS21_IMAGES386.items():
                if sub==3:
                    extract += ['-extract','/DBASE/'+name,(workspace/name).relative_to(output.parent).as_posix()]
            if (tree/'DBASE/APPS/NC32.EXE').is_file():
                extract += ['-extract','/DBASE/APPS/NC32.EXE',(workspace/'NC32-text.EXE').relative_to(output.parent).as_posix()]
            gui_kernel = workspace / 'K32GUI.DLL'
            extract += ['-extract', '/WIN32/KERNEL32.DLL', gui_kernel.relative_to(output.parent).as_posix()]
            check_apps = workspace / 'verified-apps'
            check_amiga = workspace / 'verified-amiga'
            from tools.build_shell54 import NET_DIRS232, NETWORK232
            extract += ['-extract', '/AMIGA/APPS', check_amiga.relative_to(output.parent).as_posix(),
                        '-extract', '/WIN32/APPS', check_apps.relative_to(output.parent).as_posix()]
            for kind in ('TUI','GUI'):
                extract += ['-extract', '/DBASE/'+kind, (workspace/('verified-'+kind)).relative_to(output.parent).as_posix()]
            for area in NET_DIRS232:
                extract += ['-extract', f'/{area}/NET', (workspace/area).relative_to(output.parent).as_posix()]
        subprocess.run(['xorriso', '-osirrox', 'on', '-indev', candidate_rel, *extract], cwd=output.parent, check=True)
        if check_id.read_bytes() != (tree / 'BUILD.ID').read_bytes():
            raise SystemExit('ISO build identity differs; ISO was not updated.')
        if shell_files:
            for name in (*RECOVERY235,*(('GMP32.DLL',) if 'GMP32.DLL' in shell_files else ())):
                if (workspace/name).read_bytes() != shell_files[name]:
                    raise SystemExit(f'Incorrect DBASE/{name} on ISO')
            from tools.build_shell54 import DOS21_IMAGES386
            for name,(sub,_) in DOS21_IMAGES386.items():
                if sub==3 and (workspace/name).read_bytes()!=shell_files[name]:
                    raise SystemExit(f'Incorrect DBASE/{name} on ISO')
            if (tree/'DBASE/APPS/NC32.EXE').is_file() and (workspace/'NC32-text.EXE').read_bytes()!=(tree/'DBASE/APPS/NC32.EXE').read_bytes():
                raise SystemExit('Incorrect DBASE/APPS/NC32.EXE on ISO')
            gui_body = gui_kernel.read_bytes()
            if gui_body != (tree/'WIN32/KERNEL32.DLL').read_bytes() or gui_body == shell_files['KERNEL32.DLL']:
                raise SystemExit('Incorrect or duplicate WIN32/KERNEL32.DLL on ISO')
            print(f'SH235 verified {len(RECOVERY235)} dBASE boot and settings files')
            for name in NETWORK232:
                blobs=[]
                for area in NET_DIRS232:
                    net_data=(workspace/area/name).read_bytes()
                    if net_data!=(tree/area/'NET'/name).read_bytes() or net_data in blobs:
                        raise SystemExit(f'Incorrect or duplicate {area}/NET/{name}; ISO was not updated.')
                    blobs.append(net_data)
            print(f'NET232 verified {len(NETWORK232)*len(NET_DIRS232)} independent PE32 images')
            for app in (tree/'AMIGA/APPS').iterdir():
                if (check_amiga/app.name).read_bytes()!=app.read_bytes():
                    raise SystemExit(f'ISO Amiga application differs: {app.name}')
            for kind in ('TUI','GUI'):
                for app in (tree/'DBASE'/kind).iterdir():
                    if (workspace/('verified-'+kind)/app.name).read_bytes() != app.read_bytes():
                        raise SystemExit(f'ISO dBASE application differs: {kind}/{app.name}')
            for app in (tree / 'WIN32/APPS').rglob('*'):
                if not app.is_file(): continue
                relative = app.relative_to(tree / 'WIN32/APPS')
                if (check_apps / relative).read_bytes() != app.read_bytes():
                    raise SystemExit(f'ISO application differs: {relative}; ISO was not updated.')
        if check_boot.read_bytes() != data:
            raise SystemExit('ISO boot payload differs from the verified boot image; ISO was not updated.')
        verify(ROOT, image)
        iso_hash = hashlib.sha256(candidate.read_bytes()).hexdigest()
        os.replace(candidate, output)
    if shell_mode:
        print(f'RDP280 ISO: TRAY ON, SERVER ON, ACCOUNTS {count}' if count else
              'RDP280 ISO: TRAY ON, SERVER OFF')
    print(f'ISO VERIFIED: {output}\n{RELEASE}\nISO SHA256={iso_hash}', flush=True)


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        raise SystemExit(f'ISO build failed; previous ISO was not updated: {exc}') from exc
