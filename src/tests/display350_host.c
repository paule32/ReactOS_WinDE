/* Exercise actual registry service with FAT32, real two-hive commits,
 * validated guest pointers and full monitor topology. */
#define main prior_storage115_main
#include "storage115_host.c"
#undef main
#define TEST_SECTORS197 131072u
static unsigned char *disk197;
static int probe197(void *c,u32 *n){(void)c;*n=TEST_SECTORS197;return 0;}
static int read197(void *c,u32 l,void *b){(void)c;if(l>=TEST_SECTORS197)return -1;memcpy(b,disk197+(size_t)l*512u,512);return 0;}
static int write197(void *c,u32 l,void *b){(void)c;if(l>=TEST_SECTORS197)return -1;memcpy(disk197+(size_t)l*512u,b,512);return 0;}
static int issue197(unsigned cmd){rede_request54 r;op(&r,cmd);return !call(&r);}
#include "../native/registry_graphics350.h"
static const u32 buf350=0x63100000u;
static void request350(rede_request54 *r,unsigned kind,unsigned generation){
    op(r,kind);r->buffer=buf350;r->length=DISPLAY350_BYTES;r->offset=generation;
}
int main(void){
    disk197=calloc(TEST_SECTORS197,512);assert(disk197);
    ul_backend b;assert(ul_platform_backend(&p,&b)&&b.create(b.ctx,&space));
    assert(b.map(b.ctx,space,req,0,4096,0xc0000000u));
    assert(b.map(b.ctx,space,buf350,0,4096,0xc0000000u));
    service.probe=probe197;service.read=read197;service.write=write197;
    assert(issue197(R54_FORMAT_PREPARE));assert(issue197(R54_FORMAT_COMMIT));assert(issue197(R54_MOUNT));
    service.shell_space70=space;
    rede_request54 r;vs297_config c,out;
    op(&r,R54_DISPLAY_SET213);r.offset=6;assert(!call(&r));
    request350(&r,R54_GRAPHICS_GET350,0);assert(!call(&r)&&r.result==1);
    unsigned gen=r.offset;
    assert(ul_copy46(&p,space,buf350,&c,sizeof c,0)&&c.count==1&&c.bpp==16&&c.monitors[0].width==800);
    c.count=16;c.bpp=32;
    for(unsigned i=1;i<16;i++)c.monitors[i]=(vm293_monitor){(int32_t)i*800,0,800,600,0,i,0};
    assert(!vs297_primary(&c,2));assert(!display350_move(&c,1,-100,100));assert(!display350_resolution(&c,1));
    assert(ul_copy46(&p,space,buf350,&c,sizeof c,1));
    request350(&r,R54_GRAPHICS_SET350,gen);assert(!call(&r)&&!r.flags&&r.offset==gen+1);
    unsigned persisted=r.offset;
    request350(&r,R54_GRAPHICS_SET350,gen);assert(call(&r)&&r.result==2);
    service.mounted=0;
    request350(&r,R54_GRAPHICS_GET350,0);assert(!call(&r)&&!r.result&&r.offset==persisted);
    assert(ul_copy46(&p,space,buf350,&out,sizeof out,0)&&!memcmp(&out,&c,sizeof c));
    op(&r,R54_DISPLAY_GET213);assert(!call(&r)&&r.offset==6);
    /* Invalid candidate and invalid pointer must not alter stored config. */
    out.bpp=15;assert(ul_copy46(&p,space,buf350,&out,sizeof out,1));
    request350(&r,R54_GRAPHICS_SET350,persisted);assert(call(&r));
    request350(&r,R54_GRAPHICS_GET350,0);r.buffer=0;assert(call(&r));
    out=display350_default();assert(ul_copy46(&p,space,buf350,&out,sizeof out,1));
    service.locked=1;request350(&r,R54_GRAPHICS_SET350,persisted);assert(call(&r));service.locked=0;
    request350(&r,R54_GRAPHICS_SET350,persisted);assert(!call(&r));
    u8 hive[REG214_SIZE];u32 seq;int which;
    assert(!reg214_load(&service.fs,hive,&seq,&which));
    assert(!rg350_get(hive,&c)&&!memcmp(&c,&out,sizeof c));
    for(unsigned i=1;i<RG350_CHUNKS;i++){char name[16];rg350_name(name,i);assert(!reg214_value(hive,name,0));}
    assert(reg214_get(reg214_value(hive,"DisplayMode",0)+44)==6);
    /* Full registry, partial chunks and corrupt pairs fail closed. */
    reg214_defaults(hive);
    for(unsigned i=0;i<32;i++){char name[16];snprintf(name,sizeof name,"Other%u",i);assert(!reg214_set(hive,name,4,&i,4));}
    assert(rg350_set(hive,&out));assert(rg350_get(hive,&c)==1);
    reg214_defaults(hive);assert(!rg350_set(hive,&out));assert(!reg214_set(hive,"GraphicsConfig1",3,&out,8));assert(rg350_get(hive,&c)<0);
    fatfile f;u8 zeros[512]={0};
    assert(!fat_open(&service.fs,REG214_A,&f)&&!reg214_write(&f,0,zeros,512));
    assert(!fat_open(&service.fs,REG214_B,&f)&&!reg214_write(&f,0,zeros,512));
    request350(&r,R54_GRAPHICS_GET350,0);assert(call(&r));
    request350(&r,R54_GRAPHICS_SET350,seq);assert(call(&r));
    free(disk197);puts("Project350: 16-monitor roundtrip, FAT persistence, generation conflict, isolation, bad pointer, locked and invalid hives OK");
    return 0;
}
