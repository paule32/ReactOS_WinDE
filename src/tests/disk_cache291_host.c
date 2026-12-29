/* Exercise the actual global cache, actual ATA PIO driver using the existing
 * task-file model, and the actual ISO9660 read path. No privileged I/O. */
#define main ata_regression_main
#include "ata_pio30_host.c"
#undef main
#include "../kernel/userland/disk_cache291.h"
#include "../kernel/userland/iso9660.h"
#include <stdio.h>
#include <stdlib.h>
#define MODEL_PAGES 64u
static u8 pmem[MODEL_PAGES][4096], owned[MODEL_PAGES];
static u32 free_pages=8192, active_pages, meta, fail_alloc;
static void *meta_alloc(void *ctx,u32 bytes){(void)ctx;void *p=calloc(1,bytes);if(p)meta++;return p;}
static void meta_free(void *ctx,void *p){(void)ctx;assert(meta && p);meta--;free(p);}
static u32 palloc(void *ctx){(void)ctx;if(fail_alloc)return 0;for(u32 i=1;i<MODEL_PAGES;i++)if(!owned[i]){assert(free_pages);owned[i]=1;free_pages--;active_pages++;return i*4096u;}return 0;}
static void pfree(void *ctx,u32 addr){(void)ctx;u32 i=addr/4096u;assert(i<MODEL_PAGES && owned[i] && active_pages);owned[i]=0;free_pages++;active_pages--;}
static void *physical(void *ctx,u32 addr){(void)ctx;u32 i=addr/4096u;return i<MODEL_PAGES && owned[i]?pmem[i]:0;}
static dc291_ops cache_ops={0,meta_alloc,meta_free,palloc,pfree,physical,&free_pages};
static void start(u32 n){assert(dc291_start(&cache_ops,n,4096));assert(meta==1 && !active_pages);}
static void stop(void){dc291_stop();assert(!meta && !active_pages);for(unsigned i=0;i<MODEL_PAGES;i++)assert(!owned[i]);}
static void unit(void)
{
    u8 input[4096],out[4096],untouched[4096];
    for(unsigned i=0;i<sizeof input;i++)input[i]=(u8)(i^(i>>9));
    memset(untouched,0xa5,sizeof untouched);
    memcpy(out,untouched,sizeof out);
    assert(!dc291_get(DC291_ATA_SLAVE,1,7,8,512,out));
    assert(!memcmp(out,untouched,sizeof out));
    assert(!dc291_start(&cache_ops,3,4096));
    start(16);
    assert(!dc291_get(DC291_ATA_SLAVE,1,7,8,512,out));
    dc291_put(DC291_ATA_SLAVE,1,7,8,512,input);
    assert(active_pages==2);
    assert(dc291_get(DC291_ATA_SLAVE,1,7,8,512,out) && !memcmp(out,input,4096));
    assert(dc291_get(DC291_ATA_SLAVE,1,8,1,512,out) && !memcmp(out,input+512,512));
    assert(!dc291_get(DC291_ATA_MASTER,1,7,8,512,out));
    assert(!dc291_get(DC291_ATA_SLAVE,2,7,8,512,out));
    assert(!dc291_get(DC291_BOOT_ISO,1,7,1,2048,out));
    dc291_put(DC291_BOOT_ISO,1,7,2,2048,input);
    assert(dc291_get(DC291_BOOT_ISO,1,7,2,2048,out) && !memcmp(out,input,4096));
    dc291_invalidate(DC291_ATA_SLAVE,1,8,1,512);
    memcpy(out,untouched,sizeof out);
    assert(!dc291_get(DC291_ATA_SLAVE,1,7,8,512,out) && !memcmp(out,untouched,4096));
    assert(dc291_get(DC291_ATA_SLAVE,1,7,1,512,out) && !memcmp(out,input,512));
    assert(dc291_get(DC291_BOOT_ISO,1,7,2,2048,out) && !memcmp(out,input,4096));
    dc291_forget(DC291_ATA_SLAVE,1);
    assert(!dc291_get(DC291_ATA_SLAVE,1,7,1,512,out));
    assert(!dc291_get(DC291_BOOT_ISO,1,0xffffffffu,2,2048,out));
    assert(!dc291_get(DC291_ATA_SLAVE,1,7,ATA_BATCH295+1,512,out));
    assert(!dc291_get(DC291_BOOT_ISO,1,7,1,512,out));
    /* Real PMM pressure drops clean pages; hysteresis blocks refill. */
    free_pages=4096;
    dc291_pressure();assert(!active_pages && dc291_snapshot().pressure_reclaims==1);
    dc291_put(DC291_ATA_SLAVE,1,7,1,512,input);assert(!active_pages);
    free_pages=8192;
    fail_alloc=1;dc291_put(DC291_ATA_SLAVE,1,7,1,512,input);assert(!active_pages);
    fail_alloc=0;dc291_put(DC291_ATA_SLAVE,1,7,1,512,input);assert(active_pages==1);
    stop();
    free_pages=8192;
    start(4); /* all blocks share one set; exact 4-way LRU */
    for(unsigned i=0;i<4;i++)dc291_put(DC291_ATA_SLAVE,1,i*8,1,512,input);
    assert(active_pages==4 && dc291_get(DC291_ATA_SLAVE,1,0,1,512,out));
    dc291_put(DC291_ATA_SLAVE,1,32,1,512,input);
    assert(dc291_snapshot().evictions==1 && active_pages==4);
    assert(!dc291_get(DC291_ATA_SLAVE,1,8,1,512,out));
    assert(dc291_get(DC291_ATA_SLAVE,1,0,1,512,out));
    assert(dc291_get(DC291_ATA_SLAVE,1,32,1,512,out));
    stop();
    free_pages=4096;assert(!dc291_start(&cache_ops,16,4096));free_pages=8192;
    puts("cache: lazy allocation, device/size isolation, partial invalidation, LRU, pressure and teardown OK");
}
extern int legacy_ata_write(void *,u32,void *);
extern int legacy_ata_stage(void *,u32,void *);
extern int legacy_ata_flush(ata_disk *);
extern void ata_cache_bind291(void (*)(void *,u32));
static void ata(void)
{
    assert(!ata_regression_main()); /* Project 290 tests, cache disabled */
    start(16);
    ata_disk d={0x1f0,0x3f6,1,1,0};
    multiple=0;assert(!ata_pio_identify(&d));
    u8 input[4096],out[4096];
    for(unsigned i=0;i<sizeof input;i++)input[i]=(u8)(i*13u+(i>>9));
    assert(!ata_batch253(&d,16,input,8,ATA_COMMIT253));
    unsigned before=commands;
    assert(!ata_batch253(&d,16,out,8,ATA_READ253) && commands==before+1 && !memcmp(input,out,4096));
    before=commands;
    for(unsigned i=0;i<25;i++)assert(!ata_batch253(&d,16,out,8,ATA_READ253) && !memcmp(input,out,4096));
    assert(commands==before && dc291_snapshot().hits==200);
    printf("ATA 25 repeated 4-KiB reads: %u hardware read commands; 200 cached sectors\n",commands-before);
    assert(!ata_batch_uncached291(&d,16,out,8,ATA_READ253) && commands==before+1);
    input[0]^=0xff;before=commands;unsigned old_flush=flushes;
    assert(!ata_batch253(&d,16,input,8,ATA_COMMIT253) && commands==before+2 && flushes==old_flush+1);
    assert(!ata_batch253(&d,16,out,8,ATA_READ253) && commands==before+3 && !memcmp(input,out,4096));
    fail_cmd=0xe7;
    assert(ata_batch253(&d,16,input,8,ATA_COMMIT253));
    assert(!dc291_get(dc291_ata_domain(&d),dc291_ata_device(&d),16,8,512,out));
    before=commands;assert(!ata_batch253(&d,16,out,8,ATA_READ253) && commands==before+1);
    fail_phase=2; /* bypass a hot entry, error must invalidate the device */
    assert(ata_batch_uncached291(&d,16,out,8,ATA_READ253));
    assert(!dc291_get(dc291_ata_domain(&d),dc291_ata_device(&d),16,8,512,out));
    before=commands;assert(!ata_batch253(&d,16,out,8,ATA_READ253) && commands==before+1);
    assert(!ata_pio_identify(&d));before=commands;
    assert(!ata_batch253(&d,16,out,8,ATA_READ253) && commands==before+1);
    /* The separately linked legacy module really writes through a distinct
       driver. Its native callback must invalidate the supervisor's line. */
    ata_cache_bind291(dc291_native_invalidate);
    input[0]^=0x5a;before=commands;old_flush=flushes;
    assert(!legacy_ata_write(&d,16,input) && commands==before+2 && flushes==old_flush+1);
    assert(!ata_pio_read(&d,16,out) && commands==before+3 && !memcmp(input,out,512));
    /* A host cache flush can outlast the legacy driver's old polling budget. */
    next_flush_busy=1100000;
    before=commands;old_flush=flushes;
    assert(!legacy_ata_write(&d,16,input) && commands==before+2 && flushes==old_flush+1);
    assert(!ata_pio_read(&d,16,out) && !memcmp(input,out,512));
    input[0]^=0x5a;
    before=commands;old_flush=flushes;
    assert(!legacy_ata_stage(&d,16,input) && !legacy_ata_stage(&d,17,input));
    assert(commands==before+2 && flushes==old_flush);
    assert(!dc291_get(dc291_ata_domain(&d),dc291_ata_device(&d),16,1,512,out));
    assert(!legacy_ata_flush(&d) && commands==before+3 && flushes==old_flush+1);
    assert(!ata_pio_read(&d,16,out) && !memcmp(input,out,512));
    fail_cmd=0x30;
    assert(legacy_ata_write(&d,16,input));
    assert(!dc291_get(dc291_ata_domain(&d),dc291_ata_device(&d),16,1,512,out));
    ata_cache_bind291(0);
    stop();
    puts("ATA: cold/hot read, physical verify, synchronous flush, read/write error, re-probe and legacy write coherency OK");
}
/* A read-only, synthetic two-extent ISO file. The actual iso_read55 is used. */
static unsigned cd_reads, cd_bad, cd_generation;
static int cd_read(void *c,u32 l,void *p){(void)c;cd_reads++;if(cd_bad)return -1;memset(p,(int)(l+cd_generation),2048);return 0;}
static void iso(void)
{
    start(16);
    iso_fs55 f={.read=cd_read,.capacity=100,.blocks=100,.mounted=1};
    iso_node55 n={.lba=10,.size=4096};u8 out[4096];
    assert(iso_read55(&f,&n,0,out,sizeof out) && cd_reads==2 && out[0]==10 && out[2048]==11);
    for(unsigned i=0;i<25;i++)assert(iso_read55(&f,&n,0,out,sizeof out) && out[0]==10 && out[2048]==11);
    assert(cd_reads==2);
    printf("ISO 25 repeated 4-KiB reads: 0 additional physical reads\n");
    /* Even a failed remount must invalidate all entries from the old medium. */
    cd_bad=1;assert(!iso_mount_capacity55(&f,0,cd_read,100));
    cd_bad=0;cd_generation=32;f.mounted=1;f.blocks=100;
    assert(iso_read55(&f,&n,0,out,sizeof out) && out[0]==42 && out[2048]==43);
    stop();
    puts("ISO: cache reuse and remount invalidation OK");
}
#ifndef REDE_STORAGE295_HOST
int main(void){unit();ata();iso();return 0;}
#endif
