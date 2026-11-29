from pathlib import Path
import argparse
import subprocess
import sys
from make_fat import volume
from make_pe import make_pe
from make_sys import make_sys
from make_exe import make_exe
from make_user20 import make_module, profile_text
from export_fixtures import export_fixtures
from boot_layout import kernel_bytes, pad_kernel, fat_lba, native_lba, SECTOR_BYTES, RAMDISK_SECTORS, NATIVE_SECTORS, FLOPPY_BYTES

root = Path(__file__).resolve().parent
parser = argparse.ArgumentParser()
parser.add_argument('--stage', type=int, choices=(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30), default=30)
parser.add_argument('--test-fault', action='store_true')
parser.add_argument('--test-pagefault', action='store_true')
parser.add_argument('--native', action='store_true', help='Stage 28: include native FAT32/registry/font module')
args = parser.parse_args()
if args.stage >= 29:
    args.native = True
if args.native and args.stage < 28:
    parser.error('--native requires Stage 28 or later')
if args.native:
    subprocess.run([sys.executable, str(root/'tools/build_native.py'),'--stage',str(args.stage)], check=True)
    if args.stage >= 30:
        print(root/'dist/ping.exe')
if args.test_pagefault and (args.stage < 5 or args.test_fault):
    parser.error('--test-pagefault requires Stage 5 or later and excludes --test-fault')
if args.test_fault and args.stage not in (3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30):
    parser.error('--test-fault requires Stage 3 or later')
if args.stage >= 20 and (root/'src/include/user20_profile.inc').read_text() != profile_text():
    raise SystemExit('Stage 20 metadata profile is stale; regenerate with make_user20.py --profile src/include/user20_profile.inc')
modules = [('boot', 'src/boot.asm', 512), ('loader', 'src/stage1/loader.asm' if args.stage == 1 else 'src/loader.asm', 8192)]
if args.stage >= 2:
    modules.append(('kernel', 'src/kernel/kernel.asm', kernel_bytes(args.stage)))
parts = []
for name, source, size in modules:
    output = root / f'{name}.bin'
    measure_kernel = name == 'kernel' and args.stage >= 30
    subprocess.run(['nasm', '-f', 'bin', f'-DSTAGE={args.stage}', *(['-DKERNEL_UNPADDED=1'] if measure_kernel else []), *(['-DNATIVE28=1'] if args.native else []), *(['-DTEST_FAULT=1'] if args.test_fault else []), *(['-DTEST_PAGEFAULT=1'] if args.test_pagefault else []), '-I', str(root / 'src/kernel/wm') + '/', '-I', str(root / 'src/drivers/video') + '/', '-I', str(root / 'src/drivers/input') + '/', '-I', str(root / 'src/hal') + '/', '-I', str(root / 'src/kernel/ke') + '/', '-I', str(root / 'src/include') + '/', '-I', str(root / 'src/kernel/mm') + '/', '-I', str(root / 'src/drivers/storage') + '/', '-I', str(root / 'src/kernel/io') + '/', '-I', str(root / 'src/filesystem') + '/', '-I', str(root / 'src/kernel/ldr') + '/', '-I', str(root / 'src/kernel/ob') + '/', '-I', str(root / 'src/kernel/nt') + '/', '-I', str(root / 'src/kernel/pnp') + '/', '-I', str(root / 'src/kernel/ps') + '/', '-I', str(root / 'src/kernel/po') + '/', '-I', str(root / 'src/kernel/cm') + '/', str(root / source), '-o', str(output)], check=True)
    data = output.read_bytes()
    if measure_kernel:
        used = len(data)
        try:
            data = pad_kernel(data, args.stage)
        except ValueError as exc:
            raise SystemExit(str(exc)) from exc
        output.write_bytes(data)
        print(f'NASM kernel: {used} / {size} bytes, {size-used} bytes free')
    if len(data) != size or (name == 'boot' and data[-2:] != b'\x55\xaa'):
        raise SystemExit(f'Invalid {name} binary')
    parts.append(data)
image = root / f'reactos-de-stage{args.stage}{"-pagefault" if args.test_pagefault else "-fault" if args.test_fault else ""}.img'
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
    if len(native) != NATIVE_SECTORS * SECTOR_BYTES or native[:8] != b'RDN4\x01\0\0\0':
        raise SystemExit('Invalid native module size or signature')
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
if len(payload) > FLOPPY_BYTES:
    raise SystemExit('Boot payload exceeds floppy capacity')
image.write_bytes(payload.ljust(FLOPPY_BYTES, b'\0'))
print(image)
if args.stage >= 8:
    output = root / "dist" / image.stem
    for filename in export_fixtures(image.read_bytes(), args.stage, output):
        print(output / filename)
