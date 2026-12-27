/* Test the actual driver, FAT transfer and global cache with an LBA-aware
 * ATA task-file model. No guest or real hardware access. */
#define REDE_STORAGE295_HOST
#include "disk_cache291_host.c"
static void fatlink295(unsigned c,unsigned next)
{
    u8 *p=&image295[1+c/128][(c%128)*4];
    p[0]=next;p[1]=next>>8;p[2]=next>>16;p[3]=next>>24;
    memcpy(image295[5+c/128],image295[1+c/128],512);
}
#include "../kernel/userland/shell_service.h"
#include "../kernel/userland/boot/pagefile.h"
#include "../native/textui/format.h"
#include "../common/docx_path369.h"
static int open_file369(fat32 *fs, const char *path, fatfile *out)
{
    return docx_path369(path) ? fat_open_docx369(fs, path, out, 0) : fat_open(fs, path, out);
}
static void storage_format_reference295(void) __attribute__((unused));
static void storage_format_reference295(void){(void)format_volume;}
static u8 user295[160*1024];
static unsigned allocations295, fail_buffer295;
int ul_user_range(ul_platform43 *p,ul32 space,ul32 va,ul32 n,int wr)
{
    (void)p;(void)space;(void)wr;return va>0 && va<sizeof user295 && n<=sizeof user295-va;
}
int ul_copy46(ul_platform43 *p,ul32 space,ul32 va,void *b,ul32 n,int wr)
{
    if(!ul_user_range(p,space,va,n,wr))return 0;
    if(wr)memcpy(user295+va,b,n);else memcpy(b,user295+va,n);return 1;
}
static int writable(ul_shell54 *s,const char *path)
{
    (void)path;return !!s->fs.write;
}
static void *alloc295(void *ctx,u32 bytes)
{
    (void)ctx;if(fail_buffer295)return 0;
    void *p=malloc(bytes);if(p)allocations295++;return p;
}
static void release295(void *ctx,void *p)
{
    (void)ctx;assert(p && allocations295);allocations295--;free(p);
}
#include "../kernel/userland/store250.inc"
static void stream_test295(ata_disk *d)
{
    enum { PAYLOAD=65536, SRC=4096, DST=SRC+PAYLOAD };
    static ul_shell54 host;
    u8 fallback[4096];
    ul_platform43 p={.alloc=alloc295,.release=release295};
    unsigned commands_by_mode[2],reads_by_mode[2],writes_by_mode[2];
    for(unsigned mode=0;mode<2;mode++){
        fail_buffer295=!mode;
        memset(image295,0,sizeof image295);fatlink295(2,0xfffffffu);
        host.fs=(fat32){d,ata_pio_read,ata_pio_write,4096,1,16,500,2,4,1,2};
        for(unsigned i=0;i<PAYLOAD;i++)user295[SRC+i]=(u8)(i*13+(i>>10));
        rede_store250 desc={SRC,0,0};memcpy(user295+32,&desc,sizeof desc);
        rede_request54 r={.op=R54_STORE250,.length=PAYLOAD,.buffer=32};
        strcpy(r.path,"BIG     BIN");
        unsigned before=commands,reads=reads295,writes=writes295;
        assert(!stream250(&host,&p,1,&r,fallback) && r.result==PAYLOAD && !allocations295);
        commands_by_mode[mode]=commands-before;reads_by_mode[mode]=reads295-reads;writes_by_mode[mode]=writes295-writes;
        assert(!memcmp(image295[1],image295[5],4*512));
        r=(rede_request54){.op=R54_FETCH250,.length=PAYLOAD,.buffer=DST};strcpy(r.path,"BIG     BIN");
        assert(!stream250(&host,&p,1,&r,fallback) && r.result==PAYLOAD && !allocations295);
        assert(!memcmp(user295+SRC,user295+DST,PAYLOAD));
    }
    fatfile stamped;
    u32 timestamp, length;
    fat_dos_date(0x5d8f);fat_dos_time296(0x5166);
    assert(!fat_create(&host.fs,"STAMP   PRG",&stamped));
    assert(!fat_stat296(&host.fs,"STAMP   PRG",&timestamp,&length) && timestamp==0x5d8f5166u && !length);
    fat_dos_time296(0x5167);assert(!fat_touch296(&stamped));
    assert(!fat_stat296(&host.fs,"STAMP   PRG",&timestamp,&length) && timestamp==0x5d8f5167u && !length);
    fat_dos_date(0);
    assert(commands_by_mode[1]<commands_by_mode[0] && reads_by_mode[1]<reads_by_mode[0] && writes_by_mode[1]<writes_by_mode[0]);
    printf("64-KiB verified STORE: %u -> %u total ATA commands (%u -> %u read; %u -> %u write)\n",
        commands_by_mode[0],commands_by_mode[1],reads_by_mode[0],reads_by_mode[1],writes_by_mode[0],writes_by_mode[1]);
}
static void pagefile_test295(ata_disk *d)
{
    fat32 fs={d,ata_pio_read,ata_pio_write,4096,1,16,500,2,4,1,2};
    u32 map[16];for(unsigned i=0;i<16;i++)map[i]=200+i;
    ul_pagefile144 p={.fs=&fs,.clusters=map,.count=16,.slots=1};
    u8 in[4096],out[4096];memset(in,0xab,sizeof in);
    start(16);unsigned before=commands,barriers=flushes;
    assert(ul_pagefile_write144(&p,0,in) && commands-before==2 && flushes-barriers==1);
    before=commands;assert(ul_pagefile_read144(&p,0,out) && commands-before==1 && !memcmp(in,out,4096));
    assert(!dc291_snapshot().resident_pages);
    map[12]=350;map[13]=351;map[14]=352;map[15]=353;
    before=commands;assert(ul_pagefile_write144(&p,0,in) && commands-before==4);
    before=commands;assert(ul_pagefile_read144(&p,0,out) && commands-before==2 && !memcmp(in,out,4096));
    stop();puts("PAGEFILE: contiguous 4-KiB transfer 1 command, fragmented 2 commands, no cache pollution");
}
static void append_test(ata_disk *d)
{
    static u8 in[32768 + 1536 + 19], out[sizeof in];
    fat32 fs = {d, ata_pio_read, ata_pio_write, 4096, 1, 16, 500, 2, 4, 1, 2};
    fatfile f;
    u32 done;
    memset(image295, 0, sizeof image295);
    fatlink295(2, 0xfffffffu);
    for (unsigned i = 0; i < sizeof in; i++) in[i] = (u8)(i ^ (i >> 8));
    assert(!fat_create(&fs, "FTP     TMP", &f));
    unsigned before = writes295;
    assert(!fat_write_extend(&f, in, 32768, &done) && done == 32768);
    assert(writes295 - before == 4); /* Data, two FAT copies, directory. */
    assert(!fat_write_extend(&f, in + 32768, 19, &done) && done == 19);
    assert(!fat_write_extend(&f, in + 32768 + 19, 1536, &done) && done == 1536);
    assert(f.pos == sizeof in && f.size == sizeof in);
    assert(!fat_seek(&f, 0));
    assert(!fat_read(&f, out, sizeof out, &done) && done == sizeof out);
    assert(!memcmp(in, out, sizeof in) && !memcmp(image295[1], image295[5], 4 * 512));
    puts("FAT append: upload data written once, short final block preserved");
}
static unsigned bulk_cd295;
static int cd_bulk(void *ctx,u32 l,void *buf,u32 n)
{
    bulk_cd295++;
    if(cd_bad)return -1;
    for(u32 i=0;i<n;i++)memset((u8*)buf+i*ISO_BLOCK,(int)(l+i),ISO_BLOCK);
    (void)ctx;return 0;
}
static void iso_bulk295(void)
{
    static u8 out[ISO_BATCH295*ISO_BLOCK];
    iso_fs55 f={.read=cd_read,.capacity=100,.blocks=100,.mounted=1,.read_batch295=cd_bulk};
    iso_node55 node={.lba=10,.size=sizeof out};
    start(64);assert(iso_read55(&f,&node,0,out,sizeof out) && bulk_cd295==1);
    for(unsigned i=0;i<sizeof out;i++)assert(out[i]==10+i/ISO_BLOCK);
    assert(iso_read55(&f,&node,0,out,sizeof out) && bulk_cd295==1);
    dc291_forget(DC291_BOOT_ISO,(u32)(uintptr_t)&f);
    cd_bad=1;assert(!iso_read55(&f,&node,0,out,sizeof out));cd_bad=0;
    assert(iso_read55(&f,&node,0,out,sizeof out) && bulk_cd295==3);
    stop();puts("ISO: 16 blocks in one batch; warm read 0 batches; failed batch not cached");
}
int main(void)
{
    static u8 in[ATA_BATCH295*512],out[ATA_BATCH295*512];
    for(unsigned i=0;i<sizeof in;i++)in[i]=(u8)(i*17+(i>>9));
    unit();ata();iso();iso_bulk295();
    mapped295=1;multiple=0;
    ata_disk d={0x1f0,0x3f6,1,1,0};
    assert(!ata_pio_identify(&d));
    unsigned before=commands,barriers=flushes;
    ata_stats295 prev=ata_snapshot295();
    assert(!ata_batch253(&d,1000,in,64,ATA_COMMIT253));
    ata_stats295 now=ata_snapshot295();
    assert(now.writes-prev.writes==1 && now.write_sectors-prev.write_sectors==64 && now.flushes-prev.flushes==1);
    assert(commands-before==2 && flushes-barriers==1);
    before=commands;
    assert(!ata_batch253(&d,1000,out,64,ATA_READ253));
    assert(commands-before==1 && !memcmp(in,out,sizeof in));
    start(64);before=commands;
    assert(!ata_batch253(&d,1000,out,64,ATA_READ253) && commands-before==1);
    before=commands;
    assert(!ata_batch253(&d,1000,out,64,ATA_READ253) && commands==before);
    assert(!memcmp(in,out,sizeof in));
    fail_phase=17;assert(ata_batch_uncached291(&d,1000,out,64,ATA_READ253));
    assert(!dc291_get(dc291_ata_domain(&d),dc291_ata_device(&d),1000,64,512,out));
    stop();
    printf("32-KiB ATA: 1 read command, 1 write command + 1 flush; warm read 0 commands\n");
    /* Existing MULTIPLE mode still splits at the negotiated 16-sector size. */
    multiple=16;assert(!ata_pio_identify(&d));before=commands;barriers=flushes;
    assert(!ata_batch253(&d,1000,in,64,ATA_COMMIT253));
    assert(commands-before==5 && flushes-barriers==1);
    assert(!ata_batch253(&d,1000,out,64,ATA_READ253) && !memcmp(in,out,sizeof in));
    multiple=0;assert(!ata_pio_identify(&d));
    /* 64 linked one-sector FAT clusters: one FAT sector + one data read.
       First write must also flush just once, not 64 times. */
    fat32 fs={&d,ata_pio_read,ata_pio_write,4096,1,16,500,2,4,1,2};
    for(unsigned c=3;c<67;c++)fatlink295(c,c==66?0xfffffffu:c+1);
    fatfile f={&fs,3,sizeof in,0,0,0,0,0};u32 done;
    before=writes295;barriers=flushes;
    assert(!fat_write(&f,in,sizeof in,&done) && done==sizeof in);
    assert(writes295-before==1 && flushes-barriers==1);
    before=reads295;assert(!fat_seek(&f,0));
    assert(!fat_read(&f,out,sizeof out,&done) && done==sizeof out && !memcmp(in,out,sizeof in));
    assert(reads295-before==2);
    assert(!fat_seek(&f,12345));assert(!fat_read(&f,out,1234,&done) && done==1234 && !memcmp(out,in+12345,1234));
    puts("64 one-sector FAT clusters: 1 data command + 1 FAT read, write 1 data command + 1 flush");
    /* A real fragment boundary must never be treated as consecutive. */
    fatlink295(34,130);fatlink295(130,131);fatlink295(131,0xfffffffu);
    memset(image295[16+130-2],0x72,512);memset(image295[16+131-2],0x73,512);
    f=(fatfile){&fs,3,34*512,0,0,0,0,0};
    assert(!fat_read(&f,out,f.size,&done) && done==f.size);
    assert(!memcmp(in,out,32*512) && out[32*512]==0x72 && out[33*512]==0x73);
    f.size+=512;assert(!fat_seek(&f,0));assert(fat_read(&f,out,f.size,&done));
    /* Zero-initialized runs stay unlinked until the final flush. */
    before=writes295;barriers=flushes;
    assert(!ata_zero295(&d,1000,64));assert(writes295-before==8 && flushes-barriers==1);
    for(unsigned i=1000;i<1064;i++)for(unsigned j=0;j<512;j++)assert(!image295[i][j]);
    fail_cmd=0xe7;assert(ata_zero295(&d,1000,64));
    puts("64 zero sectors: 8 data commands, 1 flush; flush failure reported");
    stream_test295(&d);pagefile_test295(&d);append_test(&d);
    return 0;
}
