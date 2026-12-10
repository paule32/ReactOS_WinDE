#include "pcm187.h"
#include "mixer189.h"
#include "paula189.h"
#include <stddef.h>
/* Intel ICH AC'97, 32-entry descriptor list, eight owned sample blocks.
 * DMA memory lives in the reserved, identity-mapped native BSS; the driver
 * never uses a ring-3 pointer for DMA. Polling, no IRQ registration required. */
#define PCM187_SLOTS 8u
#define PO 0x10u
#define SR_DCH 1u
#define SR_FIFOE 16u
#define CR_RUN 1u
#define CR_RESET 2u
struct desc187 { uint32_t address, samples; };
#ifdef PCM189_MODULE
static volatile struct desc187 *bdl;
static int16_t (*samples187)[PCM187_FRAMES*2];
#else
static volatile struct desc187 bdl[32] __attribute__((aligned(16)));
static int16_t samples187[PCM187_SLOTS][PCM187_FRAMES*2] __attribute__((aligned(16)));
#endif
static mix189_state mixer189;
static paula189_state paula189;
static int16_t paula_pcm189[PCM187_FRAMES*2];
static unsigned mixer_init189;
static int16_t mix_pcm189[PCM187_FRAMES*2];
static unsigned ready, probed, io, codec, next, outstanding, head, errors, running;
static unsigned sid_phase187, sid_frames187;
static unsigned submitted188, completed188, peak188, nonzero188, stalled188;
static unsigned test_left188, test_active188, test_phase188, test_age188;
static unsigned watchdog188, last_civ188, last_picb188;
static int16_t test_pcm188[PCM187_FRAMES*2];
static void log188(const char *s);
static int16_t sid_stereo187[PCM187_FRAMES*2];
#ifdef PCM187_HOST
/* Host tests drive the same register protocol with a fake PCI/device model. */
extern unsigned pcm187_host_in(unsigned, unsigned);
extern void pcm187_host_out(unsigned, unsigned, unsigned);
static unsigned in(unsigned p, unsigned n) { return pcm187_host_in(p,n); }
static void out(unsigned p, unsigned n, unsigned v) { pcm187_host_out(p,n,v); }
#else
static unsigned in(unsigned p, unsigned n)
{
    uint32_t v;
    if(n==1) { uint8_t x; __asm__ volatile("inb %w1,%0":"=a"(x):"Nd"((uint16_t)p)); v=x; }
    else if(n==2) { uint16_t x; __asm__ volatile("inw %w1,%0":"=a"(x):"Nd"((uint16_t)p)); v=x; }
    else __asm__ volatile("inl %w1,%0":"=a"(v):"Nd"((uint16_t)p));
    return v;
}
static void out(unsigned p, unsigned n, unsigned v)
{
    if(n==1) __asm__ volatile("outb %0,%w1"::"a"((uint8_t)v),"Nd"((uint16_t)p));
    else if(n==2) __asm__ volatile("outw %0,%w1"::"a"((uint16_t)v),"Nd"((uint16_t)p));
    else __asm__ volatile("outl %0,%w1"::"a"(v),"Nd"((uint16_t)p));
}
#endif
static void log188(const char *s)
{
#ifndef PCM187_HOST
    while (*s) out(0xe9,1,(unsigned char)*s++);
#else
    (void)s;
#endif
}
static unsigned pci(unsigned a)
{
    out(0xcf8,4,a); return in(0xcfc,4);
}
static int wait_bits(unsigned p,unsigned n,unsigned mask,unsigned value)
{
    for(unsigned i=0;i<100000u;i++) if((in(p,n)&mask)==value) return 1;
    return 0;
}
static int reset_stream(void)
{
    out(io+PO+11,1,0);
    out(io+PO+11,1,CR_RESET);
    if(!wait_bits(io+PO+11,1,CR_RESET,0)) return 0;
    out(io+PO+6,2,0x1cu);
    out(io+PO,4,(uint32_t)(uintptr_t)bdl);
    head=next=outstanding=running=0;
    watchdog188=last_civ188=last_picb188=0;
    return 1;
}
static int init(void)
{
#ifdef PCM189_MODULE
    if(!bdl||!samples187) return 0;
#endif
    if(!mixer_init189) { mixer189.volume=100; mixer_init189=1; }
    if(probed) return ready!=0;
    probed=1;
    /* QEMU ICH AC97 (8086:2415), PCI bus 0. No arbitrary BAR probing. */
    for(unsigned d=0;d<32;d++) for(unsigned f=0;f<8;f++)
    {
        unsigned a=0x80000000u|(d<<11)|(f<<8);
        if(pci(a)!=0x24158086u) continue;
        unsigned m=pci(a+0x10),b=pci(a+0x14);
        if(!(m&1)||!(b&1)||(m&0xffff0000u)||(b&0xffff0000u))
        { log188("PCM188 INVALID PCI BAR\n"); return 0; }
        codec=m&~3u; io=b&~3u;
        if(codec<0x100u||codec>0xff00u||io<0x100u||io>0xffc0u||
           (codec<io+64u&&io<codec+256u))
        { log188("PCM188 INVALID IO RANGE\n"); return 0; }
        unsigned cmd=pci(a+4)&0xffffu;
        out(0xcf8,4,a+4); out(0xcfc,2,cmd|5u);
        if((pci(a+4)&5u)!=5u)
        { log188("PCM188 PCI BUS MASTER FAILED\n"); return 0; }
        /* Cold reset released; wait for primary codec ready. */
        out(io+0x2c,4,2u);
        if(!wait_bits(io+0x30,4,0x100u,0x100u))
        { log188("PCM188 CODEC NOT READY\n"); return 0; }
        out(codec+0x00,2,0); /* codec register reset */
        out(codec+0x26,2,0); /* power DAC and mixer */
        out(codec+0x2a,2,0); /* fixed 48 kHz, VRA disabled */
        out(codec+0x02,2,0); /* master unmute after voice configuration */
        out(codec+0x04,2,0); /* headphone unmute where supported */
        out(codec+0x18,2,0); /* PCM out unmute */
        if((in(codec+0x02,2)&0x8000u)||(in(codec+0x18,2)&0x8000u))
        { log188("PCM188 MIXER MUTED\n"); return 0; }
        if(!reset_stream()) { log188("PCM188 DMA RESET FAILED\n"); return 0; }
        ready=1; log188("PCM188 AC97 READY\n"); return 1;
    }
    log188("PCM188 AC97 NOT FOUND\n");
    return 0;
}
int pcm187_available(void) { return init(); }
void pcm187_poll(void)
{
    if(!init()||!running) return;
    unsigned sr=in(io+PO+6,2), civ=in(io+PO+4,1)&31u;
    if(sr&SR_FIFOE) { errors++; if(!reset_stream()) ready=0; return; }
    if(sr&SR_DCH)
    {
        /* Last valid buffer finished. Reset before the next submission so
         * index zero is unambiguous (including after a full ring wrap). */
        /* Only count the last descriptor as completed when hardware
         * reached the end of the currently published list. */
        if(civ==((next+31u)&31u) && in(io+PO+8,2)==0)
            completed188+=outstanding;
        else if(outstanding) stalled188++;
        if(!reset_stream()) { ready=0; errors++; }
        return;
    }
    unsigned completed=(civ-head)&31u;
    if(completed>=outstanding)
    { errors++; if(!reset_stream()) ready=0; return; }
    head=civ; outstanding-=completed; completed188+=completed;
    out(io+PO+6,2,sr&0x1cu);
}
static unsigned write_frames(const int16_t *data,unsigned frames,int immediate)
{
    if(!data||!frames||frames>PCM187_FRAMES||!init()) return 0;
    pcm187_poll();
    if(!ready||outstanding>=PCM187_SLOTS-1) return 0;
    unsigned index=next,slot=index%PCM187_SLOTS;
    for(unsigned i=0;i<frames*2;i++)
    {
        int v=data[i]; unsigned a=(unsigned)(v<0?-v:v);
        samples187[slot][i]=(int16_t)v;
        if(a>peak188) peak188=a;
        if(a) nonzero188++;
    }
    submitted188++;
    bdl[index].address=(uint32_t)(uintptr_t)samples187[slot];
    bdl[index].samples=frames*2; /* sample words, not bytes or stereo frames */
    __asm__ volatile("":::"memory");
    out(io+PO+5,1,index);
    next=(index+1)&31u; outstanding++;
    if(!running && (immediate || outstanding>=2u))
    { running=1; out(io+PO+11,1,CR_RUN); }
    return frames;
}
int pcm187_call(rede_pcm187 *r,const int16_t *data)
{
    if(!r||r->version!=PCM187_ABI||r->op>PCM189_MAX_OP) return -1;
    if(r->op==PCM189_PAULA_SET) {
        if(!init()) return -1;
        return paula189_set(&paula189,r->accepted,data,r->frames,r->backend,r->errors,r->queued);
    }
    unsigned owner=r->queued;
    r->accepted=0; r->backend=0; r->queued=0; r->errors=errors;
    if(r->op==PCM189_CLOSE) { mix189_close(&mixer189,owner); return 0; }
    if(r->op==PCM189_VOLUME) {
        (void)init();
        if(r->frames!=UINT32_MAX) { if(r->frames>100) return -1; mixer189.volume=r->frames; }
        r->accepted=mixer189.volume; r->backend=ready?PCM187_AC97:0; return 0;
    }
    if(r->op==PCM189_TEST) { r->accepted=pcm188_test_start(); r->backend=ready?PCM187_AC97:0; return r->accepted?0:-1; }
    if(r->op==PCM189_STATUS) {
        pcm188_info state; pcm188_snapshot(&state);
        r->accepted=state.completed; r->queued=state.submitted; r->frames=state.peak;
        r->backend=state.backend; r->errors=state.errors; r->buffer=state.test; return 0;
    }
    if(r->op==PCM189_PENDING) { r->accepted=mix189_pending(&mixer189,owner); r->backend=ready?PCM187_AC97:0; return 0; }
    if(!init()) return r->op==PCM187_QUERY?0:-1;
    if(r->op==PCM189_MIX_WRITE) {
        if(!data||!r->frames||r->frames>PCM187_FRAMES||!owner) return -1;
        if(!test_active188) r->accepted=mix189_write(&mixer189,owner,data,r->frames);
    }
    else if(r->op==PCM187_WRITE)
    {
        if(!data||!r->frames||r->frames>PCM187_FRAMES) return -1;
        /* Do not interleave application audio with the diagnostic source. */
        if(!test_active188) r->accepted=write_frames(data,r->frames,1);
    }
    else pcm187_poll();
    r->backend=ready?PCM187_AC97:0; r->queued=outstanding; r->errors=errors;
    return ready||r->op==PCM187_QUERY?0:-1;
}
void pcm187_sid(const int16_t *data,unsigned n)
{
    if(!init()||!data||test_active188) return;
    /* 22050 -> 48000 Hz, exact rational phase across source blocks. Zero
     * order hold, no floating-point work in the audio device driver. */
    for(unsigned i=0;i<n;i++)
    {
        sid_phase187+=PCM187_RATE;
        while(sid_phase187>=22050u)
        {
            sid_phase187-=22050u;
            sid_stereo187[2*sid_frames187]=sid_stereo187[2*sid_frames187+1]=data[i];
            if(++sid_frames187==PCM187_FRAMES)
            {
#ifdef PCM187_HOST
                if(!write_frames(sid_stereo187,PCM187_FRAMES,0)) errors++;
#else
                if(!mix189_write(&mixer189,1,sid_stereo187,PCM187_FRAMES)) errors++;
#endif
                sid_frames187=0;
            }
        }
    }
}

