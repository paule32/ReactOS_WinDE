#ifndef REDE_MEMORY_H
#define REDE_MEMORY_H
#include "abi.h"
#define REDE_MEMORY 0x0148u
#define REDE_MEMORY_ABI 1u
#define REDE_MEMORY_PROCESSES 32u
typedef struct
{
    uint32_t pid, image_bytes, mapped_pages, shared_pages;
} rede_mem_process;
typedef struct
{
    uint32_t version, total_pages, free_pages, largest_run, shared_pages, shared_refs,
        process_count;
    rede_mem_process processes[REDE_MEMORY_PROCESSES];
} rede_memory;
K32_API uint32_t RedeMemoryInfo(rede_memory *);
#endif
