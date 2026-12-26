#ifndef QXL299_RING_H
#define QXL299_RING_H
/* QXL ring header: five little-endian 32-bit words. Caller validates
 * mapped RAM, ring offset and exclusive single producer/consumer ownership. */
typedef struct { unsigned num_items,prod,notify_on_prod,cons,notify_on_cons; } qxl299_ring;
typedef struct { unsigned long long data; unsigned type,pad; } qxl299_command;
static inline void qxl299_barrier(void) { unsigned v=0; __asm__ __volatile__("lock; addl $0, %0" : "+m"(v) :: "memory", "cc"); }
static inline int qxl299_check(volatile qxl299_ring *r,unsigned bytes,unsigned n,unsigned stride) {
 if(!r||((__UINTPTR_TYPE__)r&3u)||!n||(n&(n-1))||bytes<20||!stride||n>(bytes-20)/stride||r->num_items!=n) return -1;
 return 0;
}
/* Return 1 when notification threshold reached, 0 otherwise, -2 full. */
static inline int qxl299_push(volatile qxl299_ring *r,unsigned bytes,unsigned n,const qxl299_command *cmd) {
 if(!cmd||qxl299_check(r,bytes,n,16)) return -1;
 unsigned p=r->prod,c=r->cons; qxl299_barrier();
 if(p-c>n) return -1;
 if(p-c==n) return -2;
 volatile unsigned char *dst=(volatile unsigned char *)r+20+(p&(n-1))*16;
 const unsigned char *src=(const unsigned char *)cmd;
 for(unsigned i=0;i<16;i++) dst[i]=src[i];
 qxl299_barrier(); r->prod=p+1; qxl299_barrier();
 return r->notify_on_prod==p+1;
}
/* Release ring contains 64-bit release IDs. Empty returns -2. */
static inline int qxl299_pop(volatile qxl299_ring *r,unsigned bytes,unsigned n,unsigned long long *id) {
 if(!id||qxl299_check(r,bytes,n,8)) return -1;
 unsigned c=r->cons,p=r->prod; qxl299_barrier();
 if(p-c>n) return -1;
 if(p==c) return -2;
 const volatile unsigned char *src=(const volatile unsigned char *)r+20+(c&(n-1))*8;
 unsigned char *dst=(unsigned char *)id;
 for(unsigned i=0;i<8;i++) dst[i]=src[i];
 qxl299_barrier(); r->cons=c+1; qxl299_barrier();
 return r->notify_on_cons==c+1;
}
/* Encode an offset in a previously registered QXL memory slot. */
static inline int qxl299_address(unsigned slot,unsigned generation,unsigned sb,unsigned gb,unsigned long long offset,unsigned long long length,unsigned long long capacity,unsigned long long *out) {
 if(!out||!sb||!gb||sb>16||gb>16||!length||offset>=capacity||length>capacity-offset||slot>=(1u<<sb)||generation>=(1u<<gb)) return -1;
 unsigned bits=64-sb-gb; unsigned long long limit=1ull<<bits;
 if(offset>=limit||length>limit-offset) return -1;
 *out=((unsigned long long)slot<<(64-sb))|((unsigned long long)generation<<bits)|offset; return 0;
}
#endif
