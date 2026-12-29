#ifndef REDE_DOS21_288_USER_H
#define REDE_DOS21_288_USER_H
#include "dos21_287.h"
#define DOS21_OUTPUT288 0xfedcu
#define DOS21_UNLOAD288 0xfeddu
#define DOS21_CATALOG288 0xfedeu
/* Helpers are also compilable in the existing non-PE host test harnesses. */
static inline unsigned dos21_catalog288(const char *name)
{
#ifdef REDE_DOS21_USE_DLL
    REDE_DOS21_REGS call={.eax=DOS21_CATALOG288,.edx=(uint32_t)(uintptr_t)name};
    return RedeDosInt21(&call)?call.eax:0;
#elif defined(__i386__) && defined(_WIN32)
    uint32_t a=DOS21_CATALOG288;unsigned char cf;
    __asm__ volatile("int $0x21; setc %1":"+a"(a),"=qm"(cf):"d"(name):"cc","memory");
    return cf?0:a;
#else
    (void)name;return 0;
#endif
}
/* Join an unqualified command with a C:/D: prompt, removing its final >.
 * Do not interpret network/USB prompts or rewrite explicit paths. */
static inline int dos21_local_path289(char *out,unsigned cap,const char *prompt,const char *name)
{
    if(!name||!*name||!prompt||!out||cap<4)return 0;
    if((prompt[0]!='C'&&prompt[0]!='D')||prompt[1]!=':'||
       (prompt[2]!='/'&&prompt[2]!='\\'))return 0;
    for(const char *p=name;*p;p++)if(*p==':'||*p=='/'||*p=='\\')return 0;
    unsigned n=0;while(prompt[n]&&n<cap-1){out[n]=prompt[n];n++;}
    if(prompt[n]||n<4||out[n-1]!='>')return 0;
    n--;
    if(out[n-1]!='/'&&out[n-1]!='\\'){if(n>=cap-1)return 0;out[n++]='/';}
    while(*name&&n<cap-1)out[n++]=*name++;
    if(*name)return 0;
    out[n]=0;return 1;
}
static inline int dos21_run288(const char *name,uint32_t *result,uint32_t *pid)
{
#ifdef REDE_DOS21_USE_DLL
    REDE_DOS21_REGS call={.eax=REDE_DOS21_EXEC,.edx=(uint32_t)(uintptr_t)name};
    int ok=RedeDosInt21(&call);
    *result=call.eax;
    *pid=ok?call.ebx:0;
    return ok;
#elif defined(__i386__) && defined(_WIN32)
    uint32_t a=0x4b00,b=0;unsigned char cf;
    __asm__ volatile("int $0x21; setc %2":"+a"(a),"+b"(b),"=qm"(cf):"d"(name):"cc","memory");
    *result=a;*pid=cf?0:b;return !cf;
#else
    (void)name;*result=1;*pid=0;return 0;
#endif
}
static inline unsigned dos21_read_output288(char *buf,unsigned cap,unsigned *dropped)
{
#ifdef REDE_DOS21_USE_DLL
    REDE_DOS21_REGS call={.eax=DOS21_OUTPUT288,.ecx=cap,.edx=(uint32_t)(uintptr_t)buf};
    int ok=RedeDosInt21(&call);
    *dropped=call.ebx;
    return ok?call.eax:0;
#elif defined(__i386__) && defined(_WIN32)
    uint32_t a=DOS21_OUTPUT288,b=0;unsigned char cf;
    __asm__ volatile("int $0x21; setc %2":"+a"(a),"+b"(b),"=qm"(cf):"c"(cap),"d"(buf):"cc","memory");
    *dropped=b;return cf?0:a;
#else
    (void)buf;(void)cap;*dropped=0;return 0;
#endif
}
static inline int dos21_unload288(unsigned pid)
{
#ifdef REDE_DOS21_USE_DLL
    REDE_DOS21_REGS call={.eax=DOS21_UNLOAD288,.ebx=pid};
    return RedeDosInt21(&call);
#elif defined(__i386__) && defined(_WIN32)
    uint32_t a=DOS21_UNLOAD288;unsigned char cf;
    __asm__ volatile("int $0x21; setc %1":"+a"(a),"=qm"(cf):"b"(pid):"cc","memory");return !cf;
#else
    (void)pid;return 0;
#endif
}
static inline int dos21_call60_288(uint32_t *value)
{
#if defined(__i386__) && defined(_WIN32)
    uint32_t a=*value;unsigned char cf;
    __asm__ volatile("int $0x60; setc %1":"+a"(a),"=qm"(cf)::"ecx","edx","cc","memory");*value=a;return !cf;
#else
    (void)value;return 0;
#endif
}
typedef void (*dos21_line288)(void *,const char *);
static inline void dos21_number288(void *ctx,dos21_line288 line,const char *prefix,uint32_t n)
{
    char text[80],digits[10];unsigned i=0,j=0;
    while(*prefix&&i<sizeof text-11)text[i++]=*prefix++;
    do{digits[j++]=(char)('0'+n%10);n/=10;}while(n);
    while(j)text[i++]=digits[--j];
    text[i]=0;line(ctx,text);
}
static inline int dos21_decimal288(const char *s,uint32_t *out)
{
    uint32_t n=0;if(!*s)return 0;
    while(*s){unsigned d=(unsigned)(*s++-'0');if(d>9||n>(0xffffffffu-d)/10u)return 0;n=n*10u+d;}
    *out=n;return 1;
}
static inline uint32_t dos21_run_report288(const char *name,void *ctx,dos21_line288 line)
{
    uint32_t rc,pid;int ok=dos21_run288(name,&rc,&pid);
    char chunk[128],text[128];unsigned used=0,dropped=0,anydrop=0,n;
    while((n=dos21_read_output288(chunk,sizeof chunk,&dropped))!=0){
        if(n>sizeof chunk)break;
        anydrop|=dropped;
        for(unsigned i=0;i<n;i++){
            char c=chunk[i];if(c=='\r')continue;
            if(c=='\n'||used==sizeof text-1){text[used]=0;line(ctx,text);used=0;if(c=='\n')continue;}
            text[used++]=c?c:' ';
        }
    }
    if(used){text[used]=0;line(ctx,text);}
    if(anydrop)line(ctx,"DOS21 output truncated.");
    dos21_number288(ctx,line,ok?"Exit code: ":"DOS21 error: ",rc);
    if(pid)dos21_number288(ctx,line,"Resident PID: ",pid);
    return rc;
}
static inline const char *dos21_subcommand288(const char *s,const char *keyword)
{
    while(*keyword){char c=*s++;if(c>='a'&&c<='z')c-=32;if(c!=*keyword++)return 0;}
    if(*s&&*s!=' ')return 0;
    while(*s==' ')s++;
    return s;
}
static inline int dos21_command288(const char *arg,void *ctx,dos21_line288 line,uint32_t *exit_code)
{
    const char *p;uint32_t n;
    if((p=dos21_subcommand288(arg,"RUN"))!=0){
        uint32_t code=1;
        if(*p)code=dos21_run_report288(p,ctx,line);
        else line(ctx,"Usage: DOS21 RUN program.exe");
        if(exit_code)*exit_code=code;
        return 1;
    }
    if((p=dos21_subcommand288(arg,"CALL"))!=0){n=7;if(*p&&!dos21_decimal288(p,&n))line(ctx,"Usage: DOS21 CALL [number]");
        else if(dos21_call60_288(&n))dos21_number288(ctx,line,"INT 60h result: ",n);else line(ctx,"INT 60h not installed or failed.");
        return 1;}
    if((p=dos21_subcommand288(arg,"UNLOAD"))!=0){if(!dos21_decimal288(p,&n)||!n)line(ctx,"Usage: DOS21 UNLOAD pid");
        else line(ctx,dos21_unload288(n)?"TSR unloaded.":"TSR unload denied or PID not resident.");
        return 1;}
    return 0;
}
#endif
