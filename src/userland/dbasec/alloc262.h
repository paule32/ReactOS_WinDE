#ifndef REDE_ALLOC262_H
#define REDE_ALLOC262_H
/* The GUI interpreter is a freestanding process. Host fixtures use libc. */
#ifdef _WIN32
#include "../shell32/heap.h"
static inline void *allocate262(unsigned n)
{
    return HeapAlloc(GetProcessHeap(), 0, n);
}
static inline void release262(void *p)
{
    if (p) HeapFree(GetProcessHeap(), 0, p);
}
#else
#include <stdlib.h>
static inline void *allocate262(unsigned n) { return malloc(n); }
static inline void release262(void *p) { free(p); }
#endif
#endif
