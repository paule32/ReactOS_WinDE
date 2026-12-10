#ifndef REDE_MODULE47_H
#define REDE_MODULE47_H
#include "file_service.h"
/* One registry per process, for dynamically mapped DLLs. Serialized calls;
 * process address space must be inactive, and caller must ensure no thread
 * is executing or retaining pointers into a DLL before unload. */
typedef struct
{
    ul_modules modules;
    ul_processes *processes;
    ul_platform43 *platform;
    ul32 pid, space;
    ul32 explicit_refs[UL_MODULE_LIMIT];
} ul_dynamic47;
int ul_dynamic_init47(ul_dynamic47 *, ul_processes *, ul_platform43 *, ul32);
ul32 ul_load47(ul_dynamic47 *, fat32 *, const char *, const char *, ul32);
ul32 ul_get47(ul_dynamic47 *, const char *);
int ul_export47(ul_dynamic47 *, ul32, const char *, ul32, ul32 *);
int ul_free47(ul_dynamic47 *, ul32);
void ul_dynamic_destroy47(ul_dynamic47 *);
#endif
