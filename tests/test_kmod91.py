# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Kmod91(unittest.TestCase):
 def test_lifecycle(self):
  source=r'''#include "module_manager.h"
#include <assert.h>
static int start(void*p){++*(int*)p;return 0;}
static int stop(void*p){--*(int*)p;return 0;}
int main(void){kmod_manager91 m={0};int a=0,b=0;kmod91 x={.name="a",.start=start,.stop=stop,.ctx=&a},y={.name="b",.deps={"a"},.start=start,.stop=stop,.ctx=&b};assert(kmod_register91(&m,&x)==0);assert(kmod_register91(&m,&y)==1);assert(!kmod_load91(&m,1)&&a==1&&b==1);assert(kmod_unload91(&m,0));assert(!kmod_pin91(&m,1));assert(kmod_unload91(&m,1));assert(!kmod_unpin91(&m,1));assert(!kmod_unload91(&m,1)&&!a&&!b);m.slots[0].deps[0]="b";assert(kmod_load91(&m,1)&&!a&&!b&&!m.slots[0].state&&!m.slots[1].state);return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'t.c').write_text(source);inc=ROOT/'src/kernel/kmod';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(inc),str(p/'t.c'),str(inc/'module_manager.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
 def test_pe32_file(self):
  from tools.build_kmod91 import build
  import ctypes
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);inc=ROOT/'src/kernel/kmod';lib=p/'pe.so';subprocess.run(['cc','-shared','-fPIC','-Wall','-Wextra','-Werror',str(inc/'pe32.c'),'-o',str(lib)],check=True)
   api=ctypes.CDLL(str(lib));api.pe_inspect.argtypes=[ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p];api.pe_map.argtypes=[ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_uint32]
   raw=build();info=(ctypes.c_uint32*10)();self.assertEqual(api.pe_inspect(raw,len(raw),info),0);self.assertEqual(info[8],4);mapped=ctypes.create_string_buffer(0x3000);self.assertEqual(api.pe_map(raw,len(raw),mapped,len(mapped),0x400000),0);self.assertEqual(mapped.raw[0x1000:0x1003],b'\x31\xc0\xc3');self.assertNotEqual(api.pe_map(raw,len(raw),mapped,len(mapped),0x500000),0)
 def test_exfat_boot(self):
  source=r'''#include "exfat.h"
#include <assert.h>
#include <string.h>
static unsigned char disk[64][512];
static int rd(void*c,uint32_t l,void*p){(void)c;if(l>=64)return -1;memcpy(p,disk[l],512);return 0;}
static void put(unsigned char*p,uint32_t n){for(int i=0;i<4;i++)p[i]=(unsigned char)(n>>(8*i));}
int main(void){unsigned char*b=disk[0];memcpy(b+3,"EXFAT   ",8);put(b+72,64);put(b+80,24);put(b+84,1);put(b+88,25);put(b+92,39);put(b+96,2);b[105]=1;b[108]=9;b[110]=1;b[510]=85;b[511]=170;uint32_t sum=0;for(unsigned i=0;i<11;i++)for(unsigned j=0;j<512;j++){if(!i&&(j==106||j==107||j==112))continue;sum=(sum>>1)|(sum<<31);sum+=disk[i][j];}for(unsigned i=0;i<512;i+=4)put(disk[11]+i,sum);exfat77 f;unsigned char out[512];disk[25][0]=42;assert(!exfat_mount77(&f,0,rd,64));assert(!exfat_cluster77(&f,2,0,out)&&out[0]==42);assert(exfat_cluster77(&f,41,0,out));disk[1][0]^=1;assert(exfat_mount77(&f,0,rd,64));return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'t.c').write_text(source);inc=ROOT/'src/kernel/kmod';subprocess.run(['cc','-Wall','-Wextra','-Werror','-I',str(inc),str(p/'t.c'),str(inc/'exfat.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
