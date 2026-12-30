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
import argparse
import subprocess
import shutil
from make_fat import volume
from make_pe import make_pe
from make_sys import make_sys
from make_exe import make_exe
from make_user20 import make_module, profile_text
from export_fixtures import export_fixtures
from boot_layout import kernel_bytes, kernel_disk_bytes, pad_kernel, fat_lba, native_lba, SECTOR_BYTES, RAMDISK_SECTORS, native_sectors, FLOPPY_BYTES
from tools.pack_kernel import pack_kernel_image, packed_info, unpack_kernel_image, METHODS

from tools.build_stamp160 import invalidate, source_digest, finish, atomic_write, RELEASE, validate_kernel_release

root = Path(__file__).resolve().parent
parser = argparse.ArgumentParser()
parser.add_argument("--version", action="version", version=RELEASE)
parser.add_argument('--stage', type=int, choices=(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30), default=30)
parser.add_argument('--test-fault', action='store_true')
parser.add_argument('--test-pagefault', action='store_true')
parser.add_argument('--native', action='store_true', help='Stage 28: include native FAT32/registry/font module')
parser.add_argument('--iso-only', action='store_true', help='Stage 30: load SHELL32 exclusively from ISO9660, without a PE boot bundle')
parser.add_argument('--legacy-textui', action='store_true', help='Stage 30: recovery build with old embedded UI')
parser.add_argument('--userland-test', action='store_true', help='Stage 30: opt-in real Ring-3 boot selftest using a dedicated fixture disk')
parser.add_argument('--usb-storage', action='store_true', help='Experimental exclusive USB mass storage (PS/2 input)')
parser.add_argument('--usb-boot', action='store_true', help='Stage 30 BIOS EDD boot payload for USB HDD image')
parser.add_argument('--rdp',type=int,default=0,choices=range(17),metavar='N',help='Stage 30: enable 1..16 native TLS RDP accounts')
parser.add_argument('--gmp', action=argparse.BooleanOptionalAction, default=None, help='Enable NASM GMP32 in text and GUI dBASE and CALC (default: normal Stage 30 shell)')
parser.add_argument('--pack-pe', action='store_true', help='Project 361: one packed initialized image per PE32 application or DLL')
parser.add_argument('--pack-kernel', type=str.lower, choices=METHODS, default=None,
                    help='Kernel compression (Stage 30 shell default: deflate with lzma fallback)')
parser.add_argument('--pack-native', type=str.lower, choices=('none', *METHODS), default='none', help='Stage 30 native kernel module compression (default: none)')
# Source audit operations run without NASM and never invalidate a boot image.
for flag,help_text in (
 ('list-sources','List static sources for selected build profile'),
 ('list-unused','List confirmed redundant source aliases'),
 ('list-dependencies','List static source dependencies'),
 ('audit-sources','Analyse sources and write reports'),
 ('clean-unused','Move confirmed redundant sources to a timestamped backup'),
 ('clean-build','Move generated build intermediates to a timestamped backup'),
 ('strict-sources','Reject sources not registered in the source inventory'),
 ('build-report','Record actual build subprocess commands in dist/reports')):
    parser.add_argument('--'+flag,action='store_true',help=help_text)
args = parser.parse_args()
shell_mode = args.stage == 30 and not (args.legacy_textui or args.userland_test or args.test_fault or args.test_pagefault)
if args.gmp and not shell_mode: parser.error('--gmp requires Stage 30 shell')
if args.gmp is None:args.gmp=shell_mode
# The boot decoder supports both codecs in the default Stage 30 shell profile.
default_kernel_compression = args.pack_kernel is None
if default_kernel_compression:
    args.pack_kernel = 'deflate' if shell_mode else 'lzss'
if args.stage != 30 and (args.pack_kernel != 'lzss' or args.pack_native != 'none'):
    parser.error('new kernel/native compression methods require Stage 30')