/* A short independent diagnostic source, serviced by the 100 Hz idle tick.
 * It intentionally bypasses the SID/filter/resampler. A single queue owner
 * is maintained while the test runs and while its final blocks drain. */
int pcm188_test_start(void)
{
    if(!init()) return 0;
    if(!reset_stream()) { ready=0; return 0; }
    submitted188=completed188=peak188=nonzero188=stalled188=errors=0;
    sid_frames187=sid_phase187=0;
    test_phase188=test_age188=0; test_left188=200; test_active188=1;
    log188("PCM188 TEST START\n");
    return 1;
}
void pcm188_tick(void)
{
    pcm187_poll();
    if(!ready) { test_active188=test_left188=0; return; }
    if(running)
    {
        unsigned civ=in(io+PO+4,1)&31u,picb=in(io+PO+8,2);
        if(civ!=last_civ188||picb!=last_picb188) watchdog188=0;
        else if(++watchdog188>=100)
        {
            stalled188++; errors++;
            log188("PCM188 DMA STALLED\n");
            if(!reset_stream()) ready=0;
        }
        last_civ188=civ; last_picb188=picb;
    }
    if(!ready) return;
    if(!test_active188) {
        if(outstanding<PCM187_SLOTS-1) {
            if(paula189_render(&paula189,paula_pcm189,PCM187_FRAMES))
                (void)mix189_write(&mixer189,3,paula_pcm189,PCM187_FRAMES);
            if(mix189_render(&mixer189,mix_pcm189,PCM187_FRAMES)) {
                if(!write_frames(mix_pcm189,PCM187_FRAMES,0)) errors++;
            } else if(outstanding&&!running) {
                running=1; out(io+PO+11,1,CR_RUN);
            }
        }
        return;
    }
    if(++test_age188>800)
    {
        errors++; test_active188=test_left188=0;
        if(!reset_stream()) ready=0;
        log188("PCM188 TEST TIMEOUT\n");
        return;
    }
    if(test_left188 && outstanding<PCM187_SLOTS-1)
    {
        unsigned phase=test_phase188;
        for(unsigned i=0;i<PCM187_FRAMES;i++)
        {
            int16_t v=phase<PCM187_RATE/2?4000:-4000;
            test_pcm188[i*2]=test_pcm188[i*2+1]=v;
            phase+=440; if(phase>=PCM187_RATE) phase-=PCM187_RATE;
        }
        if(write_frames(test_pcm188,PCM187_FRAMES,0))
        { test_phase188=phase; test_left188--; }
    }
    if(!test_left188&&!outstanding)
    {
        test_active188=0;
        log188("PCM188 TEST DRAINED\n");
    }
}
void pcm188_snapshot(pcm188_info *s)
{
    if(!s) return;
    unsigned active=init();
    *s=(pcm188_info){0};
    s->backend=active?PCM187_AC97:0;
    s->submitted=submitted188; s->completed=completed188; s->peak=peak188;
    s->nonzero=nonzero188; s->errors=errors; s->stalled=stalled188;
    s->queued=outstanding; s->test=test_active188;
    if(active)
    {
        s->civ=in(io+PO+4,1)&31u; s->lvi=in(io+PO+5,1)&31u;
        s->picb=in(io+PO+8,2); s->sr=in(io+PO+6,2);
        s->master=in(codec+0x02,2); s->pcm=in(codec+0x18,2);
    }
}

