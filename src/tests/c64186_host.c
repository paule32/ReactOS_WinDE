/* Exercise production interpreter, renderer and FAT32 adapter in host RAM. */
#include <string.h>
#include "../native/retro/retro.c"
#include "../native/textui/format.h"
static fat32 volume;
static int mounted;
#include "../native/retro/c64_storage186.inc"
#define SECTORS186 131072u
static u8 disk186[SECTORS186][512];
static int rd186(void *ctx,u32 l,void *b)
{
    (void)ctx;
    if(l>=SECTORS186) return -1;
    memcpy(b,disk186[l],512); return 0;
}
static int wr186(void *ctx,u32 l,void *b)
{
    (void)ctx;
    if(l>=SECTORS186) return -1;
    memcpy(disk186[l],b,512); return 0;
}
int mount186(int format)
{
    if(format && format_volume(0,rd186,wr186,SECTORS186)) return -1;
    mounted=!fat_mount(&volume,0,rd186,wr186,SECTORS186);
    retro_c64_bind_storage(c64_fat_io186);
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
