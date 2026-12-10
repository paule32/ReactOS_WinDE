#ifndef REDE_SYS47_H
#define REDE_SYS47_H
#include "process_runtime.h"
#define UL_IO_MAX 4096u
/* Kernel-owned context, bound to one process. Packed FAT path, not Win32 ABI. */
int ul_file47(ul_platform43 *, ul32, fat32 *, const char *, ul32, ul32, ul32, int, ul32 *);
#endif
