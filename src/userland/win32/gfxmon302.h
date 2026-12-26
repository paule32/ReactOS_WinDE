#ifndef GFXMON302_H
#define GFXMON302_H
#include "gfxmon296.h"
typedef struct { unsigned values[32],next,count; } gfx302_history;
static inline void gfx302_push(gfx302_history *h,unsigned v){h->values[h->next]=v;h->next=(h->next+1)%32;if(h->count<32)h->count++;}
static inline void gfx302_plot(const gfx302_history *h,char *out){for(unsigned i=0;i<h->count;i++){unsigned v=h->values[(h->next+32-h->count+i)%32];out[i]=" .:-=+*#%@"[v>=90?9:v/10];}out[h->count]=0;}
static inline int gfx302_mean(const video292_sample *a,const video292_sample *b,unsigned *ms){unsigned f=b->frames[0]-a->frames[0],fh=b->frames[1]-a->frames[1]-(b->frames[0]<a->frames[0]);unsigned t=b->ticks[0]-a->ticks[0],th=b->ticks[1]-a->ticks[1]-(b->ticks[0]<a->ticks[0]);if(!f||fh||th||t>429496729u)return -1;*ms=t*10/f;return 0;}
#endif