codec223 = args.stage == 30 and (args.pack_kernel != 'lzss' or args.pack_native != 'none')
profile={k:getattr(args,k) for k in ('stage','native','legacy_textui','userland_test','test_fault','test_pagefault','usb_boot','usb_storage','iso_only','pack_pe','pack_kernel','pack_native','gmp')}
if args.list_sources or args.list_unused or args.list_dependencies or args.audit_sources or args.strict_sources:
    from tools.source_audit import audit, render, reports
    result=audit(root,profile)
    if args.audit_sources:print(render(result),end='');print('Reports:',reports(root,result))
    if args.list_sources:print(render(result,'Active'),end='')
    if args.list_unused:print(render(result,'Unused'),end='')
    if args.list_dependencies:print(render(result,'Dependencies'),end='')
    if args.strict_sources and (result['unregistered'] or result['missing_registered'] or result['manifest_errors']):
        raise SystemExit('Strict source check failed:\n'+render(result,'Unknown'))
    if args.list_sources or args.list_unused or args.list_dependencies or args.audit_sources:
        if not (args.clean_unused or args.clean_build):raise SystemExit(0)
if args.clean_unused or args.clean_build:
    from tools.source_cleanup import unused,clean_build
    for requested,fn in ((args.clean_unused,unused),(args.clean_build,clean_build)):
        if requested:
            paths,where=fn(root,apply=True)
            print('\n'.join(paths) or 'No eligible files.');print(f'{len(paths)} files; backup: {where}')
    raise SystemExit(0)
report227=None
if args.build_report:
    from tools.build_report227 import start
    report227=start(root,profile)
os.chdir(root)
image = root / f'reactos-de-stage{args.stage}{"-pagefault" if args.test_pagefault else "-fault" if args.test_fault else "-userland-test" if args.userland_test else "-legacy-textui" if args.legacy_textui else "-iso-only" if args.iso_only else "-usb-boot" if args.usb_boot else ""}.img'
# A failed or interrupted build must not leave a valid stamp for its old image.
invalidate(image)
print(f'Building Stage {args.stage}: {image}; old image is not valid for ISO packaging until build succeeds.', flush=True)
if not shutil.which('nasm'):
    raise SystemExit('NASM not found in PATH; no new boot image was built.')
from tools.source_migration import require_clean_sources
require_clean_sources(root)
if args.stage >= 30:
    from tools.build_start_icons155 import build as build_start_icons155
    build_start_icons155(root)
    from c64_asset import load_rom
    try:
        load_rom(root)
    except ValueError as exc:
        raise SystemExit(f"Required C64 character data missing or invalid: {exc}\nRestore the original 4096-byte character ROM before building.") from exc
build_source = source_digest(root)
if args.usb_boot and (args.stage != 30 or args.iso_only or args.legacy_textui or args.userland_test or args.test_fault or args.test_pagefault):
    parser.error('--usb-boot requires normal Stage 30 shell build')
if args.legacy_textui and (args.stage != 30 or args.userland_test or args.test_fault or args.test_pagefault):
    parser.error('--legacy-textui requires Stage 30 and excludes test variants')
if args.usb_storage and not shell_mode:
    parser.error('--usb-storage requires normal Stage 30 shell build')
if args.iso_only and not shell_mode:
    parser.error('--iso-only requires the normal Stage 30 shell build')
if args.rdp and not shell_mode: parser.error('--rdp requires Stage 30 shell')
if args.pack_pe and not shell_mode:
    parser.error('--pack-pe requires normal Stage 30 shell build')
if shell_mode:
    from tools.build_shell54 import build as build_shell, Stage309SourceManifestError
    from tools.shell_bundle54 import build_bundle
    print(f'RDP280: tray enabled, server configured for {args.rdp} accounts' if args.rdp else
          'RDP280: tray enabled, server disabled (build.py --rdp 1..16 to enable)',flush=True)
    try:
        shell_dir = build_shell(pack=args.pack_pe,rdp=args.rdp,gmp=args.gmp)
    except Stage309SourceManifestError as exc:
        raise SystemExit(str(exc)) from exc
    if args.iso_only:
        from tools.iso_manifest55 import build_manifest
        shell_bundle = build_manifest(shell_dir)
        print(f'SHELL32 ISO-only manifest: {len(shell_bundle)} bytes; no embedded PE files')
    else:
        shell_bundle = build_bundle(shell_dir, recovery=True)
        print(f'SHELL32 fallback boot bundle: {len(shell_bundle)} bytes')
