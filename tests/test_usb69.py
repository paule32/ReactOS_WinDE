"""USB controller descriptor builders, removable media lifecycle, real FAT ABI and shell."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest, shutil, sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
USB=ROOT/'src/drivers/usb'; K=ROOT/'src/kernel/userland'
class Usb69(unittest.TestCase):
 def test_media_and_fat_abi(self):
  with tempfile.TemporaryDirectory() as d:
   exe=pathlib.Path(d)/'test'
   subprocess.run(['cc','-DREDE_DOS_HOST','-Wall','-Wextra','-Werror','-I',str(K),str(ROOT/'tests/usb69_host.c'),*(str(p) for p in sorted(K.glob('*.c'))),str(ROOT/'src/native/fat32.c'),*(str(USB/n) for n in ('volume.c','drives.c','media.c')),'-o',str(exe)],check=True)
   subprocess.run([str(exe)],check=True)
 @unittest.skipUnless(sys.platform.startswith('linux') and shutil.which('clang'),'clang host shell test')
 def test_shell_dialog_and_console(self):
  with tempfile.TemporaryDirectory() as d:
   exe=pathlib.Path(d)/'test'
   subprocess.run(['clang','-Wall','-Wextra','-Werror','-no-pie','-DREDE_SHELL54','-DREDE_TEXTUI_MODULE',str(ROOT/'tests/usb69_dialog_host.c'),str(ROOT/'src/userland/tvision/tvision.c'),str(ROOT/'src/userland/shell32/fsproxy.c'),'-o',str(exe)],check=True)
   subprocess.run([str(exe)],check=True)
 def test_controller_structures(self):
  source=r'''#include "ehci.h"
#include "xhci.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
int main(void){uint32_t t[16],q[32],ring[512],ctx[16];assert(ehci_td69(t,1,0x200400,1,1,512,1)&&t[0]==1&&t[2]==0x82000d80&&t[3]==0x200400);assert(!ehci_td69(t,1,0x200fff,1,0,2,1));assert(ehci_qh69(q,0x200000,1,2,512,0x200080)&&q[0]==0x200002&&q[4]==0x200080&&q[5]==1);assert(!ehci_qh69(q,0x200001,1,2,512,0x200080));
 xhci_ring69 r;assert(xhci_ring_init69(&r,ring,0x300000));for(unsigned i=0;i<127;i++)assert(xhci_ring_push69(&r,i,0,31,1u<<10)==0x300000+i*16);assert(r.pos==0&&r.cycle==0&&ring[127*4]==0x300000&&ring[127*4+3]==(6u<<10|3));assert(xhci_ring_push69(&r,99,0,31,1u<<10)==0x300000&&ring[3]==(1u<<10));assert(xhci_context69(ctx,16,6,1024,0x400000,1024)&&ctx[1]==(1024u<<16|6u<<3|6u)&&ctx[2]==0x400001&&ctx[4]==1024);assert(!xhci_context69(ctx,8,6,1025,0x400000,1024));
 uint8_t cfg[]={9,2,32,0,1,1,0,128,50,9,4,0,0,2,8,6,0x50,0,7,5,0x81,2,0,2,0,7,5,2,2,0,2,0};usb_bulk_desc66 d;assert(usb_bulk_find66(cfg,sizeof cfg,&d));assert(!usb_bulk_find_speed69(cfg,sizeof cfg,&d,512)&&d.in_max==512&&d.out_max==512);cfg[23]=4;cfg[30]=4;assert(!usb_bulk_find_speed69(cfg,sizeof cfg,&d,1024)&&d.in_max==1024&&d.out_max==1024);puts("EHCI qTD/QH, xHCI TRB wrap/context and speed-specific BOT descriptors OK");return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'t.c').write_text(source)
   subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(USB),str(p/'t.c'),*(str(USB/n) for n in ('ehci.c','xhci.c','storage.c','bulk.c')),'-o',str(p/'t')],check=True)
   subprocess.run([str(p/'t')],check=True)
