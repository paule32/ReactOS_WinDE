#ifndef REDE_PAULA189_H
#define REDE_PAULA189_H
#include "mixer189.h"
/* PAL Paula sample clock; signed 8-bit PCM, 4 DMA-style looping voices.
 * This is a sample playback engine, not a custom-chip bus emulator. */
#define PAULA189_CLOCK 3546895u
#define PAULA189_SAMPLES 480u
typedef struct { unsigned length,period,volume,loop,index,phase; int8_t data[PAULA189_SAMPLES]; } paula189_channel;
typedef struct { paula189_channel ch[4]; } paula189_state;
static inline int paula189_set(paula189_state *p,unsigned channel,const int16_t *data,unsigned n,unsigned period,unsigned volume,unsigned loop)
{
    if(channel>=4||n>PAULA189_SAMPLES||volume>64||loop>1|| (n&&(!data||period<124||period>65535))) return -1;
    paula189_channel *c=&p->ch[channel]; c->length=n;c->period=period;c->volume=volume;c->loop=loop;c->index=c->phase=0;
    for(unsigned i=0;i<n;i++) c->data[i]=(int8_t)(data[2*i]/256);
    return 0;
}
static inline int paula189_render(paula189_state *p,int16_t *out,unsigned frames)
{
    unsigned active=0;
    for(unsigned i=0;i<4;i++) active|=p->ch[i].length;
    if(!active) return 0;
    for(unsigned f=0;f<frames;f++) {
        int lr[2]={0,0};
        for(unsigned i=0;i<4;i++) {
            paula189_channel *c=&p->ch[i]; if(!c->length) continue;
            lr[(i==1||i==2)?1:0]+=(int)c->data[c->index]*(int)c->volume*2;
            c->phase+=PAULA189_CLOCK;
            /* 64-bit multiplication avoided: 65535*48000 fits unsigned. */
            unsigned threshold=c->period*PCM187_RATE;
            while(c->phase>=threshold) {
                c->phase-=threshold;
                if(++c->index==c->length) { c->index=0; if(!c->loop) { c->length=0; break; } }
            }
        }
        out[2*f]=mix189_clip(lr[0]);out[2*f+1]=mix189_clip(lr[1]);
    }
    return 1;
}
#endif