if args.userland_test and (args.stage != 30 or args.test_fault or args.test_pagefault):
    parser.error('--userland-test requires Stage 30 and excludes other fault tests')
if args.stage >= 29:
    args.native = True
if args.native and args.stage < 28:
    parser.error('--native requires Stage 28 or later')
if args.userland_test:
    from tools.build_probe50 import ensure
    ensure()
if args.native:
    subprocess.run([sys.executable, str(root/'tools/build_native.py'),'--stage',str(args.stage),*(['--legacy-editor'] if not shell_mode else []),*(['--pack-pe'] if args.pack_pe else [])], check=True)
    if args.stage >= 30:
        print(f'Legacy recovery PING: {root / "dist/ping.exe"}')
        if shell_mode:
            print('Ring-3 network applications: /WIN32/NET, /DBASE/NET, /AMIGA/NET')
        if not shell_mode:
            subprocess.run([sys.executable, str(root/'tools/build_textui.py')], check=True)
if args.test_pagefault and (args.stage < 5 or args.test_fault):
    parser.error('--test-pagefault requires Stage 5 or later and excludes --test-fault')
if args.test_fault and args.stage not in (3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30):
    parser.error('--test-fault requires Stage 3 or later')
if args.stage >= 20 and (root/'src/include/user20_profile.inc').read_text() != profile_text():
    raise SystemExit('Stage 20 metadata profile is stale; regenerate with make_user20.py --profile src/include/user20_profile.inc')
if codec223:
    from tools.build_bootcodec223 import build as build_codec223, verify as verify_codec223
    codec_blob223 = build_codec223()
    print(f'Boot decoder extension: {verify_codec223(codec_blob223)} code bytes; 16 disk sectors')
from tools.source_manifest import group as source_group
def boot_source(name):
    paths=source_group(root,'bootloader',name)
    if len(paths)!=1:raise ValueError(f'Expected exactly one boot source: {name}')
    return paths[0].relative_to(root).as_posix()
modules = [('boot', boot_source('boot'), 512), ('loader', boot_source('stage1' if args.stage == 1 else 'loader'), 8192)]
if args.stage >= 2:
    modules.append(('kernel', boot_source('kernel'), kernel_bytes(args.stage)))
