# Support direct execution as well as package-based unittest discovery.
if not __package__:
    import sys as _sys
    from pathlib import Path as _Path
    _sys.path.insert(0, str(_Path(__file__).resolve().parents[1]))

import pathlib, subprocess, tempfile, unittest, sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from build_reloc_kmod91 import build_reloc
class Runtime91(unittest.TestCase):
 def test_execution_host(self):
  raw=build_reloc()
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'image.h').write_text('static const unsigned char raw[]={'+','.join(map(str,raw))+'};')
   (p/'t.c').write_text(r'''
#define _GNU_SOURCE
#include <sys/mman.h>
#include "module_runtime.h"
#include "image.h"
static kmod_runtime91 r;

static unsigned used, outputs;
static void *alloc(void*c,size_t n){(void)c;if(used)return 0;void*p=mmap(0,n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_32BIT,-1,0);if(p==MAP_FAILED)return 0;used=1;return p;}
static void drop(void*c,void*p,size_t n){(void)c;munmap(p,n);used=0;}
static int protect(void*c,void*p,size_t n,unsigned flags){(void)c;unsigned prot=(flags&1?1:0)|(flags&2?2:0)|(flags&4?4:0);return mprotect(p,(n+4095)&~4095u,prot);}
static void *alloc_rw(void*c,size_t n){void*p=alloc(c,n);if(p&&protect(c,p,n,3))return 0;return p;}
static void out(void*c,const char*s){(void)c;if(*s)outputs++;}
static int run(void){r.memory=(kmod_memory91){0,alloc_rw,drop,protect};if(kmod_image_register91(&r,raw,sizeof raw)!=0)return 1;if(kmod_command91(&r,"modload","probe.kmod",out,0)!=1||!used||r.manager.slots[0].state!=2)return 2;if(kmod_pin91(&r.manager,0)||!kmod_unload91(&r.manager,0))return 3;if(kmod_unpin91(&r.manager,0)||kmod_unload91(&r.manager,0)||used)return 4;if(kmod_load91(&r.manager,0)||kmod_unload91(&r.manager,0))return 5;if(!kmod_command91(&r,"modinfo","probe.kmod",out,0)||outputs!=2)return 6;return 0;}
int main(void){return run();}
''')
   inc=ROOT/'src/kernel/kmod';cmd=['gcc','-Os','-Wall','-Wextra','-Werror','-I',str(inc),'-I',str(p),str(p/'t.c'),*[str(inc/x) for x in ('module_runtime.c','module_manager.c','pe32.c')],'-o',str(p/'t')];subprocess.run(cmd,check=True);subprocess.run([str(p/'t')],check=True)

