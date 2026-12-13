#ifndef REDE_LOADER50_H
#define REDE_LOADER50_H
#include "shared.h"
#include "pack.h"
#define UL_DLL_ATTACH 1u
#define UL_DLL_DETACH 0u
#define UL_CALL_GATE50 (UL_STACK_TOP-UL_STACK_SIZE-8192u)
#define UL_DLL_STACK_SIZE 16384u
#define UL_DLL_STACK_TOP UL_CALL_GATE50
#define UL_DBASE_STACK_BASE201 0x7fc00000u
#define UL_DBASE_STACK_SIZE201 (2u*1024u*1024u)
#define UL_DBASE_STACK_TOP201 (UL_DBASE_STACK_BASE201+UL_DBASE_STACK_SIZE201)
/* Separate interpreter stack; the regular GUI request and DLL gate stay put. */
#define UL_IMAGE_LIMIT50 UL_DBASE_STACK_BASE201
#define UL_LOADER_PATH 256u
enum { UL_SPAWN_NONE229, UL_SPAWN_SLOTS229, UL_SPAWN_SOURCE229, UL_SPAWN_PE229,
       UL_SPAWN_MEMORY229, UL_SPAWN_IMPORT229, UL_SPAWN_MAPPING229 };
/* Callback must execute the PE entry in that process's ring-3 address
 * space, with stdcall DllMain(base,reason,0). Never call user code in ring 0.
 * Return 0 for an execution fault, otherwise store the returned BOOL.
 * Loader is serialized; callbacks must not reenter it. */
typedef int (*ul_dll_entry50)(void *, ul32, ul32, ul32, ul32, ul32 *);
typedef struct
{
    char name[13];
    ul32 base, size;
} ul_pending50;
/* Immutable boot-media or filesystem source. Allocates via backend. */
typedef int (*ul_image_source50)(void *, const char *, const ul_backend *, ul8 **, ul32 *);
typedef struct
{
    ul_modules modules;
    ul_processes *processes;
    ul_platform43 *platform;
    ul_shared50 *shared;
    fat32 *fs;
    ul_dll_entry50 invoke;
    void *opaque;
    ul32 pid, space, initialized, root_deps, busy, depth, suspended, resume_eip;
    ul_pack120 root_pack120, pack120[UL_MODULE_LIMIT];
    ul32 explicit_refs[UL_MODULE_LIMIT];
    ul_pending50 pending[UL_MODULE_LIMIT];
    char directory[UL_LOADER_PATH];
    ul_image_source50 source;
    void *source_ctx;
    ul32 spawn_error229;
} ul_loader50;
/* Loading/unloading requires an inactive address space, or a suspended
 * syscall frame on kernel CR3 (suspended set only by trusted dispatcher).
 * Directory is a packed FAT 8.3 path, empty for root. Dependencies use only
 * this explicit directory, never the current directory or arbitrary paths. */
int ul_loader_init50(ul_loader50 *, ul_processes *, ul_platform43 *, ul_shared50 *, fat32 *, ul32,
                     const char *, ul_dll_entry50, void *);
ul_process *ul_spawn_auto50(ul_loader50 *, ul_processes *, ul_platform43 *, ul_shared50 *, fat32 *,
                            const char *, ul32, const char *, ul_dll_entry50, void *);
ul_process *ul_spawn_source50(ul_loader50 *, ul_processes *, ul_platform43 *, ul_shared50 *,
                              fat32 *, const char *, ul32, const char *, ul_dll_entry50, void *,
                              ul_image_source50, void *);
ul32 ul_load_auto50(ul_loader50 *, const char *);
ul32 ul_get_auto50(ul_loader50 *, const char *);
int ul_export_auto50(ul_loader50 *, ul32, const char *, ul32, ul32 *);
int ul_free_auto50(ul_loader50 *, ul32);
/* Must run before process reap. Does not destroy the process itself. */
int ul_loader_destroy50(ul_loader50 *);
ul32 ul_loader_pack120(ul_loader50 *, ul32, ul32, ul32);
#endif
