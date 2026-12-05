# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Storage65(unittest.TestCase):
 def test_bot_scsi(self):
  source=r'''#include "storage.h"
#include <assert.h>
#include <string.h>
static unsigned char cbw[31],disk[512];static int phase,corrupt,resets;
static int out(void*c,const void*p,uint32_t n){(void)c;if(!phase){assert(n==31);memcpy(cbw,p,n);assert(!memcmp(cbw,"USBC",4));phase=1;}else{assert(phase==1&&n==512&&cbw[15]==0x2a);memcpy(disk,p,n);phase=2;}return 0;}
static int in(void*c,void*p,uint32_t n){(void)c;unsigned char*b=p;if(phase==1){if(cbw[15]==0x25){assert(n==8);unsigned char r[]={0,0,0,99,0,0,2,0};memcpy(b,r,8);}else{assert(cbw[15]==0x28&&n==512);memcpy(b,disk,n);}phase=2;}else{assert(phase==2&&n==13);memset(b,0,13);memcpy(b,"USBS",4);memcpy(b+4,cbw+4,4);if(corrupt)b[4]^=1;phase=0;}return 0;}
static int recover(void*c){(void)c;resets++;phase=0;return 0;}
int main(void){usb_storage65 d={0};d.out=out;d.in=in;d.recover=recover;unsigned char buf[512];assert(!usb_storage_capacity65(&d)&&d.blocks==100&&d.block_size==512);memset(buf,0x65,512);assert(!usb_storage_write65(&d,99,1,buf));assert(cbw[15]==0x2a&&cbw[20]==99);memset(buf,0,512);assert(!usb_storage_read65(&d,99,1,buf)&&buf[511]==0x65);assert(usb_storage_read65(&d,100,1,buf)&&!phase);corrupt=1;assert(usb_storage_read65(&d,0,1,buf)&&!d.ready&&resets==1);assert(usb_storage_write65(&d,0,1,buf)&&!phase);corrupt=0;assert(!usb_storage_capacity65(&d));return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'t.c').write_text(source);inc=ROOT/'src/drivers/usb';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(inc),str(p/'t.c'),str(inc/'storage.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
