#ifndef REDE_REGISTRY_GRAPHICS350_H
#define REDE_REGISTRY_GRAPHICS350_H
#include "registry214.h"
#include "../userland/win32/display350.h"
#define RG350_CHUNKS ((DISPLAY350_BYTES+63u)/64u)
static inline void rg350_name(char name[16],unsigned i) {
    pscopy209(name,"GraphicsConfig0",16);name[14]=(char)('0'+i);
}
/* Registry values are at most 64 bytes. All chunks are part of the same
 * CRC-protected hive generation, and never written individually to disk.
 * Serialize only the used monitor records; trailing members are zeroed. */
static inline int rg350_get(u8 *hive,vs297_config *out) {
    char name[16];vs297_config c={0};u8 *dst=(u8*)&c;
    rg350_name(name,0);u8 *v=reg214_value(hive,name,0);
    if(!v){
        for(unsigned i=1;i<RG350_CHUNKS;i++){
            rg350_name(name,i);if(reg214_value(hive,name,0))return -1;
        }
        *out=display350_default();return 1;
    }
    if(reg214_get(v+4)!=3||reg214_get(v+8)<16)return -1;
    reg214_copy(dst,v+44,16);
    if(c.magic!=VS297_MAGIC||c.version!=1||!c.count||c.count>VM293_MAX)return -1;
    unsigned len=16u+c.count*28u;
    for(unsigned i=0;i<RG350_CHUNKS;i++){
        unsigned off=i*64u,n=off<len?len-off:0;if(n>64)n=64;
        rg350_name(name,i);v=reg214_value(hive,name,0);
        if(!n){if(v)return -1;continue;}
        if(!v||reg214_get(v+4)!=3||reg214_get(v+8)!=n)return -1;
        reg214_copy(dst+off,v+44,n);
    }
    if(!vs297_valid(&c))return -1;
    *out=c;return 0;
}
static inline int rg350_set(u8 *hive,const vs297_config *c) {
    if(!vs297_valid(c))return -1;
    unsigned len=16u+c->count*28u;
    const u8 *src=(const u8*)c;char name[16];
    /* Preflight capacity: no in-memory mutation on a full registry. */
    unsigned needed=0,free=0;u8 *values=hive+4+32*40;
    for(unsigned i=0;i<32;i++)if(!reg214_get(values+i*108))free++;
    for(unsigned i=0;i<(len+63)/64;i++){
        rg350_name(name,i);if(!reg214_value(hive,name,0))needed++;
    }
    if(needed>free)return -1;
    for(unsigned i=0;i<RG350_CHUNKS;i++){
        unsigned off=i*64u,n=off<len?len-off:0;if(n>64)n=64;
        rg350_name(name,i);
        if(n){if(reg214_set(hive,name,3,src+off,n))return -1;}
        else {u8 *v=reg214_value(hive,name,0);if(v)reg214_zero(v,108);}
    }
    return 0;
}
#endif
