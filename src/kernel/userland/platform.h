#ifndef REDE_PLATFORM43_H
#define REDE_PLATFORM43_H
#include "dll.h"
#include "../../native/native.h"
/* Physical allocator callbacks return identity-accessible, exclusively owned
 * 4 KiB pages. The kernel directory must remain stable for the lifetime of
 * the backend. No CR3 switch is performed here. Destroy only inactive spaces. */
typedef struct
{
    void *ctx;
    ul32 *kernel_dir;
    ul32 (*page_alloc)(void *);
    void (*page_free)(void *, ul32);
    void *(*phys)(void *, ul32);
    void *(*alloc)(void *, ul32);
    void (*release)(void *, void *);
} ul_platform43;
/* Validate user pages before copying system-call buffers; no CPU switch. */
int ul_user_range(ul_platform43 *, ul32, ul32, ul32, int);
int ul_platform_backend(ul_platform43 *, ul_backend *);
/* FAT paths use the existing packed uppercase 8.3 representation. */
int ul_fat_image(fat32 *, const char *, const ul_backend *, ul8 **, ul32 *);
ul_process *ul_fat_spawn(ul_processes *, fat32 *, const char *, ul32);
/* Dedicated private heap range; x86 software PTE bits mark allocations. */
#define UL_VM_LOW 0x68000000u
#define UL_VM_HIGH 0x7e000000u
ul32 ul_vm_alloc(ul_platform43 *, ul32, ul32);
int ul_vm_free(ul_platform43 *, ul32, ul32);
/* Swap only private, writable heap pages. All operations run on the kernel
 * directory, with every user context suspended. No shared/code/stack pages. */
typedef struct
{
    ul_platform43 *platform;
    ul_processes *processes;
    void *ctx;
    int (*read)(void *, ul32, void *);
    int (*write)(void *, ul32, const void *);
    ul8 *bitmap;
    ul32 slots, used, page_in, page_out, io_errors, cursor;
    const ul32 *free_pages;
    int busy;
} ul_swap144;
int ul_swap_bind144(ul_swap144 *);
int ul_swap_unbind144(ul_swap144 *);
int ul_swap_pagein144(ul_platform43 *, ul32, ul32);
int ul_swap_resident144(ul_platform43 *, ul32, ul32);
/* This name is reserved in the C: root, even before activation. */
static inline int ul_swap_path144(const char *p)
{
    const char *q = "PAGEFILESYS";
    if (!p)
        return 0;
    while (*q)
    {
        if (*p++ != *q++)
            return 0;
    }
    return !*p;
}
#endif
