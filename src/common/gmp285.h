#ifndef REDE_GMP285_H
#define REDE_GMP285_H
/* Shared GMP-shaped API: native builds use private NASM GMP32; original
 * Project 285 host fixtures may still link against system GNU GMP. */
#include <gmp.h>
#include <stddef.h>
#ifdef _WIN32
#include "../userland/shell32/heap.h"
_Static_assert(GMP_LIMB_BITS==32 && sizeof(mp_limb_t)==4, "GMP must target IA-32");
static inline void *gmp285_alloc(size_t n) { return HeapAlloc(GetProcessHeap(),0,n?n:1); }
static inline void gmp285_free(void *p) { if(p) HeapFree(GetProcessHeap(),0,p); }
static inline void *gmp285_required(size_t n)
{
    void *p=gmp285_alloc(n);
    if(!p){ExitProcess(8);for(;;){}}
    return p;
}
static inline void *gmp285_resize(void *p,size_t old,size_t n)
{
    (void)old;
    void *q=p?HeapReAlloc(GetProcessHeap(),0,p,n?n:1):gmp285_alloc(n);
    if(!q){ExitProcess(8);for(;;){}}
    return q;
}
static inline void gmp285_release(void *p,size_t n){(void)n;gmp285_free(p);}
static inline void gmp285_init(void)
{
    static int ready;
    if(!ready){mp_set_memory_functions(gmp285_required,gmp285_resize,gmp285_release);ready=1;}
}
#else
#include <stdlib.h>
static inline void *gmp285_alloc(size_t n){return malloc(n?n:1);}
static inline void gmp285_free(void *p){free(p);}
static inline void gmp285_init(void){}
#endif
#define GMP285_PREC 256u
static inline size_t gmp285_len(const char *s){size_t n=0;while(s[n])n++;return n;}
static inline char *gmp285_unsigned(char *p,unsigned long n)
{
    char tmp[3*sizeof n];unsigned i=0;
    do{tmp[i++]=(char)('0'+n%10);n/=10;}while(n);
    while(i)*p++=tmp[--i];
    return p;
}
/* Caller owns the returned buffer. Use scientific notation for large/small
 * exponents, never allocate a string proportional to an enormous exponent. */
static inline char *gmp285_float_text(mpf_srcptr value,size_t digits)
{
    mp_exp_t exp;
    char *raw=mpf_get_str(0,&exp,10,digits,value);
    if(!raw)return 0;
    const char *s=raw;int negative=*s=='-';if(negative)s++;
    size_t n=gmp285_len(s);
    if(n>(size_t)-1-96){gmp285_free(raw);return 0;}
    char *out=gmp285_alloc(n+96),*p=out;
    if(!out){gmp285_free(raw);return 0;}
    if(!n){*p++='0';}
    else{
        if(negative)*p++='-';
        if(exp<=0 && exp>=-6){*p++='0';*p++='.';for(mp_exp_t i=exp;i<0;i++)*p++='0';while(*s)*p++=*s++;}
        else if(exp>0 && exp<=64){
            for(mp_exp_t i=0;i<exp;i++)*p++=*s?*s++:'0';
            if(*s){*p++='.';while(*s)*p++=*s++;}
        }else{
            *p++=*s++;
            if(*s){*p++='.';while(*s)*p++=*s++;}
            *p++='e';
            if(exp<=0){*p++='-';p=gmp285_unsigned(p,0ul-(unsigned long)exp+1ul);}
            else{*p++='+';p=gmp285_unsigned(p,(unsigned long)exp-1ul);}
        }
    }
    *p=0;gmp285_free(raw);return out;
}
#endif
