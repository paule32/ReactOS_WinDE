import _repo  # Set up project imports for direct test execution.
import pathlib, subprocess, tempfile, unittest, struct
from tools.shell_bundle54 import build_bundle,parse_bundle
ROOT=pathlib.Path(__file__).parents[1]
K=ROOT/'src/kernel/userland'
class Shell54(unittest.TestCase):
 def test_pe_and_bundle(self):
  bundle=build_bundle(ROOT/'dist/shell54'); files=parse_bundle(bundle)
  for name,data in files.items():
   off=struct.unpack_from('<I',data,60)[0]
   self.assertEqual(data[off:off+6],b'PE\0\0L\1')
   self.assertEqual(struct.unpack_from('<H',data,off+24)[0],0x10b)
   self.assertEqual(data,(ROOT/'dist/shell54'/name).read_bytes())
  for name in (b'KERNEL32.DLL',b'TVISION.DLL',b'RedeReadFile',b'TButton'):
   self.assertIn(name,files['SHELL32.EXE'])
  # Since the editor was moved into EDIT.EXE, the import belongs there.
  self.assertIn(b'TEditorInsert',(ROOT/'dist/shell54/EDIT.EXE').read_bytes())
  self.assertIn(b'TEditorInsert',files['TVISION.DLL'])
  damaged=bytearray(bundle);damaged[-1]^=1
  with self.assertRaises(ValueError):parse_bundle(damaged)
  with self.assertRaises(ValueError):parse_bundle(bundle[:-1])
 def test_actual_pe_mapping_and_kernel_file_service(self):
  source=r'''#include "shell_service.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static ul32 pages[512][1024],used[512],kd[1024],live;
static ul32 pa(void*c){(void)c;for(unsigned i=1;i<512;i++)if(!used[i]){used[i]=1;return i*4096;}return 0;}
static void pf(void*c,ul32 a){(void)c;assert(a/4096<512&&used[a/4096]);used[a/4096]=0;}
static void*ph(void*c,ul32 a){(void)c;return a<512*4096?pages[a/4096]:0;}
static void*ma(void*c,ul32 n){(void)c;void*p=malloc(n);if(p)live++;return p;}
static void mf(void*c,void*p){(void)c;assert(live);live--;free(p);}
static int rd(void*c,u32 l,void*b){return fseek(c,(long)l*512,SEEK_SET)||fread(b,1,512,c)!=512;}
static int wr(void*c,u32 l,void*b){return fseek(c,(long)l*512,SEEK_SET)||fwrite(b,1,512,c)!=512;}
static int probe(void*c,ul32*n){(void)c;*n=131072;return 0;}
static ul_shared50 shared;static ul_processes ps;static ul_loader50 loader;static ul_shell54 service;static ul8 bundle[131072];
static ul32 space;static const ul32 req=0x63000000,buf=0x63001ffe;
static ul32 call(rede_request54*r){assert(ul_copy46(&shared.platform,space,req,r,sizeof *r,1));ul32 rc=ul_shell_service54(&service,&shared.platform,space,REDE54_FS,req,0);assert(ul_copy46(&shared.platform,space,req,r,sizeof *r,0));return rc;}
static void op(rede_request54*r,unsigned n,const char*p){memset(r,0,sizeof *r);r->version=REDE54_ABI;r->op=n;strcpy(r->path,p);}
int main(int argc,char**argv){assert(argc==3);FILE*f=fopen(argv[1],"rb");assert(f&&fread(bundle,1,sizeof bundle,f)>84);fclose(f);assert(ul_shell_bundle54(bundle,sizeof bundle));ul_platform43 raw={0,kd,pa,pf,ph,ma,mf};assert(ul_shared_init50(&shared,&raw)&&ul_process_init(&ps,&shared.backend));ul8 *bad;ul32 n;assert(!ul_shell_image54(bundle,"DBASE      /X",&shared.backend,&bad,&n));
 ul_process*p=ul_spawn_source50(&loader,&ps,&shared.platform,&shared,&service.fs,"DBASE      /SHELL32 EXE",0,"DBASE      ",0,0,ul_shell_image54,bundle);assert(p&&p->state==UL_READY);space=p->space;assert(ul_get_auto50(&loader,"TVISION.DLL")==0x61000000&&ul_get_auto50(&loader,"KERNEL32.DLL")==0x61100000);assert(ul_user_range(&shared.platform,space,p->entry,1,0)&&!ul_user_range(&shared.platform,space,p->entry,1,1));ul32 addr;assert(ul_export_auto50(&loader,0x61100000,"RedeReadFile",0,&addr)&&addr>=0x61100000);assert(ul_export_auto50(&loader,0x61000000,"TButton",0,&addr));
 static ul8 zero[12288];assert(shared.backend.map(shared.backend.ctx,space,req,zero,sizeof zero,0xc0000000));service.disk=fopen(argv[2],"r+b");assert(service.disk);service.read=rd;service.write=wr;service.probe=probe;rede_request54 r;
 op(&r,R54_FORMAT_COMMIT,"");assert(call(&r)==REDE54_ERR);op(&r,R54_FORMAT_PREPARE,"");assert(!call(&r));op(&r,R54_FORMAT_CANCEL,"");assert(!call(&r));op(&r,R54_FORMAT_PREPARE,"");assert(!call(&r));op(&r,R54_FORMAT_COMMIT,"");assert(!call(&r));op(&r,R54_MOUNT,"");assert(!call(&r)&&r.writable);op(&r,R54_MKDIR,"DATA       ");assert(!call(&r));op(&r,R54_CREATE,"DATA       /TEST    TXT");assert(!call(&r));
 assert(ul_copy46(&shared.platform,space,buf,"ABCDE",5,1));op(&r,R54_EXTEND,"DATA       /TEST    TXT");r.buffer=buf;r.length=5;assert(!call(&r)&&r.result==5&&r.size==5);op(&r,R54_READ,"DATA       /TEST    TXT");r.buffer=buf;r.length=5;assert(!call(&r)&&r.result==5);char text[5];assert(ul_copy46(&shared.platform,space,buf,text,5,0)&&!memcmp(text,"ABCDE",5));op(&r,R54_ATTR,"DATA       /TEST    TXT");r.flags=1;assert(!call(&r));op(&r,R54_WRITE,"DATA       /TEST    TXT");r.buffer=buf;r.length=5;assert(call(&r)==REDE54_ERR);assert(ul_shell_service54(&service,&shared.platform,space,REDE54_FS,0x100000,0)==REDE54_ERR);fclose(service.disk);
 assert(ul_loader_destroy50(&loader)&&ul_process_exit(&ps,p->pid,0)&&ul_process_reap(&ps,p->pid));assert(!live);for(unsigned i=1;i<512;i++)assert(!used[i]);return 0;}'''
  with tempfile.TemporaryDirectory() as d:
   t=pathlib.Path(d);(t/'test.c').write_text(source);(t/'bundle').write_bytes(build_bundle(ROOT/'dist/shell54'))
   with (t/'disk').open('wb') as f:f.truncate(131072*512)
   subprocess.run(['cc','-DREDE_DOS_HOST','-Wall','-Wextra','-Werror','-I',str(K),str(t/'test.c'),*(str(p) for p in sorted(K.glob('*.c'))),str(ROOT/'src/native/fat32.c'),'-o',str(t/'test')],check=True)
   subprocess.run([str(t/'test'),str(t/'bundle'),str(t/'disk')],check=True)
