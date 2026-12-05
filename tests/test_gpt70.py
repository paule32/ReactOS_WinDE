# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest, struct, zlib, uuid
ROOT=pathlib.Path(__file__).resolve().parents[1]
class GPT70(unittest.TestCase):
 def test_gpt(self):
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d); b=bytearray(1200*512); b[510:512]=b'\x55\xaa'; b[450]=0xee; struct.pack_into('<II',b,454,1,70999)
   e=bytearray(512);e[:16]=uuid.UUID('ebd0a0a2-b9e5-4433-87c0-68b6b72699c7').bytes_le;e[16:32]=uuid.UUID(int=1).bytes_le;struct.pack_into('<QQ',e,32,16,70015);b[1024:1536]=e
   h=bytearray(512);struct.pack_into('<8sIIIIQQQQ16sQIII',h,0,b'EFI PART',0x10000,92,0,0,1,70999,16,70990,uuid.UUID(int=2).bytes_le,2,4,128,zlib.crc32(e));struct.pack_into('<I',h,16,zlib.crc32(h[:92]));b[512:1024]=h
   a=16*512;b[a+12]=2;b[a+13]=1;b[a+14]=32;b[a+16]=2;struct.pack_into('<I',b,a+32,70000);struct.pack_into('<I',b,a+36,550);struct.pack_into('<I',b,a+44,2);b[a+510:a+512]=b'\x55\xaa'
   (p/'disk').write_bytes(b)
   (p/'t.c').write_text(r'''#include "volume.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char disk[1200][512];
int usb_storage_read65(usb_storage65*d,uint32_t l,uint32_t n,void*p){(void)d;assert(n==1);if(l<1200)memcpy(p,disk[l],512);else memset(p,0,512);return 0;}
int usb_storage_write65(usb_storage65*d,uint32_t l,uint32_t n,const void*p){(void)d;(void)l;(void)n;(void)p;assert(0);return -1;}
int main(int argc,char**argv){assert(argc==2);FILE*f=fopen(argv[1],"rb");assert(f&&fread(disk,1,sizeof disk,f)==sizeof disk);fclose(f);usb_storage65 d={0};d.ready=1;d.blocks=71000;d.block_size=512;usb_volume67 v;assert(!usb_volume_mount67(&v,&d,1));assert(v.start==16&&v.count==70000&&!v.writable);usb_volume_unmount67(&v);disk[2][127]^=1;assert(usb_volume_mount67(&v,&d,1)&&!v.mounted);disk[2][127]^=1;disk[1][16]^=1;assert(usb_volume_mount67(&v,&d,1)&&!v.mounted);return 0;}''')
   inc=ROOT/'src/drivers/usb';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(inc),str(p/'t.c'),str(inc/'volume.c'),str(ROOT/'src/native/fat32.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t'),str(p/'disk')],check=True)
