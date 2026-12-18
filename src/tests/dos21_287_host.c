/* Exercise the real syscall dispatch, page-table user copy and DOS flags. */
#include "../kernel/userland/service.h"
#include "../common/dos21_287.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static ul32 pages[4][1024];
static unsigned env287=DOS21_TEXT287, calls;
static void *phys287(void *ctx,ul32 address)
{
    (void)ctx;
    return address>=4096&&address<4*4096&&!(address&4095)?pages[address/4096]:0;
}
static ul32 broker287(void *ctx,const char *name)
{
    (void)ctx;
    if(!name)return env287;
    calls++;
    if(!strcmp(name,"CALC.EXE"))return DOS21_WIN32_PE287;
    if(!strcmp(name,"DBASEC.EXE"))return DOS21_DOS32_PE287;
    return 0;
}
static ul_trap46 trap287(unsigned ax,unsigned dx)
{
    ul_trap46 f={0};f.saved_esp=DOS21_MARK287;f.eax=ax;f.edx=dx;
    f.ebx=0x1234;f.edi=0xaabbccdd;f.esi=0x87654321;f.flags=0x246;f.cs=0x1b;return f;
}
int main(void)
{
    static ul_processes procs;
    ul_platform43 platform={.phys=phys287};
    ul_service49 service={.platform=&platform,.processes=&procs,.pid=7,.dos21=broker287};
    ul_context46 cpu={0};
    ul_gate49 g={.cpu=&cpu,.service=&service,.call_mode=1};
    const ul32 user=UL_USER_LOW;
    procs.slots[0]=(ul_process){.pid=7,.space=4096,.state=UL_RUNNING};
    pages[1][user>>22]=8192|7;
    pages[2][(user>>12)&1023]=12288|7;
    ul_trap46 f=trap287(DOS21_ID287,0);
    assert(!ul_trap_dispatch49(&g,&f)&&f.eax==DOS21_MAGIC287&&f.ebx==DOS21_TEXT287&&!(f.flags&1));
    assert(f.flags==0x246&&f.edi==0xaabbccdd&&f.esi==0x87654321);
    env287=DOS21_GUI287;f=trap287(DOS21_ID287,0);
    assert(!ul_trap_dispatch49(&g,&f)&&f.ebx==DOS21_GUI287);
    strcpy((char*)pages[3],"CALC.EXE");f=trap287(DOS21_PROBE287,user);
    assert(!ul_trap_dispatch49(&g,&f)&&f.eax==DOS21_WIN32_PE287&&!(f.flags&1)&&calls==1);
    strcpy((char*)pages[3],"DBASEC.EXE");f=trap287(DOS21_PROBE287,user);
    assert(!ul_trap_dispatch49(&g,&f)&&f.eax==DOS21_DOS32_PE287&&!(f.flags&1)&&calls==2);
    strcpy((char*)pages[3],"MISSING.EXE");f=trap287(DOS21_PROBE287,user);
    assert(!ul_trap_dispatch49(&g,&f)&&!f.eax&&(f.flags&1)&&calls==3);
    f=trap287(DOS21_PROBE287,0x1000);
    assert(!ul_trap_dispatch49(&g,&f)&&!f.eax&&(f.flags&1)&&calls==3);
    memset(pages[3],'X',sizeof pages[3]);f=trap287(DOS21_PROBE287,user+4090);
    assert(!ul_trap_dispatch49(&g,&f)&&!f.eax&&(f.flags&1)&&calls==3);
    f=trap287(DOS21_PROBE287,user);
    assert(!ul_trap_dispatch49(&g,&f)&&!f.eax&&(f.flags&1)&&calls==3);
    f=trap287(0x3000,0);
    assert(!ul_trap_dispatch49(&g,&f)&&f.eax==7&&!(f.flags&1));
    f=trap287(0x4b00,user);
    assert(!ul_trap_dispatch49(&g,&f)&&f.eax==1&&(f.flags&1));
    f=trap287(DOS21_ID287,0);f.saved_esp=0;
    assert(!ul_trap_dispatch49(&g,&f)&&f.eax==0xffffffffu&&f.ebx==0x1234);
    f=trap287(UL49_PID,0);f.saved_esp=0;
    assert(!ul_trap_dispatch49(&g,&f)&&f.eax==7);
    f=trap287(0x4c2a,0);
    assert(ul_trap_dispatch49(&g,&f)==1&&g.completion==2&&cpu.result==42);
    puts("DOS21 identity, environment, PE probe, pointer bounds, CF, exit and INT80 isolation OK");
    return 0;
}
