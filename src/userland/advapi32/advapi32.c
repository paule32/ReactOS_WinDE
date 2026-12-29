#include "advapi32.h"
#include "../../common/registry336.h"

#define REG336_HANDLES 32u
#define REG336_RIGHTS 7u
#define REG336_ACCESS_MASK (KEY_ALL_ACCESS | 0x0300u)

static struct {
    REDE_HKEY handle;
    uint32_t key, access;
} keys336[REG336_HANDLES];
static uint32_t sequence336;

static int name_copy336(char *out,unsigned capacity,const char *in)
{
    if (!in) { out[0]=0; return 1; }
    for (unsigned i=0;i<capacity;++i) {
        if (!(out[i]=in[i])) return 1;
    }
    return 0;
}

static unsigned key_slot336(REDE_HKEY key)
{
    for (unsigned i=0;i<REG336_HANDLES;++i)
        if (key && keys336[i].handle==key) return i;
    return REG336_HANDLES;
}

static unsigned key_resolve336(REDE_HKEY key,uint32_t required,rede_registry336 *r)
{
    if (key==HKEY_CURRENT_USER || key==HKEY_LOCAL_MACHINE) {
        r->key=(uint32_t)key;
        return REG336_OK;
    }
    unsigned slot=key_slot336(key);
    if (slot==REG336_HANDLES) return REG336_INVALID_HANDLE;
    if ((keys336[slot].access&required)!=required) return REG336_ACCESS_DENIED;
    r->key=keys336[slot].key;
    return REG336_OK;
}

#ifdef REDE_REGISTRY_TEST336
extern unsigned registry_test_call336(rede_registry336 *);
#endif
static unsigned registry_call336(rede_registry336 *r)
{
    r->version=REDE_REGISTRY_ABI336;
#ifdef REDE_REGISTRY_TEST336
    return registry_test_call336(r);
#elif defined(__i386__) || defined(_M_IX86)
    uint32_t result=REDE_REGISTRY336;
    __asm__ volatile("int $0x80" : "+a"(result) : "b"((uint32_t)(uintptr_t)r), "c"(0u) : "cc","memory");
    return result==REDE54_ERR?REG336_INVALID_PARAMETER:result;
#else
    return REG336_INVALID_PARAMETER;
#endif
}

static REDE_LSTATUS open336(REDE_HKEY key,const char *subkey,uint32_t access,unsigned operation,
                           REDE_HKEY *result,uint32_t *disposition)
{
    rede_registry336 r={0};
    if (!result || access&~REG336_ACCESS_MASK || (access&0x0300u)==0x0300u ||
        !name_copy336(r.path,sizeof r.path,subkey)) return REG336_INVALID_PARAMETER;
    unsigned status=key_resolve336(key,0,&r);
    if (status) return status;
    unsigned slot=0;
    while (slot<REG336_HANDLES && keys336[slot].handle) ++slot;
    if (slot==REG336_HANDLES || sequence336==0x7fffffffu) return REG336_NO_MEMORY;
    r.operation=operation;
    r.access=access&REG336_RIGHTS;
    status=registry_call336(&r);
    if (status) return status;
    keys336[slot].handle=++sequence336;
    keys336[slot].key=r.key;
    keys336[slot].access=r.access;
    *result=keys336[slot].handle;
    if (disposition) *disposition=r.disposition;
    return REG336_OK;
}

REDE_LSTATUS K32_STDCALL218 RegOpenKeyExA(REDE_HKEY key,const char *subkey,uint32_t options,
                                        uint32_t access,REDE_HKEY *result)
{
    if (options) return REG336_INVALID_PARAMETER;
    return open336(key,subkey,access,REG336_OPEN,result,0);
}

REDE_LSTATUS K32_STDCALL218 RegCreateKeyExA(REDE_HKEY key,const char *subkey,uint32_t reserved,
                                          char *class_name,uint32_t options,uint32_t access,
                                          const void *security,REDE_HKEY *result,uint32_t *disposition)
{
    if (reserved || options || security || (class_name && *class_name)) return REG336_INVALID_PARAMETER;
    return open336(key,subkey,access,REG336_CREATE,result,disposition);
}

REDE_LSTATUS K32_STDCALL218 RegQueryValueExA(REDE_HKEY key,const char *name,uint32_t *reserved,
                                           uint32_t *type,uint8_t *data,uint32_t *size)
{
    rede_registry336 r={0};
    if (reserved || (data && !size) || !name_copy336(r.name,sizeof r.name,name))
        return REG336_INVALID_PARAMETER;
    unsigned status=key_resolve336(key,KEY_QUERY_VALUE,&r);
    if (status) return status;
    r.operation=REG336_QUERY;
    status=registry_call336(&r);
    if (status) return status;
    uint32_t capacity=data?*size:0;
    if (size) *size=r.size;
    if (type) *type=r.type;
    if (data) {
        if (capacity<r.size) return REG336_MORE_DATA;
        for (unsigned i=0;i<r.size;++i) data[i]=r.data[i];
    }
    return REG336_OK;
}

REDE_LSTATUS K32_STDCALL218 RegSetValueExA(REDE_HKEY key,const char *name,uint32_t reserved,
                                         uint32_t type,const uint8_t *data,uint32_t size)
{
    rede_registry336 r={0};
    if (reserved || size>sizeof r.data || (size && !data) ||
        !name_copy336(r.name,sizeof r.name,name)) return REG336_INVALID_PARAMETER;
    unsigned status=key_resolve336(key,KEY_SET_VALUE,&r);
    if (status) return status;
    r.operation=REG336_SET;
    r.type=type;
    r.size=size;
    for (unsigned i=0;i<size;++i) r.data[i]=data[i];
    return registry_call336(&r);
}

REDE_LSTATUS K32_STDCALL218 RegCloseKey(REDE_HKEY key)
{
    if (key==HKEY_CURRENT_USER || key==HKEY_LOCAL_MACHINE) return REG336_OK;
    unsigned slot=key_slot336(key);
    if (slot==REG336_HANDLES) return REG336_INVALID_HANDLE;
    keys336[slot].handle=0;
    return REG336_OK;
}
