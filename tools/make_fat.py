"""Deterministic read-only test volumes, no external mkfs required."""
import argparse
import struct
from pathlib import Path

PAYLOAD = bytes((i % 251 for i in range(700)))

def volume(kind, pe=None, sys=None, exe=None, dlls=None):
    total, reserved, fatsz, roots = {12:(64,1,1,16),16:(8192,1,32,32),32:(70000,32,550,0)}[kind]
    rootsecs = (roots*32+511)//512
    first = reserved+2*fatsz+rootsecs
    clusters = total-first
    assert (12 if clusters<4085 else 16 if clusters<65525 else 32)==kind
    data=bytearray(total*512)
    def w(off, fmt, *values): struct.pack_into('<'+fmt,data,off,*values)
    data[:3]=b'\xeb\x58\x90'; data[3:11]=b'REACTOSD'
    w(11,'HBHBHHBHHHII',512,1,reserved,2,roots,total if total<65536 else 0,0xf8,fatsz if kind!=32 else 0,18,2,0,total if total>=65536 else 0)
    if kind==32:
        w(36,'IHHIHH',fatsz,0,0,2,1,6)
        data[64]=0x80; data[66]=0x29; w(67,'I',12345); data[71:82]=b'REACTOS DE '; data[82:90]=b'FAT32   '
        w(512,'I',0x41615252); w(512+484,'III',0x61417272,0xffffffff,0xffffffff); w(512+508,'I',0xaa550000)
    else:
        data[36]=0x80; data[38]=0x29; w(39,'I',12345); data[43:54]=b'REACTOS DE '; data[54:62]=f'FAT{kind}   '.encode()
    data[510:512]=b'\x55\xaa'
    if kind==32:
        data[6*512:7*512]=data[:512]; data[7*512:8*512]=data[512:1024]
    fat=bytearray(fatsz*512)
    def entry(c,v):
        if kind==12:
            p=c+c//2; old=int.from_bytes(fat[p:p+2],'little'); value=(old&0xf if c&1 else old&0xf000)|(v<<4 if c&1 else v); fat[p:p+2]=value.to_bytes(2,'little')
        else: struct.pack_into('<H' if kind==16 else '<I',fat,c*(kind//8),v)
    end={12:0xfff,16:0xffff,32:0xfffffff}[kind]
    entry(0,end-7); entry(1,end)
    if kind==32: entry(2,end)
    entry(3,5); entry(5,end)
    if pe is not None:
        assert kind == 12 and len(pe) == 1536
        entry(6,7); entry(7,8); entry(8,end)
    if sys is not None:
        assert kind == 12 and pe is not None and len(sys) == 1536
        entry(9,10); entry(10,11); entry(11,end)
    if exe is not None:
        assert kind == 12 and sys is not None and len(exe) == (1536 if dlls else 1024)
        entry(12,13); entry(13,14 if dlls else end)
        if dlls: entry(14,end)
    if dlls is not None:
        assert exe is not None and set(dlls) == {"ntdll.dll", "kernel32.dll"}
        for start,name in [(15,"ntdll.dll"),(18,"kernel32.dll")]:
            assert len(dlls[name]) == 1536
            entry(start,start+1); entry(start+1,start+2); entry(start+2,end)
    for i in range(2): data[(reserved+i*fatsz)*512:(reserved+(i+1)*fatsz)*512]=fat
    root=(first if kind==32 else reserved+2*fatsz)*512
    data[root:root+11]=b'HELLO   TXT'; data[root+11]=0x20; w(root+26,'H',3); w(root+28,'I',len(PAYLOAD))
    data[(first+1)*512:(first+2)*512]=PAYLOAD[:512]
    data[(first+3)*512:(first+3)*512+len(PAYLOAD)-512]=PAYLOAD[512:]
    if pe is not None:
        p=root+32
        data[p:p+11]=b'DEMO    DLL'; data[p+11]=0x20
        w(p+26,'H',6); w(p+28,'I',len(pe))
        data[(first+4)*512:(first+7)*512]=pe
    if sys is not None:
        p=root+64
        data[p:p+11]=b"DEMO    SYS"; data[p+11]=0x20
        w(p+26,"H",9); w(p+28,"I",len(sys))
        data[(first+7)*512:(first+10)*512]=sys
    if exe is not None:
        p=root+96
        data[p:p+11]=b"HELLO   EXE"; data[p+11]=0x20
        w(p+26,"H",12); w(p+28,"I",len(exe))
        data[(first+10)*512:(first+10)*512+len(exe)]=exe
    if dlls is not None:
        for i,(start,name,short) in enumerate([(15,"ntdll.dll",b"NTDLL   DLL"),(18,"kernel32.dll",b"KERNEL32DLL")]):
            p=root+(4+i)*32
            data[p:p+11]=short; data[p+11]=0x20
            w(p+26,"H",start); w(p+28,"I",1536)
            data[(first+start-2)*512:(first+start+1)*512]=dlls[name]
    return bytes(data)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('--output',type=Path,default=Path('dist')); a=p.parse_args(); a.output.mkdir(parents=True,exist_ok=True)
    for kind in (12,16,32):
        path=a.output/f'fat{kind}.img'; path.write_bytes(volume(kind)); print(path)
