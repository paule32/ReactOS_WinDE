#ifndef QXL294_H
#define QXL294_H
#define QXL294_SERVICE 14u
#define QXL294_ABI 2u
#include "qxl299_ring.h"
#define QXL294_ROM_MAGIC 0x4f525851u
#define QXL294_RAM_MAGIC 0x41525851u
typedef struct { unsigned size,ram,vram,rom,io; } qxl294_info;
/* Read-only PCI snapshot. BAR lengths and ownership must be verified separately. */
static inline int qxl294_probe(unsigned ids,unsigned classrev,const unsigned *bar,qxl294_info *out) {
 if(!bar||!out||ids!=0x01001b36u||(classrev>>24)!=3) return -1;
 for(unsigned i=0;i<3;i++) if((bar[i]&7u)||!(bar[i]&~15u)||bar[i]==0xffffffffu) return -2;
 if((bar[3]&3u)!=1u||!(bar[3]&~3u)||(bar[3]&~3u)>0xffffu) return -2;
 *out=(qxl294_info){sizeof(*out),bar[0]&~15u,bar[1]&~15u,bar[2]&~15u,bar[3]&~3u};return 0;
}
static inline int qxl294_range(unsigned base,unsigned size,unsigned off,unsigned len,unsigned *addr) {
 if(!addr||!base||!size||!len||base>0xffffffffu-size||off>size||len>size-off) return -1;
 *addr=base+off;return 0;
}
/* Caller supplies a validated, mapped ROM or RAM header. No hardware writes. */
static inline int qxl294_magic(const volatile unsigned *p,unsigned bytes,unsigned expected) {
 if(!p||bytes<4||((__UINTPTR_TYPE__)p&3u)||(expected!=QXL294_ROM_MAGIC&&expected!=QXL294_RAM_MAGIC)) return -1;
 return *p==expected?0:-2;
}
typedef struct { unsigned size,abi; int (*probe)(unsigned,unsigned,const unsigned *,qxl294_info *); int (*range)(unsigned,unsigned,unsigned,unsigned,unsigned *); int (*magic)(const volatile unsigned *,unsigned,unsigned); int (*push)(volatile qxl299_ring *,unsigned,unsigned,const qxl299_command *); int (*pop)(volatile qxl299_ring *,unsigned,unsigned,unsigned long long *); int (*address)(unsigned,unsigned,unsigned,unsigned,unsigned long long,unsigned long long,unsigned long long,unsigned long long *); } qxl294_service;
#endif
