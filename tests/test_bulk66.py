# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Bulk66(unittest.TestCase):
 def test_packets(self):
  source=r'''#include "bulk.h"
#include <assert.h>
#include <string.h>
static unsigned count,ctrl; static uint8_t expected[2];
static int packet(void*c,uint8_t ep,uint8_t dt,void*p,uint32_t n){(void)c;(void)p;unsigned k=!!(ep&128);assert(dt==expected[k]);expected[k]^=1;assert(n<=64);count++;return 0;}
static int control(void*c,uint8_t t,uint8_t r,uint16_t v,uint16_t i){(void)c;(void)t;(void)r;(void)v;(void)i;ctrl++;return 0;}
int main(void){uint8_t b[]={9,2,32,0,1,1,0,128,50,9,4,0,0,2,8,6,0x50,0,7,5,0x81,2,64,0,0,7,5,2,2,64,0,0};usb_bulk66 d={0};assert(!usb_bulk_find66(b,sizeof b,&d.desc));for(unsigned i=0;i<sizeof b;i++)assert(usb_bulk_find66(b,i,&d.desc));d.packet=packet;d.control=control;assert(!usb_bulk_bind66(&d)&&ctrl==4);uint8_t data[129]={0};assert(!d.storage.out(d.storage.ctx,data,sizeof data)&&count==3&&d.out_toggle==1);assert(!d.storage.in(d.storage.ctx,data,65)&&count==5&&!d.in_toggle);assert(!d.storage.recover(d.storage.ctx)&&!d.out_toggle&&ctrl==7);return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'t.c').write_text(source);inc=ROOT/'src/drivers/usb';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(inc),str(p/'t.c'),str(inc/'bulk.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
