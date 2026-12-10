#ifndef REDE_HEAP_H
#define REDE_HEAP_H
#include "abi.h"
/* Private 32-bit Win32-shaped subset (cdecl, not a Win32 binary ABI). */
#define REDE_VM_ALLOC 0x0149u
#define REDE_VM_FREE  0x014au
#define REDE_CLIP_SIZE 0x014bu
#define REDE_CLIP_SET 0x014cu
#define REDE_CLIP_GET 0x014du
#define REDE_FOLDER_CLIP_SIZE 0x0150u
#define REDE_FOLDER_CLIP_SET 0x0151u
#define REDE_FOLDER_CLIP_GET 0x0152u
K32_API uint32_t RedeFolderClipboardSize(void);
K32_API int RedeFolderClipboardSet(const void *, uint32_t);
K32_API int RedeFolderClipboardGet(void *, uint32_t);
#define MEM_COMMIT 0x1000u
#define MEM_RESERVE 0x2000u
#define MEM_RELEASE 0x8000u
#define PAGE_READWRITE 4u
#define HEAP_ZERO_MEMORY 8u
K32_API void *VirtualAlloc(void *, uint32_t, uint32_t, uint32_t);
K32_API int VirtualFree(void *, uint32_t, uint32_t);
K32_API void *GetProcessHeap(void);
K32_API void *HeapAlloc(void *, uint32_t, uint32_t);
K32_API void *HeapReAlloc(void *, uint32_t, void *, uint32_t);
K32_API int HeapFree(void *, uint32_t, void *);
K32_API uint32_t RedeClipboardSize(void);
K32_API int RedeClipboardSet(const void *, uint32_t);
K32_API int RedeClipboardGet(void *, uint32_t);
#endif
