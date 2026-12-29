/* Exercise real DOS dispatcher with private page tables and in-memory FAT32. */
#include "../kernel/userland/dos21_288.h"
#include "../kernel/userland/invoke.h"
#include "../common/dos21_287.h"
#include "../common/dos21_288.h"
#include "../common/dos21_386.h"
#include "../kernel/userland/boot/dos_exec289.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SECTORS 16384u
#define SPF (SECTORS/128u)
#define DATA (1u+2u*SPF)
#define PAGES 256u
#define U UL_USER_LOW
#define CODE (U+4096)
static unsigned char disk[SECTORS][512], pool[PAGES][4096], used[PAGES], blank[4096];
static ul32 kd[1024], epoch=1;
static ul_processes ps;
static ul_platform43 platform;
static ul8 iso_disk[5][ISO_BLOCK];
static int iso_rd(void *c,ul32 l,void *b){(void)c;if(l<20||l>24)return -1;memcpy(b,iso_disk[l-20],ISO_BLOCK);return 0;}
static iso_fs55 iso={.read=iso_rd,.blocks=25,.capacity=25,.root={20,ISO_BLOCK,2},.mounted=1};
static int rd(void *c,u32 l,void *b){(void)c;if(l>=SECTORS)return -1;memcpy(b,disk[l],512);return 0;}
static int wr(void *c,u32 l,void *b){(void)c;if(l>=SECTORS)return -1;memcpy(disk[l],b,512);return 0;}
static fat32 fs={0,rd,wr,SECTORS,1,DATA,SECTORS-DATA,2,SPF,1,2};
static ul32 pa(void *c){(void)c;for(unsigned i=1;i<PAGES;i++)if(!used[i]){used[i]=1;return i*4096;}return 0;}
static void pf(void *c,ul32 p){(void)c;assert(p/4096<PAGES&&used[p/4096]);used[p/4096]=0;}
static void *phys(void *c,ul32 p){(void)c;return p/4096<PAGES?pool[p/4096]+p%4096:0;}
static void *alloc(void *c,ul32 n){(void)c;return malloc(n);}
static void release(void *c,void *p){(void)c;free(p);}
static fat32 *vol(void *c,const char *path,int write,ul32 *e){(void)c;(void)write;*e=epoch;return strcmp(path,"PAGEFILESYS")?&fs:0;}
static ul32 env(void *c,const char *s){(void)c;(void)s;return 1;}
static unsigned exec_mock(void *c,ul_process *p,const char *name,ul32 *result,ul32 *resident){(void)c;assert(p->pid==1&&!strcmp(name,"TEST.EXE"));*result=7;*resident=0;return 0;}
static int callback(void *c,ul_process *p,ul32 a,const ul32 *args,ul32 *v){(void)c;assert(p->pid==2&&a==CODE&&p->state==UL_RESIDENT);*v=args[0]+42;return 1;}
static ul_trap46 call(ul_gate49 *g,ul32 ax,ul32 bx,ul32 cx,ul32 dx,int err){ul_trap46 f={.eax=ax,.ebx=bx,.ecx=cx,.edx=dx,.cs=0x1b,.flags=0x202,.saved_esp=DOS21_MARK287};assert(!ul_trap_dispatch49(g,&f));assert(!!(f.flags&1)==!!err);if(err)assert(f.eax==(ul32)err);return f;}
static void put(ul_process *p,ul32 a,const char *s){assert(ul_copy46(&platform,p->space,a,(void*)s,strlen(s)+1,1));}
static void setup(ul_backend *b,unsigned i){ul32 s;assert(b->create(b->ctx,&s));ps.slots[i]=(ul_process){.pid=i+1,.space=s,.state=UL_RUNNING,.base=CODE,.size=4096,.entry=CODE,.stack=UL_STACK_TOP};assert(b->map(b->ctx,s,U,blank,4096,0xc0000000u));assert(b->map(b->ctx,s,CODE,blank,4096,0x60000000u));assert(b->map(b->ctx,s,UL_STACK_TOP-4096,blank,4096,0xc0000000u));}
static int enter_mock(void *opaque,ul32 space,ul32 entry,ul32 sp,ul32 *code){(void)space;(void)entry;(void)sp;ul_context46 *cpu=opaque;ul_gate49 *g=cpu->opaque;call(g,0x2560,0,0,CODE,0);ul_trap46 f={.eax=0x3109,.edx=16,.cs=0x1b,.flags=0x202,.saved_esp=DOS21_MARK287};assert(cpu->dispatch(cpu->opaque,&f)==1);*code=cpu->result;return 1;}
/* Minimal PE32 pair with a genuine import descriptor, IAT and DLL export. */
enum { LINK_IMAGE_SIZE=0x600, LINK_DLL_BASE=0x61100000, LINK_EXE_BASE=0x64010000 };
static void linked_fixture(ul8 *image, int dll)
{
    memset(image,0,LINK_IMAGE_SIZE);
    memcpy(image,"MZ",2);
    ul_put32(image+60,0x80);
    ul8 *header=image+0x80,*opt=header+24;
    memcpy(header,"PE",2);
    ul_put32(header+4,0x0002014c);
    ul_put32(header+20,dll?0x210200e0:0x010200e0);
    ul_put32(opt,0x10b);
    ul_put32(opt+16,dll?0:0x1000);
    ul_put32(opt+28,dll?LINK_DLL_BASE:LINK_EXE_BASE);
    ul_put32(opt+32,0x1000);
    ul_put32(opt+36,0x200);
    ul_put32(opt+56,0x3000);
    ul_put32(opt+60,0x200);
    ul_put32(opt+68,3);
    ul_put32(opt+92,16);
    ul8 *section=opt+224;
    for(unsigned i=0;i<2;i++,section+=40){
        memcpy(section,i?".rdata":".text",i?6:5);
        ul_put32(section+8,0x200);
        ul_put32(section+12,0x1000*(i+1));
        ul_put32(section+16,0x200);
        ul_put32(section+20,0x200*(i+1));
        ul_put32(section+36,i?0x40000040:0x60000020);
    }
    image[0x200]=0xc3;
    ul8 *table=image+0x400;
    if(dll){
        ul_put32(opt+96,0x2000);
        ul_put32(opt+100,0x80);
        ul_put32(table+12,0x2050);
        ul_put32(table+16,1);
        ul_put32(table+20,1);
        ul_put32(table+24,1);
        ul_put32(table+28,0x2028);
        ul_put32(table+32,0x202c);
        ul_put32(table+36,0x2030);
        ul_put32(table+40,0x1000);
        ul_put32(table+44,0x2062);
        memcpy(table+0x50,"KERNEL32.DLL",13);
    }else{
        ul_put32(opt+104,0x2000);
        ul_put32(opt+108,40);
        ul_put32(table,0x2040);
        ul_put32(table+12,0x2030);
        ul_put32(table+16,0x2050);
        ul_put32(table+0x40,0x2060);
        ul_put32(table+0x50,0x2060);
        memcpy(table+0x30,"kernel32.dll",13);
    }
    memcpy(table+0x62,"StartProcess",13);
}
static fat32 *test_removable(void *ctx,char drive)
{
    assert(drive=='E');
    return ctx;
}

