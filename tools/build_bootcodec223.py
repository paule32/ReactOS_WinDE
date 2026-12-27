"""Build the optional freestanding i386 bootloader codec extension."""
try:
    from .build_report227 import install as _install_report227
except ImportError:
    from build_report227 import install as _install_report227
_install_report227()
import os, shlex, struct, subprocess, sys
from pathlib import Path
try:
    from tools.pack_kernel import checksum
except ModuleNotFoundError:
    from pack_kernel import checksum
ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0,str(ROOT))
from boot_layout import (BOOTCODEC223_BASE as BASE, BOOTCODEC223_BYTES as SLOT,
                         BOOTCODEC223_WORKSPACE_BASE, BOOTCODEC223_WORKSPACE_END)
HEADER = 16

def build(out=None):
    out = Path(out or ROOT/'dist/bootcodec223').resolve()
    out.mkdir(parents=True, exist_ok=True)
    cc = shlex.split(os.getenv('NATIVE_CC','gcc'))
    ld = shlex.split(os.getenv('NATIVE_LD','ld'))
    objcopy = shlex.split(os.getenv('NATIVE_OBJCOPY','objcopy'))
    obj, elf, binary, script = [out/name for name in ('decoder.o','decoder.elf','decoder.bin','decoder.ld')]
    entry=BASE+HEADER
    script.write_text(f'''OUTPUT_FORMAT(elf32-i386)
ENTRY(boot_decode223)
SECTIONS {{
 . = {entry:#x};
 .entry : {{ KEEP(*(.entry)) }}
 .text : {{ *(.text*) }}
 .rodata : {{ *(.rodata*) }}
 .data : {{ *(.data*) }}
 ASSERT(boot_decode223 == {entry:#x}, "decoder entry moved")
 ASSERT(. <= {BASE+SLOT:#x}, "decoder exceeds extension slot")
 . = {BOOTCODEC223_WORKSPACE_BASE:#x};
 .bss (NOLOAD) : {{ *(.bss*) *(COMMON) }}
 ASSERT(. <= {BOOTCODEC223_WORKSPACE_END:#x}, "decoder exceeds its high memory workspace")
 /DISCARD/ : {{ *(.comment*) *(.note*) *(.eh_frame*) *(.llvm_addrsig) }}
}}
''', encoding='ascii')
    subprocess.run([*cc,'-m32','-march=i386','-ffreestanding','-fno-pic','-fno-pie','-fno-stack-protector','-fno-builtin','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-Os','-Wall','-Wextra','-Werror','-c',str(ROOT/'src/bootcodec/decode223.c'),'-o',str(obj)],check=True)
    subprocess.run([*ld,'-m','elf_i386','-T',str(script),str(obj),'-o',str(elf)],check=True)
    subprocess.run([*objcopy,'-O','binary',str(elf),str(binary)],check=True)
    code = binary.read_bytes()
    if not 0 < len(code) <= SLOT-HEADER: raise ValueError('invalid boot codec size')
    blob = b'B224'+struct.pack('<III',len(code),checksum(code),0)+code
    (out/'bootcodec.pak').write_bytes(blob)
    return blob.ljust(SLOT,b'\0')

def verify(blob):
    if len(blob)!=SLOT or blob[:4]!=b'B224': raise ValueError('missing boot decoder extension')
    size, hashed, reserved = struct.unpack_from('<III',blob,4)
    if not 0<size<=SLOT-HEADER or reserved or checksum(blob[HEADER:HEADER+size])!=hashed: raise ValueError('invalid boot decoder extension')
    return size

if __name__ == '__main__':
    import sys
    print(f'Boot decoder: {verify(build())} bytes; 8192-byte disk slot')
