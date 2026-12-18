#include "disk_cache291.h"
#define DC_WAYS 4u
#define DC_MAX 4096u
/* One page contains eight 512-byte sectors or two 2048-byte ISO blocks.
 * Valid bits allow caching exactly the successful read, without read-ahead. */
typedef struct {
    u32 page, device, block, stamp;
    u8 domain, mask, shift, unused;
} dc_line291;
static dc291_ops ops;
static dc291_stats stats;
static dc_line291 *lines;
static u32 reserve, clock291;
static int paused;
static void copy291(void *out, const void *in, unsigned n)
{
    u8 *d=out; const u8 *s=in;
#if defined(REDE_FREESTANDING) && defined(__i386__)
    unsigned words=n/4u;
    __asm__ volatile("cld; rep movsl" : "+D"(d), "+S"(s), "+c"(words) :: "memory", "cc");
    n &= 3u;
#endif
    while(n--) *d++=*s++;
}
static unsigned shift291(unsigned bytes)
{
    return bytes==512 ? 3 : bytes==2048 ? 1 : 0;
}
static int valid291(unsigned domain, unsigned bytes, u32 lba, unsigned count)
{
    return ((domain==DC291_ATA_MASTER || domain==DC291_ATA_SLAVE) ? bytes==512 :
            domain==DC291_BOOT_ISO && bytes==2048) && count && count<=ATA_BATCH295 && count-1u<=0xffffffffu-lba;
}
static void drop291(dc_line291 *p)
{
    if(p->page){ops.page_free(ops.ctx,p->page);p->page=0;stats.resident_pages--;}
    p->mask=0;
}
void dc291_stop(void)
{
    if(lines){
        for(u32 i=0;i<stats.limit_pages;i++)drop291(lines+i);
        ops.release(ops.ctx,lines);
    }
    lines=0;ops=(dc291_ops){0};stats=(dc291_stats){0};reserve=clock291=0;paused=0;
}
int dc291_start(const dc291_ops *o, u32 max_pages, u32 reserve_pages)
{
    if(lines || !o || !o->alloc || !o->release || !o->page_alloc || !o->page_free || !o->phys ||
       !o->free_pages || max_pages<DC_WAYS || max_pages>DC_MAX || (max_pages&(max_pages-1u)))return 0;
    if(*o->free_pages<=reserve_pages)return 0;
    dc_line291 *p=o->alloc(o->ctx,max_pages*sizeof(*p));
    if(!p)return 0;
    ops=*o;lines=p;stats=(dc291_stats){0};stats.limit_pages=max_pages;reserve=reserve_pages;
    for(u32 i=0;i<max_pages;i++)p[i]=(dc_line291){0};
    clock291=0;paused=0;return 1;
}
void dc291_pressure(void)
{
    if(!lines || *ops.free_pages>reserve)return;
    if(stats.resident_pages){
        for(u32 i=0;i<stats.limit_pages;i++)drop291(lines+i);
        stats.pressure_reclaims++;
    }
    paused=1;
}
static int available291(void)
{
    if(!lines)return 0;
    dc291_pressure();
    /* Hysteresis prevents reclaim/refill thrashing during heavy allocations. */
    if(paused && *ops.free_pages>reserve && *ops.free_pages-reserve>=1024u)paused=0;
    return !paused;
}
static dc_line291 *set291(unsigned domain, u32 dev, u32 block)
{
    u32 hash=block*2654435761u ^ dev*2246822519u ^ domain*3266489917u;
    hash^=hash>>16;
    return lines+((hash&(stats.limit_pages/DC_WAYS-1u))*DC_WAYS);
}
static dc_line291 *find291(unsigned domain, u32 dev, u32 block, unsigned shift)
{
    dc_line291 *p=set291(domain,dev,block);
    for(unsigned i=0;i<DC_WAYS;i++,p++)
        if(p->page && p->mask && p->domain==domain && p->device==dev && p->block==block && p->shift==shift)return p;
    return 0;
}
static dc_line291 *replace291(unsigned domain, u32 dev, u32 block, unsigned shift)
{
    dc_line291 *set=set291(domain,dev,block), *p=set;
    for(unsigned i=0;i<DC_WAYS;i++){
        dc_line291 *q=set+i;
        if(!q->mask){p=q;break;}
        if(clock291-q->stamp>clock291-p->stamp)p=q;
    }
    if(!p->page){
        if(*ops.free_pages<=reserve)return 0;
        u32 page=ops.page_alloc(ops.ctx);
        if(!page)return 0;
        if((page&4095u)||!ops.phys(ops.ctx,page)){ops.page_free(ops.ctx,page);return 0;}
        p->page=page;stats.resident_pages++;
        if(stats.peak_pages<stats.resident_pages)stats.peak_pages=stats.resident_pages;
    }else if(p->mask)stats.evictions++;
    p->domain=(u8)domain;p->device=dev;p->block=block;p->shift=(u8)shift;p->mask=0;
    return p;
}
int dc291_get(unsigned domain,u32 dev,u32 lba,unsigned count,unsigned bytes,void *out)
{
    if(!out || !valid291(domain,bytes,lba,count))return 0;
    if(!available291()){if(lines)stats.bypasses+=count;return 0;}
    unsigned shift=shift291(bytes), low=(1u<<shift)-1u;
    dc_line291 *found[ATA_BATCH295];
    /* An aligned or unaligned batch is served entirely from RAM or from the
     * existing ATA batch path. Do not copy partial hits on a physical miss. */
    for(unsigned i=0;i<count;i++){
        u32 at=lba+i;
        dc_line291 *p=find291(domain,dev,at>>shift,shift);
        if(!p || !(p->mask&(1u<<(at&low)))){stats.misses+=count;return 0;}
        found[i]=p;
    }
    for(unsigned i=0;i<count;i++){
        dc_line291 *p=found[i];p->stamp=++clock291;
        const u8 *page=ops.phys(ops.ctx,p->page);
        copy291((u8*)out+i*bytes,page+((lba+i)&low)*bytes,bytes);
    }
    stats.hits+=count;return 1;
}
void dc291_put(unsigned domain,u32 dev,u32 lba,unsigned count,unsigned bytes,const void *in)
{
    if(!in || !valid291(domain,bytes,lba,count) || !available291())return;
    unsigned shift=shift291(bytes),low=(1u<<shift)-1u;
    for(unsigned i=0;i<count;i++){
        u32 at=lba+i;
        dc_line291 *p=find291(domain,dev,at>>shift,shift);
        if(!p)p=replace291(domain,dev,at>>shift,shift);
        if(!p)continue;
        u8 *page=ops.phys(ops.ctx,p->page);
        copy291(page+(at&low)*bytes,(const u8*)in+i*bytes,bytes);
        p->mask|=(u8)(1u<<(at&low));p->stamp=++clock291;
    }
}
void dc291_invalidate(unsigned domain,u32 dev,u32 lba,unsigned count,unsigned bytes)
{
    if(!lines || !valid291(domain,bytes,lba,count))return;
    unsigned shift=shift291(bytes),low=(1u<<shift)-1u;
    for(unsigned i=0;i<count;i++){
        u32 at=lba+i;dc_line291 *p=find291(domain,dev,at>>shift,shift);
        if(p && (p->mask&(1u<<(at&low)))){p->mask&=(u8)~(1u<<(at&low));stats.invalidated++;}
    }
}
void dc291_forget(unsigned domain,u32 dev)
{
    if(!lines)return;
    for(u32 i=0;i<stats.limit_pages;i++){
        dc_line291 *p=lines+i;
        if(p->domain==domain && p->device==dev)p->mask=0;
    }
}
void dc291_native_invalidate(void *ctx,u32 lba)
{
    const ata_disk *d=ctx;
    dc291_invalidate(dc291_ata_domain(d),dc291_ata_device(d),lba,1,512);
}
dc291_stats dc291_snapshot(void){return stats;}
