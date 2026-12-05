# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Volume67(unittest.TestCase):
 def test_fat(self):
  source=r'''#include "volume.h"
#include <assert.h>
#include <string.h>
static unsigned char disk[1200][512];static int writes;static unsigned base;
int usb_storage_read65(usb_storage65*d,uint32_t l,uint32_t n,void*p){(void)d;assert(n==1);if(l<1200)memcpy(p,disk[l],512);else memset(p,0,512);return 0;}
int usb_storage_write65(usb_storage65*d,uint32_t l,uint32_t n,const void*p){(void)d;assert(n==1&&l<1200);memcpy(disk[l],p,512);writes++;return 0;}
static void put(unsigned char*p,unsigned v){for(int i=0;i<4;i++)p[i]=v>>(8*i);}
static void setup(unsigned a){memset(disk,0,sizeof disk);base=a;unsigned char*b=disk[a];b[11]=0;b[12]=2;b[13]=1;b[14]=32;b[16]=2;put(b+32,70000);put(b+36,550);put(b+44,2);b[510]=85;b[511]=170;for(int i=0;i<2;i++){unsigned char*f=disk[a+32+550*i];put(f,0xffffff8);put(f+4,0xfffffff);put(f+8,0xfffffff);}if(a){b=disk[0];b[510]=85;b[511]=170;b[450]=12;put(b+454,a);put(b+458,70000);}}
int main(void){usb_storage65 d={0};d.ready=1;d.blocks=71000;d.block_size=512;usb_volume67 v;for(unsigned a=0;a<=16;a+=16){setup(a);assert(!usb_volume_mount67(&v,&d,0)&&v.start==a);fatfile f;assert(fat_create(&v.fs,"TEST    TXT",&f));assert(!writes);usb_volume_unmount67(&v);assert(!usb_volume_mount67(&v,&d,1));assert(!fat_create(&v.fs,"TEST    TXT",&f));unsigned done;assert(!fat_write_extend(&f,"hello",5,&done)&&done==5);assert(!fat_open(&v.fs,"TEST    TXT",&f));char b[5];assert(!fat_read(&f,b,5,&done)&&done==5&&!memcmp(b,"hello",5));usb_volume_unmount67(&v);writes=0;}setup(16);put(disk[0]+458,999999);assert(usb_volume_mount67(&v,&d,1)&&!v.mounted&&!writes);return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'t.c').write_text(source);inc=ROOT/'src/drivers/usb';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(inc),str(p/'t.c'),str(inc/'volume.c'),str(ROOT/'src/native/fat32.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
