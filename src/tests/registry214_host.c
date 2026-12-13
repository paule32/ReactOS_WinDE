/* Exercise the real supervisor's ownership and FAT32 format on private RAM. */
#define main prior_storage115_main
#include "storage115_host.c"
#undef main
#define TEST_SECTORS197 131072u
static unsigned char *disk197;
static unsigned writes197;
static int deny_write228;
static int probe197(void *c, ul32 *n)
{
    (void)c;
    *n = TEST_SECTORS197;
    return 0;
}
static int read197(void *c, u32 l, void *b)
{
    (void)c;
    if (l >= TEST_SECTORS197) return -1;
    memcpy(b, disk197 + (size_t)l*512u, 512);
    return 0;
}
static int write197(void *c, u32 l, void *b)
{
    (void)c;
    if (l >= TEST_SECTORS197 || deny_write228) return -1;
    memcpy(disk197 + (size_t)l*512u, b, 512);
    writes197++;
    return 0;
}
static int issue197(unsigned op197)
{
    rede_request54 r;
    op(&r, op197);
    return call(&r) == 0;
}
#include "../native/registry_blob214.h"
static int memory_read214(void *c,u32 off,void *b,u32 n){memcpy(b,(u8*)c+off,n);return 0;}
int main(void){
    disk197=calloc(TEST_SECTORS197,512);assert(disk197);
    ul_backend backend;assert(ul_platform_backend(&p,&backend)&&backend.create(backend.ctx,&space));assert(backend.map(backend.ctx,space,req,0,4096,0xc0000000u));
    service.probe=probe197;service.read=read197;service.write=write197;
    assert(issue197(R54_FORMAT_PREPARE));assert(issue197(R54_FORMAT_COMMIT));assert(issue197(R54_MOUNT));service.shell_space70=space;
    fat32 *fs=&service.fs;u8 snap[REG214_SIZE],saved[REG214_SIZE],old[512]={0};u32 seq;int which;fatfile f;
    reg214_defaults(snap);assert(!reg214_set(snap,"OtherSetting",1,"preserved",10));
    assert(!reg214_commit_one(fs,"WIN32      /HIVES   R32",snap,3));
    print_settings209 cfg={0};strcpy(cfg.server,"10.0.2.2");strcpy(cfg.port,"9200");strcpy(cfg.queue,"office");strcpy(cfg.token,"abcdefghijklmnop");
    reg214_put(old,0x39325052);reg214_put(old+4,2);memcpy(old+12,&cfg,sizeof cfg);reg214_put(old+8,reg214_crc(old,512,1));
    assert(!fat_create(fs,"WIN32      /PRINT   R32",&f));assert(!fat_grow(&f,1024));assert(!reg214_write(&f,0,old,512));
    memset(old,0,512);reg214_put(old,0x33324452);reg214_put(old+4,2);reg214_put(old+12,6);reg214_put(old+8,reg214_crc(old,512,1));
    assert(!fat_create(fs,"WIN32      /DISPLAY R32",&f));assert(!fat_grow(&f,1024));assert(!reg214_write(&f,0,old,512));
    assert(!reg214_open(fs,snap,&seq,&which)&&seq==1&&which==1);
    assert(!strcmp((char*)reg214_value(snap,"OtherSetting",0)+44,"preserved"));assert(reg214_get(reg214_value(snap,"DisplayMode",0)+44)==6);
    print_settings209 check;assert(!reg214_print_get(snap,&check)&&!memcmp(&cfg,&check,sizeof cfg));
    assert(fat_open(fs,"WIN32      /HIVES   R32",&f));assert(fat_open(fs,"WIN32      /PRINT   R32",&f));assert(fat_open(fs,"WIN32      /DISPLAY R32",&f));
    memcpy(saved,snap,sizeof snap);
    assert(!fat_open(fs,REG214_B,&f)&&!reg214_slot(&f,0,snap,&seq)&&!memcmp(saved,snap,sizeof snap));
    /* Simulate power loss between committing the first and second copies. */
    u8 mode[4];reg214_put(mode,5);assert(!reg214_set(snap,"DisplayMode",4,mode,4));assert(!reg214_commit_one(fs,REG214_B,snap,2));
    assert(!reg214_open(fs,saved,&seq,&which)&&seq==2&&which==1&&!memcmp(saved,snap,sizeof snap));
    assert(!fat_open(fs,REG214_A,&f));memset(old,0,512);assert(!reg214_write(&f,0,old,512));
    assert(!reg214_open(fs,saved,&seq,&which)&&seq==2&&which==1&&!memcmp(saved,snap,sizeof snap));
    u8 *payload=malloc(32767),*got=malloc(32767);assert(payload&&got);for(unsigned i=0;i<32767;i++)payload[i]=(u8)(i*13u);
    assert(!reg214_blob_save(fs,32767,memory_read214,payload));reg214_blob blob;assert(!reg214_blob_load(fs,&f,&blob,&which)&&blob.len==32767);
    assert(!reg214_blob_source(&f,0,got,blob.len)&&!memcmp(payload,got,blob.len));
    assert(!reg214_set(snap,"DisplayMode",4,mode,4));assert(!reg214_commit(fs,snap,seq,1));
    assert(!reg214_blob_load(fs,&f,&blob,&which));assert(!reg214_blob_source(&f,0,got,blob.len)&&!memcmp(payload,got,blob.len));
    assert(!fat_open(fs,REG214_A,&f)&&!reg214_write(&f,REG214_BLOB_DATA,old,512));
    assert(!reg214_blob_load(fs,&f,&blob,&which)&&(which&3)==2);assert(!reg214_blob_commit_one(fs,REG214_A,&blob,reg214_blob_source,&f));
    assert(!reg214_blob_load(fs,&f,&blob,&which)&&which==1);
    const u32 userbuf=0x63100000u;assert(backend.map(backend.ctx,space,userbuf,0,32768,0xc0000000u));
    rede_request54 r;assert(ul_copy46(&p,space,userbuf,payload,32767,1));
    op(&r,R54_FTP_SET214);r.buffer=userbuf;r.length=32767;assert(!call(&r)&&r.result==32767);
    memset(got,0,32767);assert(ul_copy46(&p,space,userbuf,got,32767,1));
    op(&r,R54_FTP_GET214);r.buffer=userbuf;r.length=32768;assert(!call(&r)&&r.result==32767);
    assert(ul_copy46(&p,space,userbuf,got,32767,0)&&!memcmp(got,payload,32767));
    /* Power-off must refuse any failed write or invalid pair, and repair a
       single valid registry/FTP copy without changing unrelated values. */
    assert(!fat_open(fs,REG214_B,&f)&&!reg214_write(&f,0,old,512));
    assert(!reg214_write(&f,REG214_BLOB_DATA,old,512));
    assert(ul_registry_flush228(&service));
    u32 aseq,bseq;assert(!fat_open(fs,REG214_A,&f)&&!reg214_slot(&f,0,snap,&aseq));
    assert(!fat_open(fs,REG214_B,&f)&&!reg214_slot(&f,0,saved,&bseq));
    assert(aseq==bseq&&!memcmp(snap,saved,sizeof snap));
    assert(!strcmp((char*)reg214_value(snap,"OtherSetting",0)+44,"preserved"));
    assert(!reg214_blob_load(fs,&f,&blob,&which)&&which==1);
    assert(!reg214_blob_source(&f,0,got,blob.len)&&!memcmp(payload,got,blob.len));
    deny_write228=1;assert(!ul_registry_flush228(&service));deny_write228=0;
    assert(ul_registry_flush228(&service));
    service.locked=1;assert(!ul_registry_flush228(&service));service.locked=0;
    assert(!fat_open(fs,REG214_A,&f)&&!reg214_write(&f,0,old,512));
    assert(!fat_open(fs,REG214_B,&f)&&!reg214_write(&f,0,old,512));
    unsigned before=writes197;assert(!ul_registry_flush228(&service)&&writes197==before);
    puts("Stage228: full hive/FTP sync, redundant repair, write error and invalid-pair refusal OK");
    free(payload);free(got);free(disk197);puts("Stage214: legacy merge, unrelated value preservation, interrupted commit, CRC recovery, 32767-byte FTP value and CM isolation OK");return 0;
}
