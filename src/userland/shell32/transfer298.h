#ifndef REDE_TRANSFER298_H
#define REDE_TRANSFER298_H
#include <stdint.h>
/* Shared transfer accounting and verified bounded byte pump. No ownership
 * of paths, buffers or files: the filesystem adapter publishes/rolls back. */
#define TM298_CHUNK 32768u
typedef struct { uint64_t bytes; unsigned files,dirs,started,seconds; } tm_progress298;
static inline void tm_account298(tm_progress298 *p,unsigned n){p->bytes+=n;}
static inline unsigned tm_kib298(const tm_progress298 *p){
    uint64_t k=p->bytes>>10;return k>0xffffffffu?0xffffffffu:(unsigned)k;
}
static inline unsigned tm_rate298(const tm_progress298 *p){return p->seconds?tm_kib298(p)/p->seconds:0;}
typedef int (*tm_read_fn298)(void *,unsigned,void *,unsigned);
typedef int (*tm_write_fn298)(void *,unsigned,const void *,unsigned);
static inline int tm_pump298(void *src,void *dst,tm_read_fn298 read,tm_write_fn298 write,tm_read_fn298 verify,
                            unsigned at,unsigned n,unsigned char *data,unsigned char *check,tm_progress298 *progress){
    if(!n||n>TM298_CHUNK||!read(src,at,data,n)||!write(dst,at,data,n)||!verify(dst,at,check,n))return 0;
    for(unsigned i=0;i<n;i++)if(data[i]!=check[i])return 0;
    tm_account298(progress,n);return 1;
}
#endif
