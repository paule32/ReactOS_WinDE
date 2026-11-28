"""Create a sparse FAT32 superfloppy; never overwrite an existing image."""
import argparse
import struct
from pathlib import Path

def create(path, mib=512):
    total=mib*2048
    spc=8
    reserved=32
    if total < 540000 or total >= 2**28:
        raise ValueError('volume outside supported FAT32/LBA28 range')
    spf=(total//spc+129)//128
    data=reserved+2*spf
    clusters=(total-data)//spc
    if clusters<65525: raise ValueError('not FAT32')
    b=bytearray(512);b[:3]=b'\xeb\x58\x90';b[3:11]=b'REDE2026'
    struct.pack_into('<HBHBHHBHHHII',b,11,512,spc,reserved,2,0,0,248,0,63,255,0,total)
    struct.pack_into('<IHHIHH',b,36,spf,0,0,2,1,6)
    b[64]=128;b[66]=41;struct.pack_into('<I',b,67,0x52454445);b[71:82]=b'REACTOS DE ';b[82:90]=b'FAT32   ';b[510:]=b'\x55\xaa'
    info=bytearray(512);struct.pack_into('<I',info,0,0x41615252);struct.pack_into('<III',info,484,0x61417272,0xffffffff,0xffffffff);info[510:]=b'\x55\xaa'
    fat=bytearray(512);struct.pack_into('<III',fat,0,0xffffff8,0xfffffff,0xfffffff)
    with open(path,'xb') as f:
        f.truncate(total*512)
        for l,buf in [(0,b),(6,b),(1,info),(7,info),(reserved,fat),(reserved+spf,fat)]:
            f.seek(l*512);f.write(buf)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('path',type=Path);p.add_argument('--mib',type=int,default=512);a=p.parse_args();create(a.path,a.mib)
