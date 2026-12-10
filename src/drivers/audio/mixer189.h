#ifndef REDE_MIXER189_H
#define REDE_MIXER189_H
#include "pcm187.h"
#if defined(REDE_FREESTANDING) && !defined(PCM189_MODULE)
#define MIX189_SOURCES 6u
#define MIX189_CAP (PCM187_FRAMES*2u)
#else
#define MIX189_SOURCES 10u
#define MIX189_CAP (PCM187_FRAMES*4u)
#endif
typedef struct { uint32_t owner; unsigned head,count,gain; int16_t pcm[MIX189_CAP*2]; } mix189_stream;
typedef struct { mix189_stream source[MIX189_SOURCES]; unsigned volume,master_gain; } mix189_state;
static inline mix189_stream *mix189_find(mix189_state *m,uint32_t owner,int create)
{
    mix189_stream *free_slot=0;
    if(!owner) return 0;
    for(unsigned i=0;i<MIX189_SOURCES;i++) {
        mix189_stream *s=&m->source[i];
        if(s->owner==owner) return s;
        if(!s->owner&&!free_slot) free_slot=s;
    }
    if(create&&free_slot) { free_slot->owner=owner; free_slot->gain=PCM190_GAIN_DEFAULT; return free_slot; }
    return 0;
}
static inline unsigned mix189_write(mix189_state *m,uint32_t owner,const int16_t *p,unsigned n)
{
    mix189_stream *s=mix189_find(m,owner,1);
    if(!s||!p||n>MIX189_CAP-s->count) return 0;
    for(unsigned i=0;i<n;i++) {
        unsigned at=(s->head+s->count+i)%MIX189_CAP;
        s->pcm[2*at]=p[2*i]; s->pcm[2*at+1]=p[2*i+1];
    }
    s->count+=n; return n;
}
static inline unsigned mix189_pending(mix189_state *m,uint32_t owner)
{ mix189_stream *s=mix189_find(m,owner,0); return s?s->count:0; }
static inline void mix189_close(mix189_state *m,uint32_t owner)
{ mix189_stream *s=mix189_find(m,owner,0); if(s) { s->owner=0; s->head=s->count=0; } }
static inline int mix190_valid_gain(unsigned g)
{ return !(g&~0x1ffffu)&&(g&255u)<=100u&&((g>>8)&255u)<=100u; }
static inline int mix190_scale(int value,unsigned gain,unsigned right)
{ return gain&PCM190_MUTE?0:value*(int)((gain>>(right?8:0))&255u)/100; }
static inline int16_t mix189_clip(int v)
{ return (int16_t)(v>32767?32767:v< -32768?-32768:v); }
static inline int mix189_render(mix189_state *m,int16_t *out,unsigned frames)
{
    unsigned active=0;
    for(unsigned i=0;i<MIX189_SOURCES;i++) active|=m->source[i].count;
    if(!active) return 0;
    for(unsigned f=0;f<frames;f++) {
        int l=0,r=0;
        for(unsigned i=0;i<MIX189_SOURCES;i++) {
            mix189_stream *s=&m->source[i];
            if(!s->count) continue;
            l+=mix190_scale(s->pcm[2*s->head],s->gain,0); r+=mix190_scale(s->pcm[2*s->head+1],s->gain,1);
            s->head=(s->head+1)%MIX189_CAP; s->count--;
        }
        /* master_gain is initialized by the driver; zero-initialized legacy
         * host fixtures keep the Stage 189 scalar unless explicitly enabled. */
        unsigned g=m->master_gain?m->master_gain&0x1ffffu:PCM190_GAIN_DEFAULT;
        out[2*f]=mix189_clip(mix190_scale(l*(int)m->volume/100,g,0));
        out[2*f+1]=mix189_clip(mix190_scale(r*(int)m->volume/100,g,1));
    }
    return 1;
}
#endif
