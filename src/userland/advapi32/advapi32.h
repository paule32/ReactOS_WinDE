#ifndef REDE_ADVAPI32_H
#define REDE_ADVAPI32_H

#include "../shell32/abi.h"

#if defined(_WIN32) && !defined(REDE_ADVAPI32_BUILD)
#define ADV336_API __declspec(dllimport)
#else
#define ADV336_API
#endif

typedef uintptr_t REDE_HKEY;
typedef int32_t REDE_LSTATUS;

#define HKEY_CURRENT_USER ((REDE_HKEY)0x80000001u)
#define HKEY_LOCAL_MACHINE ((REDE_HKEY)0x80000002u)
#define KEY_QUERY_VALUE 0x0001u
#define KEY_SET_VALUE 0x0002u
#define KEY_CREATE_SUB_KEY 0x0004u
#define KEY_READ 0x20019u
#define KEY_WRITE 0x20006u
#define KEY_ALL_ACCESS 0xf003fu
#define REG_SZ 1u
#define REG_BINARY 3u
#define REG_DWORD 4u
#define REG_MULTI_SZ 7u
#define REG_OPTION_NON_VOLATILE 0u
#define REG_CREATED_NEW_KEY 1u
#define REG_OPENED_EXISTING_KEY 2u

ADV336_API REDE_LSTATUS K32_STDCALL218 RegOpenKeyExA(REDE_HKEY,const char *,uint32_t,uint32_t,REDE_HKEY *);
ADV336_API REDE_LSTATUS K32_STDCALL218 RegCreateKeyExA(REDE_HKEY,const char *,uint32_t,char *,uint32_t,
                                                     uint32_t,const void *,REDE_HKEY *,uint32_t *);
ADV336_API REDE_LSTATUS K32_STDCALL218 RegQueryValueExA(REDE_HKEY,const char *,uint32_t *,uint32_t *,
                                                      uint8_t *,uint32_t *);
ADV336_API REDE_LSTATUS K32_STDCALL218 RegSetValueExA(REDE_HKEY,const char *,uint32_t,uint32_t,
                                                    const uint8_t *,uint32_t);
ADV336_API REDE_LSTATUS K32_STDCALL218 RegCloseKey(REDE_HKEY);

#endif