static void test_removable_exec(ul_backend *b)
{
    ul8 image[LINK_IMAGE_SIZE],*loaded=0;
    ul32 size,written;
    linked_fixture(image,0);
    fatfile file;
    assert(!fat_create(&fs,"USBTEST EXE",&file));
    assert(!fat_write_extend(&file,image,sizeof image,&written)&&written==sizeof image);
    dos_exec_source289 source={.ctx=&fs,.backend=b,.removable=test_removable};
    assert(!dos_image_load289(&source,"e:/usbtest.exe",0,&loaded,&size));
    assert(size==sizeof image&&!memcmp(loaded,image,size));
    b->release(b->ctx,loaded);
    assert(dos_image_load289(&source,"E:/ABSENT.EXE",0,&loaded,&size)==2&&!loaded);
    source.ctx=0;
    assert(dos_image_load289(&source,"E:/USBTEST.EXE",0,&loaded,&size)==2&&!loaded);
}

static int trusted386(void *ctx,const char *path,const ul_backend *b,ul8 **out,ul32 *size)
{
    assert(!strcmp(path,"DBASE      /KERNEL32DLL"));
    (*(unsigned *)ctx)++;
    *size=LINK_IMAGE_SIZE;
    *out=b->alloc(b->ctx,*size);
    assert(*out);
    linked_fixture(*out,1);
    return 1;
}
static int enter_exit386(void *opaque,ul32 space,ul32 entry,ul32 sp,ul32 *code)
{
    (void)space;(void)entry;(void)sp;
    ul_context46 *cpu=opaque;
    ul_gate49 *gate=cpu->opaque;
    call(gate,0x3100,0,0,16,1);
    ul_trap46 trap={.eax=REDE_DOS21_EXIT32,.edx=0x12345678,
                    .cs=0x1b,.flags=0x202,.saved_esp=DOS21_MARK287};
    assert(cpu->dispatch(cpu->opaque,&trap)==1&&gate->completion==2);
    *code=cpu->result;
    return 1;
}
static void test_linked386(const ul_backend *b)
{
    ul_loader50 loader;
    ul_pe pe;
    ul32 base;
    unsigned sub,calls=0;
    for(unsigned attempt=0;attempt<3;attempt++){
        ul8 *image=b->alloc(b->ctx,LINK_IMAGE_SIZE);
        assert(image);
        linked_fixture(image,0);
        if(attempt==1)memcpy(image+0x430,"TVISION.DLL",12);
        if(attempt==2)image[0x462]='X'; /* Missing DLL export. */
        assert(!dos_image_validate289(image,LINK_IMAGE_SIZE,&pe,&base,&sub));
        assert(sub==3&&base==LINK_EXE_BASE);
        ul8 *mapped=b->alloc(b->ctx,pe.size);
        assert(mapped&&ul_pe_map(image,LINK_IMAGE_SIZE,&pe,mapped,pe.size,base));
        assert(dos_imports386(&pe,mapped)==(attempt!=1));
        b->release(b->ctx,mapped);
        dos_link_source386 source={image,LINK_IMAGE_SIZE,trusted386,&calls};
        ul_process *child=dos_link_spawn386(&loader,&ps,&platform,0,&fs,base,&source);
        assert(!source.image);
        if(attempt){
            assert(!child&&loader.spawn_error229==UL_SPAWN_IMPORT229);
            continue;
        }
        ul32 address,code;
        assert(child&&calls==1&&!loader.source&&!loader.source_ctx&&!loader.fs);
        assert(ul_copy46(&platform,child->space,base+0x2050,&address,4,0));
        assert(address==LINK_DLL_BASE+0x1000);
        ul_invoker50 inv={.service={.platform=&platform,.processes=&ps,.dos21=env,
                                   .dos_standalone288=DOS386_LINKED},.enter=enter_exit386};
        assert(ul_exec50(&inv,child->pid,&code)&&code==0x12345678&&child->exit_code==code);
        assert(ul_loader_destroy50(&loader)&&ul_process_reap(&ps,child->pid));
    }
    assert(calls==2);
}

