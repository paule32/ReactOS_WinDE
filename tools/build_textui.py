"""Link the independent text UI into the reserved Stage-30 kernel subregion."""
try:
    from .build_report227 import install as _install_report227
except ImportError:
    from build_report227 import install as _install_report227
_install_report227()
import argparse
import os
import shlex
import struct
import subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
BASE=0x120000
LIMIT=0x130000

def build(cc, ld, objcopy, out):
    out.mkdir(parents=True,exist_ok=True)
    try:
        from tools.build_help import embed, DEFAULT
    except ModuleNotFoundError:
        from build_help import embed, DEFAULT
    embed(DEFAULT.with_name('help_legacy.mo'),out/'help_catalog.inc')
    src=ROOT/'src/native/textui'
    obj=out/'textui30.o'; elf=out/'textui30.elf'; binary=out/'textui30.bin'
    objects=[]
    for source in [src/'textui.c',src.parent/'fat32.c',src.parent/'ata_pio.c',src.parent/'runtime.c']:
        obj=out/(source.stem+'.o');objects.append(str(obj))
        subprocess.run([*shlex.split(cc),'-m32','-march=i386','-ffreestanding','-DREDE_TEXTUI_MODULE=1','-DREDE_FREESTANDING=1','-DREDE_EMBEDDED_HELP=1','-I',str(out.resolve()),'-fno-builtin','-fno-pic','-fno-pie','-fno-stack-protector','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-Oz','-ffunction-sections','-fdata-sections','-Wall','-Wextra','-Werror','-c',str(source),'-o',str(obj)],check=True)
    subprocess.run([*shlex.split(ld),'-m','elf_i386','--gc-sections','-T',str(src/'textui.ld'),*objects,'-o',str(elf)],check=True)
    subprocess.run([*shlex.split(objcopy),'-O','binary',str(elf),str(binary)],check=True)
    data=binary.read_bytes()
    if len(data)<20 or len(data)>LIMIT-BASE or data[:8]!=b'TUI1\x04\0\0\0' or any(not BASE+20<=p<BASE+len(data) for p in struct.unpack_from('<3I',data,8)):
        raise ValueError('invalid text UI module')
    return binary

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--cc',default=os.getenv('NATIVE_CC','gcc'));p.add_argument('--ld',default=os.getenv('NATIVE_LD','ld'));p.add_argument('--objcopy',default=os.getenv('NATIVE_OBJCOPY','objcopy'));p.add_argument('--output',type=Path,default=ROOT/'dist/textui');a=p.parse_args()
    f=build(a.cc,a.ld,a.objcopy,a.output);print(f'Text UI module: {f.stat().st_size} bytes at 0x{BASE:x}')