parts = []
for name, source, size in modules:
    output = root / f'{name}.bin'
    measure_kernel = name == 'kernel' and args.stage >= 30
    subprocess.run(['nasm', '-f', 'bin', f'-DSTAGE={args.stage}', *(['-DRDP278=1'] if args.rdp and name=='kernel' else []), *(['-DPACK223=1'] if codec223 and name == 'loader' else []), *(['-DUSB_BOOT68=1'] if args.usb_boot and name != 'kernel' else []), *(['-DUSB_STORAGE69=1'] if (args.usb_boot or args.usb_storage) and name == 'kernel' else []), *(['-DKERNEL_UNPADDED=1'] if measure_kernel else []), *(['-DUSERLAND_TEST50=1'] if measure_kernel and args.userland_test else []), *(['-DSHELL54=1'] if shell_mode and name != 'boot' else []), *(['-DSHELL55_ISO_ONLY=1'] if args.iso_only and name != 'boot' else []), *(['-DNATIVE28=1'] if args.native else []), *(['-DTEST_FAULT=1'] if args.test_fault else []), *(['-DTEST_PAGEFAULT=1'] if args.test_pagefault else []), '-I', str(root / 'src/kernel/wm') + '/', '-I', str(root / 'src/drivers/video') + '/', '-I', str(root / 'src/drivers/input') + '/', '-I', str(root / 'src/hal') + '/', '-I', str(root / 'src/kernel/ke') + '/', '-I', str(root / 'src/include') + '/', '-I', str(root / 'src/kernel/mm') + '/', '-I', str(root / 'src/drivers/storage') + '/', '-I', str(root / 'src/kernel/io') + '/', '-I', str(root / 'src/filesystem') + '/', '-I', str(root / 'src/kernel/ldr') + '/', '-I', str(root / 'src/kernel/ob') + '/', '-I', str(root / 'src/kernel/nt') + '/', '-I', str(root / 'src/kernel/pnp') + '/', '-I', str(root / 'src/kernel/ps') + '/', '-I', str(root / 'src/kernel/po') + '/', '-I', str(root / 'src/kernel/cm') + '/', str(root / source), '-o', str(output)], check=True)
    data = output.read_bytes()
    if measure_kernel:
        used = len(data)
        try:
            from boot_layout import embed_textui, TEXTUI_OFFSET
            tui = b'' if shell_mode else (root/'dist/textui/textui30.bin').read_bytes()
            if args.userland_test or shell_mode:
                from tools.build_boot_userland50 import build as build_ul50
                from boot_layout import KERNEL_BASE_30
                base = KERNEL_BASE_30 + len(data)
                ul = build_ul50(base, shell=shell_mode, iso_only=args.iso_only, usb_storage=args.usb_storage, usb_boot=args.usb_boot)
                if shell_mode:
                    from tools.boot_api50 import shell_rdp_accounts
                    accounts = shell_rdp_accounts(ul)
                    if accounts != args.rdp:
                        raise ValueError(f'SHELL32 supervisor has {accounts} RDP accounts, build requested {args.rdp}')
                data += ul
                print(f'Ring-3 {"shell service" if shell_mode else "selftest"} module: {len(ul)} bytes at {base:#x}')
                used = len(data)
            data = pad_kernel(data if shell_mode else embed_textui(data, tui), args.stage)
        except ValueError as exc:
            raise SystemExit(str(exc)) from exc
        if shell_mode:
            print(f'Kernel including supervisor shell service: {used} / {size} bytes; reserve {size-used} bytes; no embedded dBASE UI')
        else:
            print(f'NASM kernel: {used} / {TEXTUI_OFFSET} bytes, {TEXTUI_OFFSET-used} bytes before text UI')
            print(f'Text UI payload: {len(tui)} bytes; combined kernel image: {size} bytes')
        try:
            validate_kernel_release(data)
        except ValueError as exc:
            raise SystemExit(f"Kernel build verification failed: {exc}") from exc
        packed = pack_kernel_image(data, args.pack_kernel)
        info = packed_info(packed)
        disk_size = kernel_disk_bytes(args.stage)
        if shell_mode and default_kernel_compression and info.packed_size > disk_size:
            print(f'Deflate kernel needs {info.packed_size} bytes for the {disk_size}-byte BIOS slot; trying LZMA')
            packed = pack_kernel_image(data, 'lzma')
            info = packed_info(packed)
            profile['pack_kernel'] = info.method
        if info.unpacked_size != size or info.packed_size > disk_size:
            raise SystemExit(f'Packed kernel needs {info.packed_size} bytes; BIOS staging budget is {disk_size} bytes')
        if unpack_kernel_image(packed) != data:
            raise SystemExit('Packed kernel verification failed')
        output.write_bytes(data)
        (root/'kernel.pak').write_bytes(packed)
        (root/'kernel.map').write_text(
            f'Format: {packed[:4].decode("ascii")} {info.method.upper()}\nUnpacked bytes: {size}\nPacked bytes: {len(packed)}\n'
            f'Saved bytes: {size-len(packed)}\nLoad address: 0x100000\n'
            f'Disk LBA: 17\nRead sectors: {(len(packed)+511)//512}\n'
            f'FNV-1a: {int.from_bytes(packed[12:16], "little"):08X}\n', encoding='ascii')
        data = packed.ljust(disk_size, b'\0')  # fixed disk slot only
        size = disk_size
        ratio = 100.0 * info.packed_size / info.unpacked_size
        print(f'{info.method.upper()} savings: {info.unpacked_size-info.packed_size} bytes; {(info.packed_size+511)//512} sectors; checksum verified')
        print(f'Packed kernel payload: {info.packed_size} / {info.unpacked_size} bytes ({ratio:.1f}% of unpacked size)')
    if len(data) != size or (name == 'boot' and data[-2:] != b'\x55\xaa'):
        raise SystemExit(f'Invalid {name} binary')
    parts.append(data)