typedef struct {
    ul32 start_ax, child_eax, child_edx, result;
} dos_exit_case;

static int enter_dos_exit(void *opaque,ul32 space,ul32 entry,ul32 sp,ul32 *code)
{
    (void)space;
    (void)entry;
    (void)sp;
    ul_context46 *cpu=opaque;
    ul_gate49 *gate=cpu->opaque;
    const dos_exit_case *test=gate->service->dos21_ctx;
    ul_trap46 trap={.eax=test->child_eax,.edx=test->child_edx,.cs=0x1b,
                    .flags=0x202,.saved_esp=DOS21_MARK287};
    assert(cpu->dispatch(cpu->opaque,&trap)==1&&gate->completion==2);
    *code=cpu->result;
    return 1;
}

static unsigned exec_dos_exit(void *opaque,ul_process *parent,const char *name,
                              ul32 *result,ul32 *resident)
{
    assert(parent->pid==1&&!strcmp(name,"CHILD.EXE"));
    ul_invoker50 inv={.service={.platform=&platform,.processes=&ps,.dos21=env,
                               .dos21_ctx=opaque},.enter=enter_dos_exit};
    *resident=0;
    return ul_exec50(&inv,2,result)?0:11;
}

static void test_dos_exit_to_parent(ul_backend *b)
{
    dos_exit_case cases[]={
        {0x4b00,0xdead4c10,0x87654321,0x00000010},
        {REDE_DOS21_EXEC,0x4c10,0,0x00000010},
        {0x4b00,0x4c00,0xffffffff,0},
        {0x4b00,0x4cff,0,0x000000ff},
        {REDE_DOS21_EXEC,REDE_DOS21_EXIT32,0x12345678,0x12345678}
    };
    setup(b,0);
    ul_process *parent=&ps.slots[0],*child=&ps.slots[1];
    put(parent,U,"CHILD.EXE");
    for(unsigned i=0;i<sizeof cases/sizeof cases[0];i++){
        setup(b,1);
        child->state=UL_READY;
        ul_service49 service={.platform=&platform,.processes=&ps,.pid=1,.dos21=env,
                              .dos21_ctx=&cases[i],.dos_exec288=exec_dos_exit};
        ul_context46 cpu={0};
        ul_gate49 gate={.cpu=&cpu,.service=&service,.call_mode=1};
        ul_trap46 returned=call(&gate,cases[i].start_ax,0,0,U,0);
        assert(returned.eax==cases[i].result&&returned.ebx==0);
        assert(parent->state==UL_RUNNING&&gate.completion==0);
        assert(child->state==UL_EXITED&&child->exit_code==cases[i].result);
        assert(ul_process_reap(&ps,child->pid));
    }
    assert(ul_process_exit(&ps,parent->pid,0)&&ul_process_reap(&ps,parent->pid));
}

