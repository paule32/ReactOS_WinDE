"""Actual C decoder + PE transformations and actual kernel loader host test."""
# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import ctypes
import pathlib
import shutil
import struct
import subprocess
import tempfile
import unittest
from tools.pack_pe120 import PE, pack, u32, p32, HEADER, is_packed
from tools.pack_kernel import pack_kernel_image
from tools.shell_bundle54 import build_bundle,parse_bundle,PACKED_NAMES
from tools.build_shell54 import NAMES,NET_NAMES,build as build_shell
ROOT=pathlib.Path(__file__).resolve().parents[1]
PLAIN=ROOT/'dist/shell54'
K=ROOT/'src/kernel/userland'
CAB=ROOT/'src/userland/cabinet/cabinet.c'

class Cabinet120(unittest.TestCase):
 @classmethod
 def setUpClass(cls):
  cls.tmp=tempfile.TemporaryDirectory();cls.t=pathlib.Path(cls.tmp.name);cls.p=cls.t/'packed';cls.p.mkdir();cls.plain=build_shell(out=cls.t/'plain')
  for n in (*NAMES,*NET_NAMES):
   raw=(cls.plain/n).read_bytes();(cls.p/n).write_bytes(raw if n=='CABINET.DLL' else pack(raw))
  subprocess.run(['cc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror',str(CAB),'-o',str(cls.t/'cab.so')],check=True)
  cls.lib=ctypes.CDLL(str(cls.t/'cab.so'));cls.expand=cls.lib.RedeCabinetExpandImage;cls.expand.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint];cls.expand.restype=ctypes.c_int
  cls.decode=cls.lib.RedeCabinetDecompress;cls.decode.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint];cls.decode.restype=ctypes.c_int
 @classmethod
 def tearDownClass(cls):cls.tmp.cleanup()
 def run_expand(self,image,meta,base):return self.expand((ctypes.c_ubyte*len(image)).from_buffer(image),len(image),meta,base)
 def test_all_programs_exact_code_and_relocations(self):
  for n in (*NAMES,*NET_NAMES):
   if n=='CABINET.DLL':continue
   with self.subTest(program=n):
    p=PE((self.p/n).read_bytes());o=PE((self.plain/n).read_bytes());text=o.byname(b'.text')
    self.assertEqual(p.entry,p.byname(b'.loader')['va']);self.assertEqual(p.byname(b'.text')['rs'],0);self.assertEqual(p.byname(b'.scratch')['rs'],0)
    for s in o.sections:
     if s['name']!=b'.text':self.assertEqual(p.byname(s['name'])['raw'],s['raw'])
    for base in [p.base]+([p.base+0x1000000] if p.dirs[5][0] else []):
     image=p.mapped(base);meta=p.byname(b'.packed')['va'];scratch=p.byname(b'.scratch')['va']
     self.assertEqual(self.run_expand(image,meta,base),1)
     self.assertEqual(image[scratch:scratch+text['rs']],o.mapped(base)[text['va']:text['va']+text['rs']])
    self.assertFalse(any(s['flags']&0xa0000000==0xa0000000 for s in p.sections))
 def test_imports_and_entry_wrapper(self):
  for n in (*NAMES,*NET_NAMES):
   if n=='CABINET.DLL':continue
   with self.subTest(program=n):
    p=PE((self.p/n).read_bytes());o=PE((self.plain/n).read_bytes());image=p.mapped();r,z=p.dirs[1]
    oldr,oldz=o.dirs[1];old=o.at(oldr,oldz) if oldr else b'';expected=[]
    for i in range(0,len(old)-19,20):
     if old[i:i+20]==b'\0'*20:break
     expected.append(old[i:i+20])
    self.assertEqual(image[r:r+20*len(expected)],b''.join(expected));q=r+20*len(expected);ilt,_,_,name,iat=struct.unpack_from('<5I',image,q)
    self.assertEqual(image[name:name+12],b'CABINET.DLL\0');hint=u32(image,ilt);self.assertEqual(image[hint+2:hint+2+23],b'RedeCabinetUnpackImage\0');self.assertEqual(u32(image,iat),hint)
    self.assertEqual(image[q+20:q+40],b'\0'*20)
    stub=image[p.entry:p.entry+64];self.assertEqual(stub[:10],b'\x9c\x60\xe8\0\0\0\0\x5b\x81\xeb');self.assertEqual(u32(stub,10),p.entry+7);self.assertEqual(u32(stub,22),iat)
    self.assertEqual(stub[33:35],b'\x61\x9d')
    if o.entry:self.assertEqual(p.entry+40+struct.unpack_from('<i',stub,36)[0],o.entry)
    else:self.assertEqual(stub[35:43],b'\xb8\x01\0\0\0\xc2\x0c\0')
 def test_decoder_invalid_data(self):
  data=b'ABCD'*64+bytes(range(128));blob=pack_kernel_image(data);out=ctypes.create_string_buffer(len(data))
  self.assertEqual(self.decode(blob,len(blob),out,len(data)),1);self.assertEqual(out.raw,data)
  for bad in (blob[:-1],b'bad',blob[:12]+b'\0'*4+blob[16:],blob[:16]+b'\x80\0\0'):
   self.assertEqual(self.decode(bad,len(bad),out,len(data)),0)
  self.assertEqual(self.decode(blob,len(blob),out,len(data)-1),0)
 def test_invalid_pe_metadata(self):
  p=PE((self.p/'PING.EXE').read_bytes());meta=p.byname(b'.packed')['va'];image=p.mapped()
  for off,val in ((0,0),(4,2),(8,0),(16,0xffffffff),(20,u32(image,meta+12)),(32,0xffffffff),(36,0xffffffff)):
   b=image.copy();p32(b,meta+off,val);self.assertEqual(self.run_expand(b,meta,p.base),0)
  b=image.copy();p32(b,meta+HEADER+12,0);self.assertEqual(self.run_expand(b,meta,p.base),0)
  b=image.copy();r,_=p.dirs[5];p32(b,r+4,0);self.assertEqual(self.run_expand(b,meta,p.base),0)
 def test_reject_unsupported_or_repacked(self):
  for bad in (b'MZ', (self.p/'PING.EXE').read_bytes()):
   with self.assertRaises(ValueError):pack(bad)
  p=PE((self.plain/'PING.EXE').read_bytes());bad=bytearray(p.data);p32(bad,p.opt+96+9*8,0x1000);p32(bad,p.opt+100+9*8,4)
  with self.assertRaises(ValueError):pack(bad)
 def test_bundle_and_bootstrap(self):
  b=build_bundle(self.p);self.assertEqual(set(parse_bundle(b)),set(PACKED_NAMES));self.assertLess(len(b),131072)
  self.assertFalse(is_packed((self.p/'CABINET.DLL').read_bytes()));self.assertEqual((self.p/'CABINET.DLL').read_bytes(),(self.plain/'CABINET.DLL').read_bytes())
  damaged=bytearray(b);damaged[-1]^=1
  with self.assertRaises(ValueError):parse_bundle(damaged)
 def test_existing_dll_entry_preserved(self):
  raw=(ROOT/'dist/userland-probe/LEAF.DLL').read_bytes();o=PE(raw);self.assertNotEqual(o.entry,0)
  p=PE(pack(raw));image=p.mapped();stub=image[p.entry:p.entry+64]
  self.assertEqual(p.entry+40+struct.unpack_from('<i',stub,36)[0],o.entry)
  self.assertEqual(self.run_expand(image,p.byname(b'.packed')['va'],p.base),1)
  text=o.byname(b'.text');scratch=p.byname(b'.scratch')['va'];self.assertEqual(image[scratch:scratch+text['rs']],text['raw'])
 def test_actual_kernel_loader(self):
  (self.t/'bundle.bin').write_bytes(build_bundle(self.p))
  exe=self.t/'host';subprocess.run(['cc','-O2','-Wall','-Wextra','-Werror','-I',str(K),str(ROOT/'tests/cabinet120_host.c'),str(CAB),*(str(p) for p in sorted(K.glob('*.c'))),str(ROOT/'src/native/fat32.c'),'-o',str(exe)],check=True)
  subprocess.run([str(exe),str(self.p),str(self.plain),str(self.t)],check=True)

if __name__=='__main__':unittest.main()
