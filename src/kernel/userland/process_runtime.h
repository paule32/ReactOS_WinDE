#ifndef REDE_RUNTIME46_H
#define REDE_RUNTIME46_H
#include "platform.h"
/* Serialized execution bridge. enter must return on the original kernel CR3,
   including on faults; no process can be reaped while enter is active. */
typedef int (*ul_enter46)(void *, ul32, ul32, ul32, ul32 *);
int ul_run46(ul_processes *, ul_platform43 *, ul32, ul_enter46, void *);
int ul_copy46(ul_platform43 *, ul32, ul32, void *, ul32, int);
#endif
