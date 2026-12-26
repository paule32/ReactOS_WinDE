#ifndef VIDEO_STATS292_H
#define VIDEO_STATS292_H
#include <stdint.h>
typedef struct {
 uint32_t size,abi;
 uint32_t calls[2],frames[2],rows[2],bytes[2],ticks[2];
 uint32_t min_ticks,max_ticks,now;
} video292_sample;
static inline uint64_t video292_u64(const uint32_t a[2]) {
 return ((uint64_t)a[1]<<32)|a[0];
}
typedef struct { double fps,bytes_sec,rows_sec,mean_ms; } video292_rates;
static inline int video292_rates_get(const video292_sample *a,const video292_sample *b,video292_rates *r) {
 if(!a||!b||!r||a->size!=60||b->size!=60||a->abi!=1||b->abi!=1) return -1;
 uint32_t dt=b->now-a->now;
 if(!dt||dt>0x7fffffffu) return -1;
 uint64_t f=video292_u64(b->frames)-video292_u64(a->frames);
 r->fps=(double)f*100/dt;
 r->bytes_sec=(double)(video292_u64(b->bytes)-video292_u64(a->bytes))*100/dt;
 r->rows_sec=(double)(video292_u64(b->rows)-video292_u64(a->rows))*100/dt;
 r->mean_ms=f?(double)(video292_u64(b->ticks)-video292_u64(a->ticks))*10/f:0;
 return 0;
}
#endif
