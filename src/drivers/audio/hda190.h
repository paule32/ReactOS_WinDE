#ifndef REDE_HDA190_H
#define REDE_HDA190_H
/* Polling Intel HDA output, PCM 48 kHz / stereo / s16. The supervisor
 * installs an uncached MMIO mapping and pins the BDL + sample ring. */
#define HDA190_RING 8u
#define HDA190_BYTES (PCM187_FRAMES*4u)
typedef struct { uint32_t lo,hi,bytes,flags; } hda190_desc;
typedef struct {
    volatile uint8_t *mmio;
    unsigned sd,codec,dac,pin,active,last,tail,queued,submitted,completed,errors,fault;
    unsigned valid[HDA190_RING];
    volatile hda190_desc *bdl;
    int16_t (*pcm)[PCM187_FRAMES*2];
} hda190_state;
static inline unsigned hda190_r(hda190_state *h,unsigned at,unsigned size)
{
    if(size==1)return h->mmio[at];
    if(size==2)return *(volatile uint16_t *)(h->mmio+at);
    return *(volatile uint32_t *)(h->mmio+at);
}
static inline void hda190_w(hda190_state *h,unsigned at,unsigned size,unsigned v)
{
    if(size==1)h->mmio[at]=(uint8_t)v;
    else if(size==2)*(volatile uint16_t *)(h->mmio+at)=(uint16_t)v;
    else *(volatile uint32_t *)(h->mmio+at)=v;
}
static inline int hda190_wait(hda190_state *h,unsigned at,unsigned size,unsigned mask,unsigned value)
{
    for(unsigned i=0;i<200000u;i++)if((hda190_r(h,at,size)&mask)==value)return 1;
    return 0;
}
static inline int hda190_verb(hda190_state *h,unsigned node,unsigned command,unsigned *result)
{
    if(!hda190_wait(h,0x68,2,1,0))return 0;
    hda190_w(h,0x68,2,2);hda190_w(h,0x60,4,(h->codec<<28)|(node<<20)|command);
    hda190_w(h,0x68,2,1);
    if(!hda190_wait(h,0x68,2,3,2))return 0;
    *result=hda190_r(h,0x64,4);hda190_w(h,0x68,2,2);return 1;
}
static inline int hda190_param(hda190_state *h,unsigned node,unsigned p,unsigned *v)
{ return hda190_verb(h,node,0xf0000u|p,v); }
static inline void hda190_clear(hda190_state *h,unsigned n)
{ for(unsigned j=0;j<PCM187_FRAMES*2;j++)h->pcm[n][j]=0;h->valid[n]=0; }
static inline int hda190_halt(hda190_state *h)
{
    if(!h->mmio||!h->sd)return 1;
    hda190_w(h,h->sd,1,0);
    if(!hda190_wait(h,h->sd,1,2,0)){h->fault=1;return 0;}
    hda190_w(h,h->sd,1,1);if(!hda190_wait(h,h->sd,1,1,1)){h->fault=1;return 0;}
    hda190_w(h,h->sd,1,0);if(!hda190_wait(h,h->sd,1,1,0)){h->fault=1;return 0;}
    h->active=h->last=h->tail=h->queued=0;
    for(unsigned i=0;i<HDA190_RING;i++)hda190_clear(h,i);
    return 1;
}
static inline int hda190_init(hda190_state *h)
{
    unsigned value,root,afg=0,widgets,cap;
    if(!h->mmio||!h->bdl||!h->pcm)return 0;
    hda190_w(h,0x20,4,0);hda190_w(h,0x4c,1,0);hda190_w(h,0x5c,1,0);
    hda190_w(h,8,4,0);if(!hda190_wait(h,8,4,1,0))return 0;
    hda190_w(h,8,4,1);if(!hda190_wait(h,8,4,1,1))return 0;
    if(!hda190_wait(h,0xe,2,1,1)) { /* try any reported codec */
        if(!hda190_r(h,0xe,2))return 0;
    }
    unsigned codecs=hda190_r(h,0xe,2)&0x7fffu;
    for(h->codec=0;h->codec<15;h->codec++)if(codecs&(1u<<h->codec))break;
    if(h->codec==15||!hda190_param(h,0,4,&root))return 0;
    unsigned start=(root>>16)&255u,n=root&255u;
    for(unsigned i=0;i<n;i++)if(hda190_param(h,start+i,5,&value)&&(value&255u)==1){afg=start+i;break;}
    if(!afg||!hda190_param(h,afg,4,&widgets))return 0;
    start=(widgets>>16)&255u;n=widgets&255u;
    /* Supported topology: a line-out pin connected directly to a DAC.
     * Complex selector/mixer graph routing is not guessed. */
    h->dac=h->pin=0;
    for(unsigned i=0;i<n&&!h->pin;i++) {
        unsigned pin=start+i,conn,len,pc;
        if(!hda190_param(h,pin,9,&cap)||((cap>>20)&15)!=4||!hda190_param(h,pin,0x0c,&pc)||!(pc&16))continue;
        if(!hda190_param(h,pin,0x0e,&len)||!(len&127)||len&128)continue;
        for(unsigned j=0;j<(len&127);j++) {
            if(!hda190_verb(h,pin,0xf0200u|(j&~3u),&conn))break;
            unsigned dac=(conn>>(8*(j&3)))&255u;
            if(dac<start||dac>=start+n||!hda190_param(h,dac,9,&cap)||((cap>>20)&15)!=0)continue;
            if(!hda190_verb(h,pin,0x70100u|j,&value))continue;
            h->pin=pin;h->dac=dac;break;
        }
    }
    if(!h->pin)return 0;
    cap=hda190_r(h,0,2);if(!(cap&0xf000u))return 0;
    h->sd=0x80+((cap>>8)&15)*0x20;
    if(!hda190_halt(h))return 0;
    (void)hda190_verb(h,afg,0x70500,&value);
    (void)hda190_verb(h,h->dac,0x70500,&value);
    (void)hda190_verb(h,h->pin,0x70500,&value);
    if(!hda190_verb(h,h->pin,0x70740,&value)||!hda190_verb(h,h->dac,0x70610,&value)||!hda190_verb(h,h->dac,0x20011,&value))return 0;
    if(hda190_param(h,h->dac,0x12,&value)) { unsigned gain=value&127u;(void)hda190_verb(h,h->dac,0x3b000u|gain,&value); }
    if(hda190_param(h,h->pin,0x12,&value)) { unsigned gain=value&127u;(void)hda190_verb(h,h->pin,0x3b000u|gain,&value); }
    return 1;
}
static inline int hda190_start(hda190_state *h)
{
    for(unsigned i=0;i<HDA190_RING;i++) {
        h->bdl[i].lo=(uint32_t)(uintptr_t)h->pcm[i];h->bdl[i].hi=0;
        h->bdl[i].bytes=HDA190_BYTES;h->bdl[i].flags=0;
    }
    __asm__ volatile("":::"memory");
    hda190_w(h,h->sd+3,1,0x1c);hda190_w(h,h->sd+8,4,HDA190_RING*HDA190_BYTES);
    hda190_w(h,h->sd+12,2,HDA190_RING-1);hda190_w(h,h->sd+0x12,2,0x11);
    hda190_w(h,h->sd+0x18,4,(uint32_t)(uintptr_t)h->bdl);hda190_w(h,h->sd+0x1c,4,0);
    hda190_w(h,h->sd+2,1,0x10);hda190_w(h,h->sd,1,2);
    if(!hda190_wait(h,h->sd,1,2,2))return 0;
    h->active=1;return 1;
}
static inline void hda190_poll(hda190_state *h)
{
    if(!h->active||h->fault)return;
    unsigned status=hda190_r(h,h->sd+3,1);
    if(status&0x18){h->errors++;(void)hda190_halt(h);return;}
    unsigned pos=hda190_r(h,h->sd+4,4)%(HDA190_BYTES*HDA190_RING),slot=pos/HDA190_BYTES;
    while(h->last!=slot) {
        if(h->valid[h->last]){h->queued--;h->completed++;}
        hda190_clear(h,h->last);h->last=(h->last+1)%HDA190_RING;
    }
    if(!h->queued)(void)hda190_halt(h);
}
static inline unsigned hda190_write(hda190_state *h,const int16_t *p,unsigned frames,int immediate)
{
    hda190_poll(h);
    if(h->fault||h->queued>=HDA190_RING-2)return 0;
    unsigned i=h->tail;
    if(h->active) {
        unsigned distance=(i+HDA190_RING-h->last)%HDA190_RING;
        if(distance<2)i=(h->last+2)%HDA190_RING;
    }
    if(h->valid[i])return 0;
    for(unsigned j=0;j<PCM187_FRAMES*2;j++)h->pcm[i][j]=j<frames*2?p[j]:0;
    h->valid[i]=1;h->queued++;h->submitted++;h->tail=(i+1)%HDA190_RING;
    if(!h->active&&(immediate||h->queued>=2)&&!hda190_start(h)){h->errors++;(void)hda190_halt(h);return 0;}
    return frames;
}
#endif
