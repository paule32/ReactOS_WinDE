# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Manager70(unittest.TestCase):
 def test_events(self):
  source=r'''#include "manager.h"
#include <assert.h>
static int polls;
static void poll(void*p){(void)p;polls++;}
int usb_volume_mount67(usb_volume67*v,usb_storage65*s,int w){if(!s->ready)return -1;v->mounted=1;v->device=s;v->writable=w;return 0;}
void usb_volume_unmount67(usb_volume67*v){*v=(usb_volume67){0};}
int main(void){static usb_manager70 m;usb_storage65 a={0},b={0};a.ready=b.ready=1;assert(usb_manager_controller70(&m,(usb_controller70){0,poll})==0);assert(usb_manager_attach70(&m,0,1,0,USB70_HUB,0)==0);assert(usb_manager_attach70(&m,0,2,1,USB70_HID,0)==1);assert(usb_manager_attach70(&m,0,3,1,USB70_STORAGE,&a)==2);assert(usb_manager_attach70(&m,0,4,0,USB70_STORAGE,&b)==3);unsigned gen=m.devices[2].generation;assert(m.devices[2].drive=='E'&&m.devices[3].drive=='F');assert(usb_manager_volume70(&m,'E',gen));usb_manager_detach70(&m,0,1);assert(!usb_manager_device70(&m,0)&&!usb_manager_device70(&m,1)&&!usb_manager_device70(&m,2)&&usb_manager_device70(&m,3));assert(!usb_manager_volume70(&m,'E',gen));assert(usb_manager_attach70(&m,0,5,0,USB70_STORAGE,&a)==0);assert(m.devices[0].drive=='E'&&!usb_manager_volume70(&m,'E',gen));b.ready=0;usb_manager_poll70(&m);assert(polls==1&&!usb_manager_device70(&m,3));return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'t.c').write_text(source);inc=ROOT/'src/drivers/usb';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(inc),str(p/'t.c'),str(inc/'manager.c'),str(inc/'drives.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
