/* Exercise the real supervisor's ownership and FAT32 format on private RAM. */
#define main prior_storage115_main
#include "storage115_host.c"
#undef main
#define TEST_SECTORS197 131072u
static unsigned char *disk197;
static unsigned writes197;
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
    if (l >= TEST_SECTORS197) return -1;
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
#include "../userland/printing/settings209.h"
int main(void){
    disk197=calloc(TEST_SECTORS197,512);assert(disk197);
    ul_backend backend;assert(ul_platform_backend(&p,&backend)&&backend.create(backend.ctx,&space));assert(backend.map(backend.ctx,space,req,0,4096,0xc0000000u));
    service.probe=probe197;service.read=read197;service.write=write197;
    assert(issue197(R54_FORMAT_PREPARE));assert(issue197(R54_FORMAT_COMMIT));assert(issue197(R54_MOUNT));
    rede_request54 r;print_settings209 cfg,out;psdefaults209(&cfg);pscopy209(cfg.token,"token_abcdefghijklmnop",65);assert(psvalid209(&cfg));
    op(&r,R54_PRINT_GET209);assert(call(&r));
    op(&r,R54_PRINT_SET209);memcpy(r.path,&cfg,sizeof cfg);assert(!call(&r));
    op(&r,R54_PRINT_GET209);assert(!call(&r));memcpy(&out,r.path,sizeof out);assert(!memcmp(&out,&cfg,sizeof cfg));
    pscopy209(cfg.port,"9400",6);op(&r,R54_PRINT_SET209);memcpy(r.path,&cfg,sizeof cfg);assert(!call(&r));
    /* Simulate reboot, mounting the same disk. */
    service.mounted=0;memset(&service.fs,0,sizeof service.fs);
    op(&r,R54_PRINT_GET209);assert(!call(&r));memcpy(&out,r.path,sizeof out);assert(!memcmp(&out,&cfg,sizeof cfg));
    /* Corrupt primary: identical backup must survive. */
    fatfile f;assert(!fat_open(&service.fs,"WIN32      /HIVESA  R32",&f));assert(!fat_seek(&f,0));unsigned char z[512]={0};u32 n=0;assert(!fat_write(&f,z,512,&n)&&n==512);
    op(&r,R54_PRINT_GET209);assert(!call(&r));memcpy(&out,r.path,sizeof out);assert(!strcmp(out.port,"9400"));
    pscopy209(cfg.token,"short",65);op(&r,R54_PRINT_SET209);memcpy(r.path,&cfg,sizeof cfg);assert(call(&r));
    op(&r,R54_DELETE);strcpy(r.path,"WIN32      /HIVESA  R32");assert(call(&r));
    op(&r,R54_PRINT_GET209);assert(!call(&r));memcpy(&out,r.path,sizeof out);assert(!strcmp(out.port,"9400"));
    free(disk197);puts("Stage209 registry: real FAT32, validation, persistent reload, CRC recovery and protected hive OK");return 0;
}