payload = b''.join(parts)
if args.stage >= 8:
    if len(payload) != fat_lba(args.stage) * SECTOR_BYTES:
        raise SystemExit("Kernel/bootloader layout mismatch")
    pe = None
    if args.stage >= 9:
        demo = root / 'pe_demo.bin'
        subprocess.run(['nasm', '-f', 'bin', str(root / 'src/tests/pe_demo.asm'), '-o', str(demo)], check=True)
        pe = make_pe(demo.read_bytes())
    sys = None
    if args.stage >= 14:
        demo_sys = root / "wdm_demo.bin"
        subprocess.run(["nasm", "-f", "bin", str(root / "src/tests/wdm_demo.asm"), "-o", str(demo_sys)], check=True)
        sys = make_sys(demo_sys.read_bytes())
    exe = None
    dlls = None
    if args.stage >= 20:
        dlls = {}
        for name, source in [('ntdll','src/subsystem/win32/ntdll20.asm'),('kernel32','src/subsystem/win32/kernel32_20.asm'),('hello','src/tests/dll_demo.asm')]:
            raw = root / (name+'20.bin')
            subprocess.run(['nasm','-f','bin',str(root/source),'-o',str(raw)],check=True)
            module = make_module(name,raw.read_bytes())
            if name == 'hello': exe = module
            else: dlls[name+'.dll'] = module
    elif args.stage >= 16:
        demo_exe = root / "win32_demo.bin"
        subprocess.run(["nasm", "-f", "bin", "-I", str(root / "src/subsystem/win32") + "/", str(root / ("src/tests/ntdll_demo.asm" if args.stage >= 19 else "src/tests/win32_demo.asm")), "-o", str(demo_exe)], check=True)
        exe = make_exe(demo_exe.read_bytes())
    ramdisk = volume(12, pe=pe, sys=sys, exe=exe, dlls=dlls)
    if len(ramdisk) != RAMDISK_SECTORS * SECTOR_BYTES:
        raise SystemExit("Invalid FAT12 RAM-disk size")
    payload += ramdisk
if args.native:
    if len(payload) != native_lba(args.stage) * SECTOR_BYTES:
        raise SystemExit('Native module LBA mismatch')
    native = (root/'dist/native/rede-native.bin').read_bytes()
    if len(native) != native_sectors(args.stage) * SECTOR_BYTES or native[:8] != b'RDN4\x01\0\0\0':
        raise SystemExit('Invalid native module size or signature')
    if args.stage >= 30:
        from native_layout119 import image_info
        image_info(native)
        native_raw = native
        native_method = 'none'
        if args.pack_native != 'none':
            packed_native = pack_kernel_image(native, args.pack_native)
            if unpack_kernel_image(packed_native) != native:
                raise SystemExit('Packed native module verification failed')
            if len(packed_native) > len(native):
                if args.pack_native != 'auto':
                    raise SystemExit(f'Packed native module needs {len(packed_native)} bytes; slot is {len(native)} bytes')
                print('Native auto: raw image is smaller; retaining raw module')
            else:
                native = packed_native
                native_method = packed_info(native).method
        native_path = root/'native.pak'
        if native_method != 'none': native_path.write_bytes(native)
        else: native_path.unlink(missing_ok=True)
        (root/'native.map').write_text(
            f'Format: {native_method.upper()}\nUnpacked bytes: {len(native_raw)}\nStored bytes: {len(native)}\n'
            f'Saved bytes: {len(native_raw)-len(native)}\nLoad address: 0x1A0000\n'
            f'Disk LBA: {native_lba(args.stage)}\nRead sectors: {(len(native)+511)//512}\n', encoding='ascii')
        print(f'Native module {native_method.upper()}: {len(native_raw)} -> {len(native)} bytes; {(len(native)+511)//512} sectors; verified')
        native = native.ljust(len(native_raw), b'\0')
    payload += native
