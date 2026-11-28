"""Build relocatable and fixed-address freestanding i386 ELF module."""
import argparse, pathlib, subprocess, os, shlex
root=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--cc',default=os.getenv('NATIVE_CC','gcc'));p.add_argument('--ld',default=os.getenv('NATIVE_LD','ld'));p.add_argument('--objcopy',default=os.getenv('NATIVE_OBJCOPY','objcopy'));a=p.parse_args()
out=root/'dist'/'native';out.mkdir(parents=True,exist_ok=True)
objects=[]
for src in sorted((root/'src/native').glob('*.c')):
    obj=out/(src.stem+'.o');subprocess.run([*shlex.split(a.cc),'-m32','-march=i386','-ffreestanding','-DREDE_FREESTANDING=1','-fno-builtin','-fno-pic','-fno-pie','-fno-stack-protector','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-Os','-Wall','-Wextra','-Werror','-c',str(src),'-o',str(obj)],check=True);objects.append(str(obj))
subprocess.run([*shlex.split(a.ld),'-m','elf_i386','-r',*objects,'-o',str(out/'rede-native.o')],check=True)
subprocess.run([*shlex.split(a.ld),'-m','elf_i386','-T',str(root/'src/native/native.ld'),*objects,'-o',str(out/'rede-native.elf')],check=True)
subprocess.run([*shlex.split(a.objcopy),'-O','binary',str(out/'rede-native.elf'),str(out/'rede-native.bin')],check=True)
b=(out/'rede-native.bin').read_bytes();assert b[:8]==b'RDN4\x01\0\0\0' and len(b)<=65536
(out/'rede-native.bin').write_bytes(b.ljust(65536,b'\0'))
