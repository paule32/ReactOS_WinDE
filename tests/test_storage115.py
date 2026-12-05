"""Read-only mount diagnostics and network coexistence using actual C services."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, shutil, unittest, struct
ROOT=pathlib.Path(__file__).resolve().parents[1]
@unittest.skipUnless(shutil.which('gcc'),'gcc required')
class Storage115(unittest.TestCase):
 def test_real_supervisor_and_network(self):
  with tempfile.TemporaryDirectory() as d:
   k=ROOT/'src/kernel/userland';n=ROOT/'src/native';exe=pathlib.Path(d)/'storage115'
   subprocess.run(['gcc','-DREDE_DOS_HOST','-O2','-Wall','-Wextra','-Werror','-Wno-misleading-indentation',str(ROOT/'tests/storage115_host.c'),*map(str,sorted(k.glob('*.c'))),str(n/'fat32.c'),*[str(n/'network'/f) for f in ('network.c','dns.c','net.c')],'-o',str(exe)],check=True)
   subprocess.run([str(exe)],check=True)
 def test_dma_audit(self):
  with tempfile.TemporaryDirectory() as d:
   exe=pathlib.Path(d)/'dma115';subprocess.run(['gcc','-Wall','-Wextra','-Werror',str(ROOT/'tests/dma115_host.c'),str(ROOT/'src/kernel/userland/dma.c'),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
 def test_pe_and_manifest(self):
  from tools.net_manifest70 import files,header
  directory=ROOT/'dist/shell54';images=files(directory);manifest=header(directory)
  for name in ('DISKINFO.EXE','CHKDSK.EXE'):
   b=images[name];off=struct.unpack_from('<I',b,60)[0];self.assertEqual(b[off:off+6],b'PE\0\0L\1');self.assertEqual(struct.unpack_from('<H',b,off+24)[0],0x10b);self.assertIn(b'RedeFsCall',b);self.assertIn(name,manifest)
 def test_offline_image_inspection(self):
  from tools.make_hdd import create
  from tools.diskinfo115 import inspect_image
  from tools.repair_fat import Geometry
  import hashlib
  with tempfile.TemporaryDirectory() as d:
   image=pathlib.Path(d)/'disk.img';create(image,272);lines=[]
   def digest():
    with image.open('rb') as f:
     h=hashlib.sha256()
     for block in iter(lambda:f.read(1024*1024),b''):h.update(block)
     return h.hexdigest()
   before=digest();self.assertTrue(inspect_image(image,lines.append));self.assertEqual(digest(),before)
   with image.open('r+b') as f:
    g=Geometry.read(f);f.seek(g.fat_offset(2)+8);f.write(struct.pack('<I',3))
   before=digest();lines=[];self.assertFalse(inspect_image(image,lines.append));self.assertIn('FAT mirror mismatch',lines[-1]);self.assertEqual(digest(),before)
 def test_layout_constants_match_asm(self):
  asm=(ROOT/'src/include/bootlayout.inc').read_text();c=(ROOT/'src/kernel/userland/dma.h').read_text();self.assertIn('PMM_BITMAP_BASE 0x32000',asm);self.assertIn('PMM_OWNED_BASE 0x34000',asm);self.assertIn('DMA115_BITMAP_BASE 0x32000u',c);self.assertIn('DMA115_OWNED_BASE 0x34000u',c)
if __name__=='__main__':unittest.main()
