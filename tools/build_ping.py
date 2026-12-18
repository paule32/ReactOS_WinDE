"""Compile an actual i386 program, link to the private application base and
wrap its code/constant section in a deterministic PE32 console image."""
try:
    from .build_report227 import install as _install_report227
except ImportError:
    from build_report227 import install as _install_report227
_install_report227()
import argparse
import os
from pathlib import Path
import shlex
import struct
import subprocess

ROOT=Path(__file__).resolve().parents[1]
BASE=0x54620000

def make_ping(code):
    if not 0<len(code)<=4096: raise ValueError('PING text exceeds one page')
    size=(len(code)+511)&~511
    b=bytearray(512+size)
    def w(off,fmt,*args): struct.pack_into('<'+fmt,b,off,*args)
    b[:2]=b'MZ';w(0x3c,'I',0x80);b[0x80:0x84]=b'PE\0\0'
    w(0x84,'HHIIIHH',0x14c,1,0,0,0,224,0x103)
    o=0x98
    w(o,'HBBIIIIII',0x10b,0,0,size,0,0,0x1000,0x1000,0)
    w(o+28,'III',BASE,4096,512);w(o+40,'HHHHHH',4,0,0,0,4,0)
    w(o+56,'IIIHHIIIIII',8192,512,0,3,0,32768,4096,4096,4096,0,16)
    p=o+224;b[p:p+5]=b'.text';w(p+8,'IIIIIIHHI',len(code),4096,size,512,0,0,0,0,0x60000020)
    b[512:512+len(code)]=code
    return bytes(b)

def build(cc,ld,objcopy,out,header=None,*,pack_pe=False):
    out=Path(out);out.parent.mkdir(parents=True,exist_ok=True)
    work=out.parent/'ping-build';work.mkdir(exist_ok=True)
    src=ROOT/'src/apps/ping';obj=work/'ping.o';elf=work/'ping.elf';raw=work/'ping.bin'
    subprocess.run([*shlex.split(cc),'-m32','-march=i386','-ffreestanding','-fno-pic','-fno-pie','-fno-builtin','-fno-stack-protector','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-Os','-Wall','-Wextra','-Werror','-c',str(src/'ping.c'),'-o',str(obj)],check=True)
    subprocess.run([*shlex.split(ld),'-m','elf_i386','-T',str(src/'ping.ld'),str(obj),'-o',str(elf)],check=True)
    subprocess.run([*shlex.split(objcopy),'-O','binary',str(elf),str(raw)],check=True)
    plain=make_ping(raw.read_bytes());data=plain
    if pack_pe:
        try:
            from .pack_pe120 import pack_full299
        except ImportError:
            from pack_pe120 import pack_full299
        data=pack_full299(plain)
        if len(data)>4608:raise ValueError('packed legacy PING exceeds its file buffer')
        print(f'PE299 legacy {out.name}: {len(plain)} -> {len(data)} bytes (.text)')
    out.write_bytes(data)
    if header:
        def array(name,blob):
            return 'static const unsigned char '+name+'[] = {\n'+''.join(' '+','.join('0x%02x'%x for x in blob[i:i+16])+',\n' for i in range(0,len(blob),16))+'};\n'
        text='/* Generated from the separate PING.EXE build. */\n'+array('rede_ping_file',data)
        if pack_pe:
            # Permit the identical previous plain executable already installed on C:.
            text+='#define REDE_PING_PLAIN299 1\n'+array('rede_ping_plain299',plain)
        Path(header).write_text(text)
    return data

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--cc',default=os.getenv('NATIVE_CC','gcc'));p.add_argument('--ld',default=os.getenv('NATIVE_LD','ld'));p.add_argument('--objcopy',default=os.getenv('NATIVE_OBJCOPY','objcopy'));p.add_argument('--output',type=Path,default=ROOT/'dist/ping.exe');p.add_argument('--pack-pe',action='store_true');a=p.parse_args();build(a.cc,a.ld,a.objcopy,a.output,pack_pe=a.pack_pe);print(a.output)