if args.stage >= 30:
    from boot_layout import amiga_png_lba
    from amiga_asset import load_asset
    if len(payload) != amiga_png_lba(args.stage) * SECTOR_BYTES:
        raise SystemExit('Amiga PNG LBA mismatch')
    try:
        asset_path, asset = load_asset(root)
    except ValueError as exc:
        raise SystemExit(str(exc)) from exc
    payload += asset
    from boot_layout import c64_rom_lba
    from c64_asset import load_rom
    try:
        rom_path, rom = load_rom(root)
    except ValueError as exc:
        raise SystemExit(str(exc)) from exc
    rom_offset = c64_rom_lba(args.stage)*SECTOR_BYTES
    if len(payload) > rom_offset:
        raise SystemExit('Amiga PNG overlaps C64 ROM slot')
    payload = payload.ljust(rom_offset, b'\0') + rom
    print(f'C64 character ROM: {rom_path} (4096 bytes)')
    print(f'Amiga boot PNG: {asset_path} ({len(asset)} bytes on boot image)')
    if shell_mode:
        from boot_layout import shell_bundle_lba
        at=shell_bundle_lba(args.stage)*SECTOR_BYTES
        if len(payload)>at:raise SystemExit('Shell bundle overlaps earlier assets')
        payload=payload.ljust(at,b'\0')+shell_bundle
if codec223:
    from boot_layout import bootcodec223_lba
    at = bootcodec223_lba(args.stage)*SECTOR_BYTES
    if len(payload)>at: raise SystemExit('Boot decoder overlaps earlier payloads')
    payload = payload.ljust(at,b'\0') + codec_blob223
if shell_mode and not args.iso_only:
    from boot_layout import net235_lba, NET235_BYTES
    at = net235_lba(args.stage)*SECTOR_BYTES
    module = (root/'dist/kmods/network.kmod').read_bytes()
    if len(payload)>at or not 0<len(module)<=NET235_BYTES:
        raise SystemExit('Invalid Stage 235 network recovery slot')
    payload=payload.ljust(at,b'\0')+module
if args.stage >= 30:
<<<<<<< HEAD
    from amiga_asset import load_reactos_logo, pack_logo
    from boot_layout import amiga_logo_lba, reactos_logo_lba
=======
    from amiga_asset import pack_logo
    from boot_layout import amiga_logo_lba
>>>>>>> 0fc014fceb9efeecdddac9ba69a2d352062515de
    at = amiga_logo_lba(args.stage) * SECTOR_BYTES
    if len(payload) > at:
        raise SystemExit('Amiga boot logo overlaps earlier payloads')
    size = int.from_bytes(asset[4:8], 'little')
    logo = pack_logo(asset[8:8+size])
    payload = payload.ljust(at, b'\0') + logo
    print(f'Amiga early boot logo: {len(logo)} bytes on boot image')
<<<<<<< HEAD
    at = reactos_logo_lba(args.stage) * SECTOR_BYTES
    if len(payload) > at:
        raise SystemExit('ReactOS boot logo overlaps earlier payloads')
    try:
        logo = load_reactos_logo(root, compressed=codec223)
    except ValueError as exc:
        raise SystemExit(str(exc)) from exc
    payload = payload.ljust(at, b'\0') + logo
    print(f'ReactOS early boot logo: {len(logo)} bytes on boot image')
=======
>>>>>>> 0fc014fceb9efeecdddac9ba69a2d352062515de
if len(payload) > FLOPPY_BYTES:
    raise SystemExit('Boot payload exceeds floppy capacity')
atomic_write(image, payload.ljust(FLOPPY_BYTES, b'\0'))
print(image)
if args.stage >= 8:
    output = root / "dist" / image.stem
    for filename in export_fixtures(image.read_bytes(), args.stage, output):
        print(output / filename)

record = finish(root, image, build_source, rdp_accounts=args.rdp, gmp32=args.gmp)
print(f"BOOT IMAGE VERIFIED: {record['release']} SHA256={record['image_sha256']}", flush=True)

if report227 is not None: report227['status']='success'
