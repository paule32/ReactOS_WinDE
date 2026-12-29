"""Actual C decoder + PE transformations and actual kernel loader host test."""
import _repo  # Set up project imports for direct test execution.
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
from tools.build_probe50 import ensure
from tools.pe_toolchain52 import pe_tools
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
  bridge=cls.t/'map230.c';bridge.write_text("""#include "pack.h"
int map230(const ul8 *f, ul32 n, ul8 *m, ul32 cap, ul32 base) {
 ul_pe p; ul_pack120 pack;
 return ul_pe_parse(f,n,&p) && ul_pe_map(f,n,&p,m,cap,base) && ul_pack_info120(&p,m,base,&pack);
}
""")
  subprocess.run(['cc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-I',str(K),str(bridge),str(CAB),*(str(p) for p in sorted(K.glob('*.c'))),str(ROOT/'src/native/fat32.c'),'-o',str(cls.t/'cab.so')],check=True)
  cls.lib=ctypes.CDLL(str(cls.t/'cab.so'));cls.expand=cls.lib.RedeCabinetExpandImage;cls.expand.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint];cls.expand.restype=ctypes.c_int
  cls.map230=cls.lib.map230;cls.map230.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint,ctypes.c_uint];cls.map230.restype=ctypes.c_int
  cls.decode=cls.lib.RedeCabinetDecompress;cls.decode.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint];cls.decode.restype=ctypes.c_int
 @classmethod
 def tearDownClass(cls):cls.tmp.cleanup()
 def run_expand(self,image,meta,base):return self.expand((ctypes.c_ubyte*len(image)).from_buffer(image),len(image),meta,base)
 def kernel_map(self,p,base,raw=None):
  raw=p.data if raw is None else raw
  image=bytearray(p.size)
  ok=self.map230(bytes(raw),len(raw),(ctypes.c_ubyte*len(image)).from_buffer(image),len(image),base)
  return ok,image
 def test_all_programs_exact_code_and_relocations(self):
  for n in (*NAMES,*NET_NAMES):
   if n=='CABINET.DLL':continue
   with self.subTest(program=n):
    p=PE((self.p/n).read_bytes());o=PE((self.plain/n).read_bytes());text=o.byname(b'.text')
    self.assertEqual(p.entry,p.byname(b'.loader')['va']);self.assertEqual(p.byname(b'.text')['rs'],0);self.assertEqual(p.byname(b'.scratch')['rs'],0)
    for s in o.sections:
     q=p.byname(s['name'])
     if s['name'] in (b'.text',b'.data',b'.rdata',b'.idata'):
      self.assertEqual(q['rs'],0);self.assertEqual(q['flags'],s['flags']);self.assertEqual(q['va'],s['va']);self.assertEqual(q['vs'],max(s['vs'],s['rs']))
     else:self.assertEqual(q['raw'],s['raw'])
    for base in [p.base]+([p.base+0x1000000] if p.dirs[5][0] else []):
     ok,image=self.kernel_map(p,base);self.assertEqual(ok,1);meta=p.byname(b'.packed')['va'];scratch=p.byname(b'.scratch')['va']
     for s in o.sections:
      if s['name'] in (b'.data',b'.rdata',b'.idata'):
       a=s['va'];z=a+max(s['vs'],s['rs']);self.assertEqual(image[a:z],o.mapped(base)[a:z])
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
  for off,val in ((0,0),(4,4),(8,0),(16,0xffffffff),(20,u32(image,meta+12)),(32,0xffffffff),(36,0xffffffff)):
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
  raw=(ensure()/'LEAF.DLL').read_bytes();o=PE(raw);self.assertNotEqual(o.entry,0)
  p=PE(pack(raw));image=p.mapped();stub=image[p.entry:p.entry+64]
  self.assertEqual(p.entry+40+struct.unpack_from('<i',stub,36)[0],o.entry)
  self.assertEqual(self.run_expand(image,p.byname(b'.packed')['va'],p.base),1)
  text=o.byname(b'.text');scratch=p.byname(b'.scratch')['va'];self.assertEqual(image[scratch:scratch+text['rs']],text['raw'])
 def test_data_pointer_relocation_and_zero_tail(self):
  # The compiler emits initialized pointers in .data, plus a large BSS tail.
  src=self.t/'data230.c';src.write_text("""volatile unsigned values[4096]={0x12345678, 42};
volatile unsigned * volatile pointer=values;
volatile unsigned zeroes[32768];
int entry(void) { return *pointer+zeroes[2]; }
""")
  cc,link=pe_tools();obj=self.t/'data230.obj';exe=self.t/'data230.exe'
  subprocess.run([*cc,'--target=i686-pc-windows-msvc','-ffreestanding','-c',str(src),'-o',str(obj)],check=True)
  subprocess.run([*link,'/entry:entry','/subsystem:console','/machine:x86','/nodefaultlib','/safeseh:no','/base:0x62000000','/out:'+str(exe),str(obj)],check=True)
  o=PE(exe.read_bytes());p=PE(pack(o.data));d=o.byname(b'.data');a=d['va'];z=a+max(d['vs'],d['rs'])
  self.assertGreater(d['rs'],4096);self.assertGreater(d['vs'],d['rs']);self.assertTrue(any(a<=r<a+d['rs'] for r in o.relocs()))
  self.assertLess(len(p.data),len(o.data));self.assertEqual(p.byname(b'.data')['rs'],0)
  for base in (o.base,o.base+0x1000000):
   ok,image=self.kernel_map(p,base);self.assertEqual(ok,1);self.assertEqual(image[a:z],o.mapped(base)[a:z])
   self.assertEqual(image[a+d['rs']:z],bytes(z-a-d['rs']))
  # Corrupt each descriptor field and the packet checksum. Kernel must reject.
  q=p.byname(b'.packed');r=q['rp']+HEADER+u32(q['raw'],32)
  if u32(q['raw'],4)==3:r+=4
  for off,val in ((0,0),(4,0xffffffff),(8,0xffffffff),(12,0xffffffff),(16+12,0)):
   bad=bytearray(p.data);p32(bad,r+off,val);self.assertEqual(self.kernel_map(p,p.base,bad)[0],0)
 def test_legacy_code_and_data_versions(self):
  for name,version in [('FORMAT.EXE',1),('EDIT.EXE',2)]:
   raw=(self.plain/name).read_bytes()
   old=PE(pack(raw,extended=False));meta=old.byname(b'.packed')
   self.assertEqual(u32(meta['raw'],4),version)
   ok,m=self.kernel_map(old,old.base)
   self.assertEqual(ok,1)
   self.assertEqual(self.run_expand(m,meta['va'],old.base),1)
   for section in PE(raw).sections:
    if section['name'] in (b'.data',b'.rdata'):
     v,n=section['va'],section['rs']
     self.assertEqual(m[v:v+n],section['raw'])

 def test_stage244_data_and_imports(self):
  for name in ('EDIT.EXE','FORMAT.EXE','GEDIT.EXE','AFORMAT.EXE','WDM.DLL','DBIDE.EXE'):
   with self.subTest(name=name):
    raw=(self.plain/name).read_bytes()
    plain=PE(raw);packed=PE((self.p/name).read_bytes())
    original=plain.byname(b'.rdata')
    self.assertEqual(packed.stored_data()[b'.rdata'],original['raw'])
    self.assertEqual(packed.byname(b'.rdata')['rs'],0)
    self.assertEqual(u32(packed.byname(b'.packed')['raw'],4),3)
    r,n=plain.dirs[1]
    self.assertTrue(original['va']<=r and r+n<=original['va']+original['rs'])
    if name in ('EDIT.EXE','FORMAT.EXE'):
     self.assertLess(len(packed.data),len(pack(raw,extended=False)))
    # Simulate the alternate section name used by linkers with explicit
    # .idata, once read-only and once writable. Keep the import RVAs.
    for flags in (0x40000040,0xc0000040):
     data=bytearray(raw);pos=plain.st+40*plain.sections.index(original)
     data[pos:pos+8]=b'.idata'+bytes(2);p32(data,pos+36,flags)
     alt=PE(pack(bytes(data)))
     self.assertEqual(alt.byname(b'.idata')['rs'],0)
     ok,m=self.kernel_map(alt,alt.base)
     self.assertEqual(ok,1)
     self.assertEqual(m[r:r+n],plain.at(r,n))

 def test_corrupt_readonly_packet(self):
  p=PE((self.p/'FORMAT.EXE').read_bytes());sec=p.byname(b'.packed')
  mask=sec['rp']+HEADER+u32(sec['raw'],32)
  self.assertEqual(u32(p.data,mask),2)
  record=mask+4
  self.assertEqual(p.data[record+16:record+20],b'KCD3')
  for pos,val in [(mask,0),(mask,8),(mask,6),(record,0),(record+4,0xffffffff),
                  (record+8,15),(record+12,0xffffffff),(record+16,0),(record+20,0),
                  (record+24,0),(record+28,0),(record+32,0xffffffff)]:
   with self.subTest(pos=pos,value=val):
    bad=bytearray(p.data);p32(bad,pos,val)
    self.assertEqual(self.kernel_map(p,p.base,bad)[0],0)
    with self.assertRaises(ValueError): PE(bytes(bad)).stored_data()

 def test_actual_kernel_loader(self):
  (self.t/'bundle.bin').write_bytes(build_bundle(self.p))
  exe=self.t/'host';subprocess.run(['cc','-O2','-Wall','-Wextra','-Werror','-I',str(K),str(ROOT/'src/tests/cabinet120_host.c'),str(CAB),*(str(p) for p in sorted(K.glob('*.c'))),str(ROOT/'src/native/fat32.c'),'-o',str(exe)],check=True)
  subprocess.run([str(exe),str(self.p),str(self.plain),str(self.t)],check=True)

if __name__=='__main__':unittest.main()
