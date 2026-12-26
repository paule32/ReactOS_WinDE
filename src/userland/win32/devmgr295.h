#ifndef DEVMGR295_H
#define DEVMGR295_H
#include "panel159.h"
/* Read-only snapshot, copied by supervisor; no pointers or I/O privileges. */
typedef struct { unsigned bdf,ids,cls,irq; } dev295_record;
typedef struct { unsigned count,truncated; dev295_record rows[64]; } dev295_snapshot;
static inline const char *dev295_class(unsigned cls) {
 switch(cls>>24) {case 1:return "Storage";case 2:return "Network";case 3:return "Display";case 4:return "Multimedia";case 6:return "Bridge";case 12:return "Serial bus";default:return "Other";}
}
static inline void dev295_hex(char *p,unsigned v,unsigned n) {while(n){--n;p[n]="0123456789ABCDEF"[v&15];v>>=4;}}
static inline void dev295_row(char *p,const dev295_record *r) {
 const char *s=dev295_class(r->cls);unsigned i=0;while(*s)p[i++]=*s++;while(i<12)p[i++]=' ';
 dev295_hex(p+12,r->bdf>>16,2);p[14]=':';dev295_hex(p+15,r->bdf>>11,2);p[15]="0123456789ABCDEF"[(r->bdf>>15)&1];p[17]='.';dev295_hex(p+18,r->bdf>>8,1);p[18]="0123456789ABCDEF"[(r->bdf>>8)&7];p[19]=' ';
 dev295_hex(p+20,r->ids&65535,4);p[24]=':';dev295_hex(p+25,r->ids>>16,4);p[29]=' ';p[30]='I';p[31]='R';p[32]='Q';p[33]=' ';dev295_hex(p+34,r->irq&255,2);p[36]=0;
}
#endif
