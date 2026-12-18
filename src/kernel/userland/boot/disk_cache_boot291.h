/* One cache for the lifetime of the normal Stage 30 supervisor. Live
 * desktop/text/Amiga handoffs retain it; final teardown releases all pages. */
#ifdef REDE_DISKCACHE291
#ifndef REDE_DISKCACHE_MIB291
#define REDE_DISKCACHE_MIB291 (-1)
#endif
static void (*native_bind291)(void (*)(void *,u32));
static void cache_number291(u32 value)
{
    char text[11];unsigned i=10;text[i]=0;
    do {text[--i]=(char)('0'+value%10u);value/=10u;}while(value);
    message(text+i);
}
static void cache_start291(boot_env50 *e)
{
    if(REDE_DISKCACHE_MIB291==0 || !e->total_pages || !e->free_pages){message("DISKCACHE291 DISABLED\n");return;}
    /* The older native module also writes C: (registry and font install).
       Fail open to uncached I/O if its coherency callback is unavailable. */
    const volatile ul32 *n=(const volatile ul32*)NATIVE_LOAD_BASE;
    if(n[0]!=0x344e4452u || n[1]!=1 || n[0xe4/4]<NATIVE_LOAD_BASE || n[0xe4/4]>=NATIVE_CODE_END){
        message("DISKCACHE291 DISABLED: NATIVE ABI\n");return;
    }
    void *(*exchange)(unsigned)=(void *(*)(unsigned))(uintptr_t)n[0xe4/4];
    uintptr_t bind=(uintptr_t)exchange(14);
    if(bind<NATIVE_LOAD_BASE || bind>=NATIVE_CODE_END){message("DISKCACHE291 DISABLED: NATIVE WRITE HOOK\n");return;}
    u32 total=*e->total_pages, free=*e->free_pages;
    u32 reserve=total/4u;
    if(reserve<4096u)reserve=4096u; /* at least 16 MiB for non-cache users */
    u32 max=REDE_DISKCACHE_MIB291>0 ? (u32)REDE_DISKCACHE_MIB291*256u :
        total>=24576u ? 2048u : total>=12288u ? 1024u : 512u;
    /* Leave room for supervisor metadata and all other allocations. */
    while(max>=4u && (free<=reserve || max+64u>free-reserve))max>>=1;
    dc291_ops o={e,allocate,release,e->pa,e->pf,phys,e->free_pages};
    if(max<4u || !dc291_start(&o,max,reserve)){message("DISKCACHE291 DISABLED: LOW MEMORY\n");return;}
    native_bind291=(void (*)(void (*)(void *,u32)))bind;
    native_bind291(dc291_native_invalidate);
    message("DISKCACHE291 READY: LIMIT ");cache_number291(max*4u);message(" KiB, CLEAN PAGES, WRITE THROUGH\n");
}
static void cache_report291(void)
{
    ata_stats295 a=ata_snapshot295();atapi_stats295 cd=atapi_snapshot295();
    message("STORAGE295 ATA READ CMD ");cache_number291(a.reads);
    message(" SECTORS ");cache_number291(a.read_sectors);
    message(" WRITE CMD ");cache_number291(a.writes);
    message(" SECTORS ");cache_number291(a.write_sectors);
    message(" FLUSH ");cache_number291(a.flushes);
    message(" ERRORS ");cache_number291(a.errors);message("\n");
    message("STORAGE295 ATAPI READ CMD ");cache_number291(cd.reads);
    message(" BLOCKS ");cache_number291(cd.blocks);
    message(" FAILED ATTEMPTS ");cache_number291(cd.failed_reads);message("\n");
    dc291_stats s=dc291_snapshot();
    if(!s.limit_pages)return;
    message("DISKCACHE291 HITS ");cache_number291(s.hits);
    message(" MISSES ");cache_number291(s.misses);
    message(" EVICTIONS ");cache_number291(s.evictions);
    message(" INVALIDATED ");cache_number291(s.invalidated);
    message(" RESIDENT KiB ");cache_number291(s.resident_pages*4u);
    message(" PEAK KiB ");cache_number291(s.peak_pages*4u);
    message(" PRESSURE ");cache_number291(s.pressure_reclaims);
    message(" BYPASSED ");cache_number291(s.bypasses);message("\n");
}
static void cache_stop291(void)
{
    if(native_bind291){native_bind291(0);native_bind291=0;}
    cache_report291();dc291_stop();
}
#else
#define cache_start291(e) ((void)(e))
#define cache_stop291() ((void)0)
#define cache_report291() ((void)0)
#endif