int main(int argc,char **argv){
    memset(disk[1]+8,255,4);memcpy(disk[1+SPF],disk[1],512);
    platform=(ul_platform43){0,kd,pa,pf,phys,alloc,release};ul_backend b;assert(ul_platform_backend(&platform,&b)&&ul_process_init(&ps,&b));setup(&b,0);setup(&b,1);
    ul_process *p=&ps.slots[0],*q=&ps.slots[1];
    ul_service49 t={.platform=&platform,.processes=&ps,.pid=1,.dos21=env,.dos_volume288=vol,.dos_standalone288=1,.dos_exec288=exec_mock,.dos_callback288=callback};ul_context46 cpu={0};ul_gate49 g={.cpu=&cpu,.service=&t,.call_mode=1};
    char path[256];assert(ul_dos_path288("C:\\foo\\bar.txt",path)&&!strcmp(path,"FOO        /BAR     TXT"));assert(!ul_dos_path288("../X",path)&&!ul_dos_path288("CON",path));
    put(p,U,"Hello$");assert(call(&g,0x0900,0,0,U,0).eax==0x24);assert(call(&g,0xfedc,0,32,U+100,0).eax==5);char buf[32]={0};assert(ul_copy46(&platform,p->space,U+100,buf,5,0)&&!strcmp(buf,"Hello"));call(&g,0x0900,0,0,1,5);
    put(p,U,"C:\\TEST.TXT");ul32 h=call(&g,0x3c00,0,0,U,0).eax;assert(h==5);put(p,U+100,"abcdef");assert(call(&g,0x4000,h,6,U+100,0).eax==6);call(&g,0x3f00,h,1,1,5);
    t.pid=2;put(q,U,"C:\\TEST.TXT");call(&g,0x3f00,h,1,U+100,6);call(&g,0x3d00,0,0,U,32);t.pid=1;
    call(&g,0x3e00,h,0,0,0);call(&g,0x3e00,h,0,0,6);h=call(&g,0x3d00,0,0,U,0).eax;assert(call(&g,0x3f00,h,32,U+100,0).eax==6);assert(ul_copy46(&platform,p->space,U+100,buf,6,0)&&!memcmp(buf,"abcdef",6));assert(call(&g,0x3f00,h,1,U+100,0).eax==0);call(&g,0x4000,h,1,U+100,5);call(&g,0x3e00,h,0,0,0);
    h=call(&g,0x3d02,0,0,U,0).eax;assert(call(&g,0x3f00,h,2,U+100,0).eax==2);call(&g,0x4000,h,0,0,0);fatfile file;assert(!fat_open(&fs,"TEST    TXT",&file)&&file.size==2);epoch++;call(&g,0x3f00,h,1,U+100,6);call(&g,0x3e00,h,0,0,0);disk[file.dir_lba][file.dir_off+11]|=1;call(&g,0x3c00,0,0,U,5);
    /* ISO directory record TEST.TXT;1, both-endian extent and size. */
    ul8 *r=iso_disk[0];r[0]=44;r[2]=21;r[9]=21;r[10]=3;r[17]=3;r[28]=1;r[31]=1;r[32]=10;memcpy(r+33,"TEST.TXT;1",10);memcpy(iso_disk[1],"ISO",3);
    t.dos_iso288=&iso;put(p,U,"D:\\TEST.TXT");h=call(&g,0x3d00,0,0,U,0).eax;assert(call(&g,0x3f00,h,10,U+100,0).eax==3);assert(ul_copy46(&platform,p->space,U+100,buf,3,0)&&!memcmp(buf,"ISO",3));call(&g,0x4000,h,1,U+100,5);call(&g,0x3e00,h,0,0,0);call(&g,0x3c00,0,0,U,5);
    ul32 a=call(&g,0x4800,256,0,0,0).eax;assert(ul_user_range(&platform,p->space,a,4096,1));call(&g,0x4900,a,0,0,0);call(&g,0x4900,a,0,0,9);call(&g,0x4800,0xffffffffu,0,0,8);
    call(&g,0x2521,0,0,CODE,5);call(&g,0x2561,0,0,U,5);call(&g,0x2561,0,0,CODE,0);assert(call(&g,0x3561,0,0,0,0).ebx==CODE);ul_trap46 f={.eax=7,.eip=CODE+128,.esp=UL_STACK_TOP-64,.flags=0x203,.saved_esp=DOS288_VECTOR_MARK+1};assert(!ul_trap_dispatch49(&g,&f)&&f.eip==CODE&&f.esp==UL_STACK_TOP-96&&!(f.flags&1));ul32 words[8];assert(ul_copy46(&platform,p->space,f.esp,words,sizeof words,0)&&words[0]==CODE+128&&words[1]==7);call(&g,0x2561,0,0,0,0);
    put(p,U,"TEST.EXE");assert(call(&g,0x4b00,0,0,U,0).eax==7);assert(call(&g,REDE_DOS21_EXEC,0,0,U,0).eax==7);call(&g,0x4b01,0,0,U,1);call(&g,0x4b00,1,0,U,1);
    q->state=UL_READY;ul_dos_state_get288(&ps,q,1)->parent=p->pid;ul_invoker50 inv={.service=t,.enter=enter_mock};ul32 code;assert(ul_exec50(&inv,q->pid,&code)&&q->state==UL_RESIDENT&&code==9);f=(ul_trap46){.eax=7,.saved_esp=DOS288_VECTOR_MARK,.flags=0x203};assert(!ul_trap_dispatch49(&g,&f)&&f.eax==49&&!(f.flags&1));assert(call(&g,0x3560,0,0,0,0).edx==2);call(&g,0x2560,0,0,CODE,5);call(&g,0xfedd,2,0,0,0);assert(!ul_process_find(&ps,2));call(&g,0x3560,0,0,0,0);assert(ul_process_exit(&ps,1,0)&&ul_process_reap(&ps,1));
    /* Project 289: no catalog or kernel digest is supplied to the reader. */
    dos_exec_source289 source={0,vol,&iso,&b,0};
    char local[256];assert(dos21_local_path289(local,sizeof local,"C:\\BIN>","FRESH")&&!strcmp(local,"C:\\BIN/FRESH"));
    assert(!dos21_local_path289(local,sizeof local,"C:\\>","D:/FRESH.EXE"));
    assert(!dos21_local_path289(local,8,"C:\\BIN>","FRESH"));
    for(int i=1;i<argc;i++){
        FILE *fp=fopen(argv[i],"rb");assert(fp);unsigned char image[8192];size_t n=fread(image,1,sizeof image,fp);assert(feof(fp));fclose(fp);
        ul_pe pe;ul32 base,bytes;unsigned sub;ul8 *loaded=0;
        assert(!dos_image_validate289(image,(ul32)n,&pe,&base,&sub));
        assert(sub==2||sub==3);
        /* Different name and fresh bytes on FAT, regardless of build manifest. */
        fatfile ff;ul32 written;
        if(fat_open(&fs,"FRESH   EXE",&ff))assert(!fat_create(&fs,"FRESH   EXE",&ff));
        else assert(!fat_truncate(&ff,0));
        assert(!fat_write_extend(&ff,image,(ul32)n,&written)&&written==n);
        assert(!dos_image_load289(&source,"C:\\FRESH.EXE",0,&loaded,&bytes)&&bytes==n&&!memcmp(loaded,image,n));
        assert(!dos_image_validate289(loaded,bytes,&pe,&base,&sub));
        ul_process *x=ul_process_create(&ps,loaded,bytes,base);assert(x&&x->base==base);
        if(pe.base<UL_USER_LOW){
            ul32 target,value;assert(x->base==UL_USER_LOW);
            assert(ul_copy46(&platform,x->space,x->entry+1,&target,4,0));
            assert(ul_copy46(&platform,x->space,target,&value,4,0)&&value==1234567);
        }
        b.release(b.ctx,loaded);ul32 pid=x->pid;assert(ul_process_exit(&ps,pid,0)&&ul_process_reap(&ps,pid));
        assert(!dos_image_load289(&source,"fresh",1,&loaded,&bytes)&&bytes==n);b.release(b.ctx,loaded);
        /* Direct ISO path, no registered name. */
        memset(iso_disk,0,sizeof iso_disk);r=iso_disk[0];r[0]=46;r[2]=21;r[9]=21;
        r[10]=(ul8)n;r[11]=(ul8)(n>>8);r[16]=(ul8)(n>>8);r[17]=(ul8)n;
        r[28]=1;r[31]=1;r[32]=11;memcpy(r+33,"FRESH.EXE;1",11);
        memcpy((ul8*)iso_disk+ISO_BLOCK,image,n);iso.cache_valid=0;
        assert(!dos_image_load289(&source,"D:/FRESH.EXE",1,&loaded,&bytes)&&bytes==n&&!memcmp(loaded,image,n));
        b.release(b.ctx,loaded);
        assert(dos_image_load289(&source,"D:/MISSING.EXE",0,&loaded,&bytes)==2&&!loaded);
        assert(dos_image_load289(&source,"C:/../FRESH.EXE",0,&loaded,&bytes)==3&&!loaded);
        assert(dos_image_load289(&source,"E:/FRESH.EXE",0,&loaded,&bytes)==15&&!loaded);
        /* Reject malformed images, unsupported subsystem, DLL and import dirs. */
        ul32 h=ul_get32(image+60);ul8 saved=image[0];image[0]=0;
        assert(dos_image_validate289(image,(ul32)n,&pe,&base,&sub)==11);image[0]=saved;
        saved=image[h+92];image[h+92]=1;
        assert(dos_image_validate289(image,(ul32)n,&pe,&base,&sub)==11);image[h+92]=saved;
        saved=image[h+23];image[h+23]|=0x20;
        assert(dos_image_validate289(image,(ul32)n,&pe,&base,&sub)==11);image[h+23]=saved;
        ul32 imp=ul_get32(image+h+24+104),isz=ul_get32(image+h+24+108);
        ul_put32(image+h+24+104,0x1000);ul_put32(image+h+24+108,20);
        assert(dos_image_validate289(image,(ul32)n,&pe,&base,&sub)==11);
        ul_put32(image+h+24+104,imp);ul_put32(image+h+24+108,isz);
        assert(dos_image_validate289(image,64,&pe,&base,&sub)==11);
    }
    test_removable_exec(&b);
    test_linked386(&b);
    test_dos_exit_to_parent(&b);
    for(unsigned i=1;i<PAGES;i++)assert(!used[i]);
    puts("DOS21 output, FAT/ISO file I/O, handle isolation, memory, vectors, TSR lifecycle, EXEC dispatch, dynamic FAT/ISO PE loading, trusted DLL imports and DOS/DWORD exit codes in parent EAX OK");return 0;
}
