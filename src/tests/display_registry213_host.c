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
int main(void){
    disk197=calloc(TEST_SECTORS197,512);assert(disk197);
    ul_backend backend;assert(ul_platform_backend(&p,&backend)&&backend.create(backend.ctx,&space));assert(backend.map(backend.ctx,space,req,0,4096,0xc0000000u));
    service.probe=probe197;service.read=read197;service.write=write197;
    assert(issue197(R54_FORMAT_PREPARE));assert(issue197(R54_FORMAT_COMMIT));assert(issue197(R54_MOUNT));
    service.shell_space70=space;
    rede_request54 r;
    op(&r,R54_DISPLAY_GET213);assert(call(&r));
    for(unsigned m=0;m<DISPLAY213_COUNT;m++){
        op(&r,R54_DISPLAY_SET213);r.offset=m;assert(!call(&r));
        service.mounted=0;memset(&service.fs,0,sizeof service.fs);
        op(&r,R54_DISPLAY_GET213);assert(!call(&r)&&r.offset==m);
    }
    op(&r,R54_DISPLAY_SET213);r.offset=7;assert(call(&r));
    op(&r,R54_DELETE);strcpy(r.path,"WIN32      /HIVESA  R32");assert(call(&r));
    fatfile f;assert(!fat_open(&service.fs,"WIN32      /HIVESA  R32",&f));assert(!fat_seek(&f,0));unsigned char z[512]={0};u32 n=0;assert(!fat_write(&f,z,512,&n)&&n==512);
    op(&r,R54_DISPLAY_GET213);assert(!call(&r)&&r.offset==6);
    service.shell_space70=0;op(&r,R54_DISPLAY_SET213);r.offset=0;assert(call(&r));
    free(disk197);puts("Stage213 display registry: all seven modes, remount, CRC fallback, invalid mode and protection OK");return 0;
}
