#ifndef REDE_SERVICE49_H
#define REDE_SERVICE49_H
#include "module.h"
#include "ipc.h"
#include "pe_loader.h"
#include "context.h"
/* Private ABI, not NT service numbers. All calls serialized. */
enum
{
    UL49_EXIT = 0x100,
    UL49_PID,
    UL49_READ,
    UL49_WRITE,
    UL49_LOAD,
    UL49_FREE,
    UL49_EXPORT,
    UL49_GET,
    UL49_POST,
    UL49_RECV,
    UL49_RETURN,
    UL49_WINDOW,
    UL49_MOVE,
    UL218_GET_LAST_ERROR,
    UL218_SET_LAST_ERROR
};
typedef struct
{
    ul_platform43 *platform;
    ul_processes *processes;
    ul_dynamic47 *modules;
    fat32 *fs;
    ul_ui48 *ui;
    ul_loader50 *loader;
    ul32 pid, exit_requested, exit_code;
    ul32 (*extension)(void *, ul_platform43 *, ul32, ul32, ul32, ul32);
    void *extension_ctx;
} ul_service49;
/* EAX service, EBX/ECX/EDX/ESI/EDI arguments; EAX result, UINT_MAX error.
 * File path is a NUL-terminated packed FAT path. DLL name is NAME.DLL;
 * directory fixed by loader; LOAD other arguments reserved zero. */
ul32 ul_dispatch49(ul_service49 *, ul32, ul32, ul32, ul32, ul32, ul32);
typedef struct
{
    ul_context46 *cpu;
    ul_service49 *service;
    ul32 call_mode, completion;
} ul_gate49;
int ul_trap_dispatch49(void *, ul_trap46 *);
#endif
