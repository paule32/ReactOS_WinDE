#ifndef DISPLAY359_HOST_H
#define DISPLAY359_HOST_H
#include "../src/userland/win32/display359.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static wallpaper336_pattern test_registry_pattern336;
static REDE_LSTATUS test_registry_open336(REDE_HKEY key,const char *path,uint32_t options,
                                        uint32_t rights,REDE_HKEY *handle)
{
    assert(key==HKEY_CURRENT_USER && !options && rights==KEY_QUERY_VALUE && !strcmp(path,WALL336_KEY));
    if (!test_registry_pattern336.version) return REG336_NOT_FOUND;
    *handle=1;
    return REG336_OK;
}
static REDE_LSTATUS test_registry_query336(REDE_HKEY key,const char *name,uint32_t *reserved,
                                         uint32_t *type,uint8_t *data,uint32_t *size)
{
    assert(key==1 && !reserved && !strcmp(name,WALL336_VALUE) && *size==sizeof test_registry_pattern336);
    *type=REG336_BINARY;
    memcpy(data,&test_registry_pattern336,*size);
    return REG336_OK;
}
static REDE_LSTATUS test_registry_close336(REDE_HKEY key) { assert(key==1); return REG336_OK; }
void *LoadLibraryA(const char *name) { assert(!strcmp(name,"ADVAPI32.DLL")); return (void *)1; }
REDE_FARPROC GetProcAddress(void *module,const char *name)
{
    assert(module==(void *)1);
    if (!strcmp(name,"RegOpenKeyExA")) return (REDE_FARPROC)test_registry_open336;
    if (!strcmp(name,"RegQueryValueExA")) return (REDE_FARPROC)test_registry_query336;
    if (!strcmp(name,"RegCloseKey")) return (REDE_FARPROC)test_registry_close336;
    return 0;
}
int FreeLibrary(void *module) { assert(module==(void *)1); return 1; }

uint32_t RedeCdStat(rede_cd56 *r) { (void)r; return REDE54_ERR; }
uint32_t RedeCdNext(rede_cd56 *r) { (void)r; return REDE54_ERR; }

static display359_packet test_packet;
static unsigned about_calls,test_allocations;
static uint8_t test_saved362[126];
static unsigned test_begin362;
static int test_save_result362;
int RedeSaveFileA(REDE_HWND owner,const REDE_SAVEFILEA *options,const void *data,uint32_t size)
{
    assert(owner && !strcmp(options->caption,"Save Pattern") &&
           !strcmp(options->filename,"PATTERN.BMP") && size==sizeof test_saved362);
    memcpy(test_saved362,data,size);
    ++test_begin362;
    return 1;
}
int RedeSaveFileResult(REDE_HWND owner)
{
    assert(owner);
    return test_save_result362;
}

static REDE_OPENFILEA test_open_options;
static REDE_OPENFILE_RESULTA test_open_file;
static unsigned test_open_calls;
static int test_open_result;
int RedeOpenFileA(REDE_HWND owner,const REDE_OPENFILEA *options)
{
    assert(owner && options);
    test_open_options=*options;
    ++test_open_calls;
    return 1;
}
int RedeOpenFileResult(REDE_HWND owner,REDE_OPENFILE_RESULTA *selected)
{
    assert(owner && selected);
    if (test_open_result==REDE_OPEN_SELECTED) *selected=test_open_file;
    return test_open_result;
}

void *VirtualAlloc(void *a,uint32_t size,uint32_t type,uint32_t protection)
{
    assert(!a && type==0x3000 && protection==4);
    void *p=calloc(1,size);
    if (p) ++test_allocations;
    return p;
}
int VirtualFree(void *a,uint32_t size,uint32_t type)
{
    assert(a && !size && type==0x8000 && test_allocations);
    free(a);
    --test_allocations;
    return 1;
}
int MessageBoxA(uint32_t owner,const char *text,const char *caption,uint32_t type)
{
    assert(owner==test_packet.view.panel.slot);
    assert(strstr(text,"screen savers") && !strcmp(caption,"About Display Settings") &&
           type==MB_ICONINFORMATION);
    ++about_calls;
    return IDOK;
}
static inline void event(unsigned op,unsigned a,unsigned b)
{
    panel159_wire *p=&test_packet.view.panel;
    p->version=PANEL159_ABI; p->kind=DISPLAY359; p->slot=4; p->op=op; p->a=a; p->b=b;
    assert(!panel_entry159(p));
}
static inline unsigned client_point(unsigned x,unsigned y)
{
    return (x+4)|((y+24)<<16);
}
static inline void mouse(unsigned op,unsigned x,unsigned y)
{
    event(op,client_point(x,y),0);
}
static inline void click(unsigned x,unsigned y)
{
    mouse(MDI_DOWN,x,y);
    mouse(MDI_UP,x,y);
}
static inline void key(unsigned ascii,unsigned scan)
{
    event(MDI_KEY,ascii,scan);
}
static inline void tick(unsigned now)
{
    test_packet.input.ticks=now;
    event(MDI_WHEEL,0,DISPLAY359_SERVICE);
}
static inline int label_has(unsigned id,const char *needle)
{
    char buf[64]={0};
    SendMessageA(control(id),REDE_WM_GETTEXT,sizeof buf,(REDE_LPARAM)(uintptr_t)buf);
    return strstr(buf,needle)!=0;
}
static inline int status_has(const char *needle)
{
    char buf[64]={0};
    SendMessageA(status,REDE_WM_GETTEXT,sizeof buf,(REDE_LPARAM)(uintptr_t)buf);
    return strstr(buf,needle)!=0;
}
#endif
