/* Exercise production interpreter, renderer and FAT32 adapter in host RAM. */
#include <assert.h>
#include <string.h>
#include "../native/retro/retro.c"
#include "../native/textui/format.h"
static fat32 volume;
static int mounted;
#include "../native/retro/c64_storage186.inc"
#include "../native/retro/c64_d64_384.inc"
#ifndef SECTORS186
#define SECTORS186 131072u
#endif
static u8 disk186[SECTORS186][512];
static int fail_root186, bam_writes_until_failure186, fail_publish186, fail_reclaim186, fail_edit186;
static int fail_fat_read186, fail_fat_write186, fail_flush186;
static unsigned writes186, staged186, flushes186, pending186;
void d64_fault186(int fault)
{
    fail_root186=fault==1;
    bam_writes_until_failure186=fault==8?2:fault==2;
    fail_publish186=fault>=4 && fault<=6?fault:0;
    fail_reclaim186=0;
    fail_edit186=fault==7;
    if (fault==3) volume.write=0;
    if (fault==9) disk186[volume.fat+volume.spf][511]^=0x80;
    fail_fat_read186=fault==10;
    fail_fat_write186=fault==11;
    fail_flush186=fault==12;
}
unsigned d64_writes186(void) { return writes186; }
unsigned d64_staged186(void) { return staged186; }
unsigned d64_flushes186(void) { return flushes186; }
int d64_mkdir186(const char *path) { return fat_mkdir(&volume,path); }
int d64_exists186(const char *path) { return fat_probe(&volume,path,0,0); }
int d64_fill_temps186(void)
{
    char path[]="C64        /D64T0000TMP";
    for (unsigned i=1;i<100;++i) {
        fatfile file;
        path[18]=(char)('0'+i/10);
        path[19]=(char)('0'+i%10);
        if (fat_create(&volume,path,&file)) return -1;
    }
    return 0;
}
void d64_fill_fat186(void)
{
    for (u32 c=2;c<volume.clusters+2;++c) {
        u8 *a=disk186[volume.fat+c/128]+c%128*4;
        if (!(a[0]|a[1]|a[2]|(a[3]&15))) {
            a[0]=a[1]=a[2]=255;
            a[3]|=15;
            memcpy(disk186[volume.fat+volume.spf+c/128]+c%128*4,a,4);
        }
    }
}
unsigned d64_allocated186(void)
{
    unsigned allocated=0;
    for (u32 c=2;c<volume.clusters+2;++c) {
        const u8 *a=disk186[volume.fat+c/128]+c%128*4;
        if (a[0]|a[1]|a[2]|(a[3]&15)) ++allocated;
    }
    return allocated;
}
static int rd186(void *ctx,u32 l,void *b)
{
    (void)ctx;
    if(l>=SECTORS186) return -1;
    if(fail_root186 && l==volume.data+(volume.root-2)*volume.spc) {
        fail_root186=0;
        return -1;
    }
    if (fail_fat_read186 && l==volume.fat) {
        fail_fat_read186=0;
        return -1;
    }
    memcpy(b,disk186[l],512); return 0;
}
static int wr186(void *ctx,u32 l,void *b)
{
    (void)ctx;
    if(l>=SECTORS186) return -1;
    const u8 *d=b;
    if (bam_writes_until_failure186 && d[256]==18 && d[257]==1 && d[258]==0x41 &&
        !--bam_writes_until_failure186)
        return -1;
    if (fail_reclaim186 && l>=volume.fat && l<volume.data) {
        fail_reclaim186=0;
        return -1;
    }
    if (fail_fat_write186 && l==volume.fat) {
        fail_fat_write186=0;
        return -1;
    }
    if (fail_edit186 && l>=volume.data) {
        for (unsigned i=0;i<512;i+=32) {
            if (d[i+2]!=0x82 || memcmp(d+i+5,"NEXT",4) || d[i+9]!=0xa0) continue;
            fail_edit186=0;
            return -1;
        }
    }
    if (fail_publish186 && l>=volume.data) {
        for (unsigned i=0;i<512;i+=32) {
            if (memcmp(d+i,"D640002 D64",11) || d[i+11]!=32) continue;
            if (fail_publish186==6) {
                fail_reclaim186=1;
                fail_publish186=0;
                break;
            }
            if (fail_publish186==5) {
                ++writes186;
                memcpy(disk186[l],b,512);
            }
            fail_publish186=0;
            return -1;
        }
    }
    ++writes186;
    memcpy(disk186[l],b,512); return 0;
}
int ata_pio_write(void *ctx,u32 l,void *b)
{
    assert(!pending186);
    return wr186(ctx,l,b);
}
int ata_stage250(void *ctx,u32 l,void *b)
{
    assert(l>=volume.data);
    if (wr186(ctx,l,b)) {
        pending186=0;
        return -1;
    }
    ++staged186;
    ++pending186;
    return 0;
}
int ata_pio_flush(ata_disk *disk)
{
    (void)disk;
    assert(pending186);
    pending186=0;
    ++flushes186;
    if (!fail_flush186) return 0;
    fail_flush186=0;
    return -1;
}
int mount186(int format)
{
    fail_root186=bam_writes_until_failure186=fail_publish186=fail_reclaim186=fail_edit186=0;
    fail_fat_read186=fail_fat_write186=fail_flush186=0;
    staged186=flushes186=pending186=0;
    if(format && format_volume(0,rd186,wr186,SECTORS186)) return -1;
    mounted=!fat_mount(&volume,0,rd186,ata_pio_write,SECTORS186);
    retro_c64_bind_storage(c64_fat_io186);
    retro_c64_bind_d64(c64_d64_io384);
    return mounted?0:-1;
}
int diskread186(const char *p,u8 *b,u32 cap)
{
    u32 n=0; int r=c64_fat_io186(0,p,b,cap,&n); return r?-r:(int)n;
}
int diskwrite186(const char *p,u8 *b,u32 n)
{
    return c64_fat_io186(2,p,b,n,&n);
}
int cell(int x,int y) { return c64_cells[y*40+x]; }
int ink(int x,int y) { return c64_colors[y*40+x]; }
int pos(int axis) { return axis?c64_cy:c64_cx; }
int running(void) { return basic_running; }
int waiting186(void) { return basic_wait; }
int count(void) { return basic_count; }
int var(int i) { return (int)basic_vars[i*37]; }
double num186(int i) { return basic_vars[i*37]; }
int int186(int i) { return basic_ints[i*37]; }
int str186(int i,u8 *out)
{
    for(int j=0;j<B186_STRINGS;j++) if(basic_strings[j].id==i*37)
    {
        memcpy(out,basic_strings[j].value.data,basic_strings[j].value.len);
        return (int)basic_strings[j].value.len;
    }
    return 0;
}
int cont(int i) { return c64_cont[i]; }
int bank(void) { return c64_bank; }
int map(unsigned p) { return c64_petscii_screen(p); }
void put(unsigned p) { c64_mark(c64_cx,c64_cy); c64_putc(p); c64_mark(c64_cx,c64_cy); c64_present(); }
unsigned peek186(unsigned p) { return c64_mem_read(p); }
void poke186(unsigned p,unsigned v) { c64_mem_write(p,(u8)v); c64_present(); }
unsigned audio186(void) { return sid_divisor; }
#include "../drivers/usb/hid_keyboard.h"
void usb_key(unsigned mod,unsigned usage)
{
    static hid_keyboard k; static unsigned tick; u8 r[8]={(u8)mod,0,(u8)usage}; hid_event e;
    hid_report(&k,r,++tick); while(hid_next(&k,tick,&e)) retro_wb_key(e.scan,e.ascii,e.flags);
}
int pcm186(int i) { return i<(int)sid_pcm_count?sid_pcm[i]:0; }
int pcmcount186(void) { return (int)sid_pcm_count; }

/* Logical VIC mouse coordinates for the host renderer tests. */
int mouse192(int axis) { return axis?c64_my191:c64_mx191; }
