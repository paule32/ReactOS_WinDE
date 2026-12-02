#ifndef REDE_PLATFORM43_H
#define REDE_PLATFORM43_H
#include "dll42.h"
#include "../../native/native.h"
/* Physical allocator callbacks return identity-accessible, exclusively owned
 * 4 KiB pages. The kernel directory must remain stable for the lifetime of
 * the backend. No CR3 switch is performed here. Destroy only inactive spaces. */
typedef struct {void *ctx; ul32 *kernel_dir; ul32 (*page_alloc)(void*); void (*page_free)(void*,ul32); void *(*phys)(void*,ul32); void *(*alloc)(void*,ul32); void (*release)(void*,void*);} ul_platform43;
/* Validate user pages before copying system-call buffers; no CPU switch. */
int ul_user_range(ul_platform43*,ul32,ul32,ul32,int);
int ul_platform_backend(ul_platform43*,ul_backend*);
/* FAT paths use the existing packed uppercase 8.3 representation. */
int ul_fat_image(fat32*,const char*,const ul_backend*,ul8**,ul32*);
ul_process *ul_fat_spawn(ul_processes*,fat32*,const char*,ul32);
#endif
