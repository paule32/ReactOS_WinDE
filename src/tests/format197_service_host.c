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
int main(void)
{
    disk197 = calloc(TEST_SECTORS197, 512);
    assert(disk197);
    ul_backend backend;
    assert(ul_platform_backend(&p, &backend) && backend.create(backend.ctx, &space));
    assert(backend.map(backend.ctx, space, req, 0, 4096, 0xc0000000u));
    service.probe = probe197;
    service.read = read197;
    service.write = write197;
    service.foreground141 = 1;
    assert(!issue197(R54_FORMAT_PREPARE)); /* ordinary foreground app */
    service.format_space197 = space;
    service.foreground141 = 2;
    assert(!issue197(R54_FORMAT_PREPARE)); /* another app is active */
    service.foreground141 = 1;
    service.gui_documents = 1;
    assert(!issue197(R54_FORMAT_PREPARE));
    service.gui_documents = 0;
    assert(!issue197(R54_FORMAT_COMMIT)); /* no confirmation */
    assert(issue197(R54_FORMAT_PREPARE));
    assert(service.format_pending && service.format_owner141 == space && !writes197);
    assert(issue197(R54_FORMAT_CANCEL));
    assert(!service.format_pending && !writes197);
    assert(issue197(R54_FORMAT_PREPARE));
    disk197[0] = 1; /* identity changed after prepare */
    assert(!issue197(R54_FORMAT_COMMIT) && !writes197 && !service.format_pending);
    disk197[0] = 0;
    assert(issue197(R54_FORMAT_PREPARE));
    assert(issue197(R54_FORMAT_COMMIT));
    assert(writes197 && !service.format_pending);
    assert(issue197(R54_MOUNT));
    assert(service.mounted && service.fs.write && service.capacity == TEST_SECTORS197);
    rede_request54 r;
    op(&r, R54_MKDIR);
    strcpy(r.path,"TEST       ");
    assert(!call(&r));
    op(&r, R54_DIR);
    strcpy(r.path,"TEST       ");
    assert(!call(&r));
    free(disk197);
    puts("Stage197: kernel format guards, cancellation, disk identity, real FAT32 format/mount/mkdir OK");
    return 0;
}