class LoaderService91(unittest.TestCase):
 def test_service_lifecycle(self):
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);(p/'t.c').write_text(r'''
#include "broker.h"
#include <assert.h>
int KmodInitialize(const kmod_kernel_api91*,unsigned);
int KmodShutdown(void);
static int start(void*p){return KmodInitialize(p,0);}
static int stop(void*p){(void)p;return KmodShutdown();}
int main(void){kmod_runtime91 r={0};kmod_broker91 b;kmod_broker_init91(&b,&r);kmod91 m={.name="peloader.kmod",.start=start,.stop=stop,.ctx=&b.api};assert(kmod_register91(&r.manager,&m)==0);assert(!kmod_load91(&r.manager,0));const pe_service91*s=kmod_service_acquire91(&b,KMOD_SERVICE_PE32);assert(s&&s->abi==KMOD_KERNEL_ABI91&&s->inspect==pe_inspect&&s->map==pe_map);assert(kmod_unload91(&r.manager,0));assert(!kmod_service_release91(&b,KMOD_SERVICE_PE32));assert(!kmod_unload91(&r.manager,0));assert(!kmod_service_acquire91(&b,KMOD_SERVICE_PE32));return 0;}
''')
   inc=ROOT/'src/kernel/kmod';subprocess.run(['gcc','-Wall','-Wextra','-Werror','-I',str(inc),str(p/'t.c'),*[str(inc/x) for x in ('broker.c','peloader.c','module_manager.c','pe32.c','../userland/pe_image.c','../userland/dll.c')],'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
 def test_real_pe_artifact(self):
  from build_peloader91 import build
  import ctypes
  with tempfile.TemporaryDirectory() as d:
   p=pathlib.Path(d);out=build(p/'peloader.kmod');inc=ROOT/'src/kernel/kmod';lib=p/'test.so'
   subprocess.run(['gcc','-shared','-fPIC','-Wall','-Wextra','-Werror',*[str(inc/x) for x in ('module_runtime.c','module_manager.c','pe32.c')],'-o',str(lib)],check=True)
   api=ctypes.CDLL(str(lib));api.pe_inspect.argtypes=[ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p];api.pe_map.argtypes=[ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_uint32];raw=out.read_bytes();info=(ctypes.c_uint32*10)();self.assertEqual(api.pe_inspect(raw,len(raw),info),0);self.assertEqual(info[8],4);mapped=ctypes.create_string_buffer(info[1]);self.assertEqual(api.pe_map(raw,len(raw),mapped,len(mapped),0x20000000),0)
   (p/'reg.c').write_text(r'''
#include "module_runtime.h"
#include <stdio.h>
#include <stdlib.h>
static void *a(void*c,size_t n){(void)c;return malloc(n);}static void f(void*c,void*p,size_t n){(void)c;(void)n;free(p);}static int pr(void*c,void*p,size_t n,unsigned x){(void)c;(void)p;(void)n;(void)x;return 0;}
int main(int argc,char**argv){static unsigned char raw[65536];static kmod_runtime91 r;if(argc!=2)return 1;FILE*fp=fopen(argv[1],"rb");if(!fp)return 2;size_t n=fread(raw,1,sizeof raw,fp);fclose(fp);r.memory=(kmod_memory91){0,a,f,pr};return kmod_image_register91(&r,raw,n)!=0;}
''')
   subprocess.run(['gcc','-Wall','-Wextra','-Werror','-I',str(inc),str(p/'reg.c'),*[str(inc/x) for x in ('module_runtime.c','module_manager.c','pe32.c')],'-o',str(p/'reg')],check=True);subprocess.run([str(p/'reg'),str(out)],check=True)
   from build_subsystems91 import build_all
   from tools.kmod_manifest91 import header, verify_kernel, MARKER
   import hashlib
   modules=build_all(p/'modules')
   for module in modules:
    subprocess.run([str(p/'reg'),str(module)],check=True)
    raw=module.read_bytes();self.assertEqual(api.pe_inspect(raw,len(raw),info),0);self.assertEqual(info[8],4);mapped=ctypes.create_string_buffer(info[1]);self.assertEqual(api.pe_map(raw,len(raw),mapped,len(mapped),0x20000000),0)
   kernel=MARKER+b''.join(hashlib.sha256(m.read_bytes()).digest() for m in modules)
   self.assertEqual(len(verify_kernel(p/'modules',kernel)),7)
   self.assertIn('/MODULES/fat32.kmod',header(p/'modules'))
   with self.assertRaises(ValueError):verify_kernel(p/'modules',MARKER)


class WmGeometry91(unittest.TestCase):
 def test_geometry(self):
  import ctypes
  with tempfile.TemporaryDirectory() as d:
   lib=pathlib.Path(d)/'wm.so';subprocess.run(['gcc','-shared','-fPIC','-Wall','-Wextra','-Werror',str(ROOT/'src/kernel/kmod/wm_geometry.c'),'-o',str(lib)],check=True);m=ctypes.CDLL(str(lib))
   for x,y,expected in [(244,4,1),(259,19,1),(260,4,0),(262,4,2),(280,4,3),(296,4,0),(280,20,0),(280,3,0),(300,4,0)]:self.assertEqual(m.wm_caption91(300,260,x,y),expected)
   for x,y,expected in [(0,0,5),(11,0,5),(12,0,4),(0,11,5),(0,12,1),(299,259,10),(290,259,10),(150,259,8),(150,120,0),(300,259,0)]:self.assertEqual(m.wm_edges91(300,260,x,y),expected)

if __name__=='__main__':unittest.main()
