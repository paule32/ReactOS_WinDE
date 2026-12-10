"""Build relocatable and fixed-address freestanding i386 ELF module."""
import argparse, pathlib, subprocess, os, shlex, sys
root=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root))
from native_layout119 import check, image_info, CODE_BYTES, BSS_BYTES
from boot_layout import native_sectors, SECTOR_BYTES
p=argparse.ArgumentParser();p.add_argument('--cc',default=os.getenv('NATIVE_CC','gcc'));p.add_argument('--ld',default=os.getenv('NATIVE_LD','ld'));p.add_argument('--objcopy',default=os.getenv('NATIVE_OBJCOPY','objcopy'));p.add_argument('--stage',type=int,default=30,choices=(28,29,30));p.add_argument('--legacy-editor',action='store_true');a=p.parse_args()
out=root/'dist'/'native';out.mkdir(parents=True,exist_ok=True)
from tools.source_migration import require_clean_sources
require_clean_sources(root)
objects=[]
if a.stage>=30: check()
if a.stage>=30:
    from build_ping import build as build_ping
    build_ping(a.cc,a.ld,a.objcopy,root/'dist/ping.exe',out/'ping_image_generated.h')
sources=[p for p in (root/'src/native').glob('*.c') if a.stage>=30 or p.name not in ('console.c','console_net.c','ping_pe.c')]
if a.stage>=30:
    sources += list((root/'src/native/network').glob('*.c')) + list((root/'src/drivers/network').glob('*.c')) + [p for p in (root/'src/drivers/usb').glob('*.c') if p.name not in ('media.c','ehci.c','xhci.c')] + list((root/'src/native/image').glob('*.c')) + list((root/'src/native/retro').glob('*.c')) + list((root/'src/drivers/audio').glob('*.c'))
for src in sorted(sources):
    obj=out/(src.stem+'.o');subprocess.run([*shlex.split(a.cc),'-m32','-march=i386','-ffreestanding','-DREDE_FREESTANDING=1',*(['-DREDE_LEGACY_EDITOR158=1'] if a.legacy_editor else ['-DREDE_GRAPH160=1']),*(['-DREDE_HIVES160=1','-DREDE_NETWORK30=1','-DREDE_NET105_MINIMAL=1','-DREDE_PING_PE=1','-DREDE_PNG30=1','-DREDE_RETRO30=1','-I',str(out)] if a.stage>=30 else []),'-fno-builtin','-fno-pic','-fno-pie','-fno-stack-protector','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-Oz',*(['-fno-inline-functions-called-once'] if 'clang' not in a.cc.lower() else []),'-ffunction-sections','-fdata-sections','-Wall','-Wextra','-Werror','-c',str(src),'-o',str(obj)],check=True);objects.append(str(obj))
subprocess.run([*shlex.split(a.ld),'-m','elf_i386','-r',*objects,'-o',str(out/'rede-native.o')],check=True)
subprocess.run([*shlex.split(a.ld),'-m','elf_i386','--gc-sections','-T',str(root/('src/native/native.ld' if a.stage>=30 else 'src/native/native_legacy.ld')),'-Map',str(out/'rede-native.map'),*objects,'-o',str(out/'rede-native.elf')],check=True)
subprocess.run([*shlex.split(a.objcopy),'-O','binary',str(out/'rede-native.elf'),str(out/'rede-native.bin')],check=True)
b=(out/'rede-native.bin').read_bytes()
budget=native_sectors(a.stage)*SECTOR_BYTES
if a.stage>=30:
    size, bss_start, bss_end=image_info(b)
    print(f'Native image: {size}/{budget} bytes; reserve {budget-size} bytes')
    print(f'Native BSS: {bss_end-bss_start}/{BSS_BYTES} bytes; reserve {BSS_BYTES-(bss_end-bss_start)} bytes')
else:
    if b[:8]!=b'RDN4\x01\0\0\0' or len(b)>budget: raise ValueError('invalid legacy native image')
(out/'rede-native.bin').write_bytes(b.ljust(budget,b'\0'))