/* DMA must be stopped before handing its resident buffers to another owner. */
static int stop189(void)
{
    if(ready||running) { if(!reset_stream()) return -1; }
    ready=probed=0;
    for(unsigned i=0;i<MIX189_SOURCES;i++) mix189_close(&mixer189,mixer189.source[i].owner);
    for(unsigned i=0;i<4;i++) paula189.ch[i].length=0;
    test_active188=test_left188=0; sid_phase187=sid_frames187=0;
    return 0;
}
#ifdef PCM189_MODULE
int pcm189_configure(void *d,void *s)
{
    if(!d||!s||((uintptr_t)d&15)||((uintptr_t)s&15)) return -1;
    bdl=d; samples187=s; return 0;
}
int pcm189_stop(void) { return stop189(); }
#else
static const audio189_service *bound189;
int pcm189_bind(const audio189_service *s)
{
    if(s==bound189) return 0;
    if(s && (s->size!=sizeof(*s)||s->abi!=AUDIO189_ABI||!s->configure||!s->stop||
       !s->available||!s->poll||!s->call||!s->sid||!s->snapshot||!s->test||!s->tick)) return -1;
    if(bound189 ? bound189->stop() : stop189()) return -1;
    bound189=0;
    if(s && s->configure((void *)bdl,samples187)) return -1;
    bound189=s; return 0;
}
int pcm189_available(void) { return bound189?bound189->available():pcm187_available(); }
void pcm189_poll(void) { if(bound189) bound189->poll(); else pcm187_poll(); }
int pcm189_call(rede_pcm187 *r,const int16_t *d) {
    /* Preserve the legacy ABI while routing normal writes through the mixer. */
    unsigned legacy=r&&r->op==PCM187_WRITE;
    if(legacy) r->op=PCM189_MIX_WRITE;
    int rc=bound189?bound189->call(r,d):pcm187_call(r,d);
    if(legacy) r->op=PCM187_WRITE;
    if(r&&r->op==PCM189_STATUS&&bound189) r->buffer|=2u;
    return rc;
}
void pcm189_sid(const int16_t *d,unsigned n) { if(bound189) bound189->sid(d,n); else pcm187_sid(d,n); }
void pcm189_snapshot(pcm188_info *r) { if(bound189) bound189->snapshot(r); else pcm188_snapshot(r); }
int pcm189_test(void) { return bound189?bound189->test():pcm188_test_start(); }
void pcm189_tick(void) { if(bound189) bound189->tick(); else pcm188_tick(); }
#endif
