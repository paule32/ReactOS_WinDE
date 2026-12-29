#include "../shell32/abi.h"
#include "../shell32/pcm.h"
static uint32_t trap3(uint32_t n, uint32_t a, uint32_t b, uint32_t c)
{
#if defined(__i386__) || defined(_M_IX86)
    __asm__ volatile("int $0x80" : "+a"(n) : "b"(a), "c"(b), "d"(c) : "memory", "cc");
    return n;
#else
    (void)n;
    (void)a;
    (void)b;
    (void)c;
    return REDE54_ERR;
#endif
}
static uint32_t trap(uint32_t n,uint32_t a,uint32_t b)
{
    return trap3(n,a,b,0);
}

enum { K32_LOAD336=0x104u, K32_FREE336=0x105u, K32_EXPORT336=0x106u };

K32_WINAPI218 void *K32_STDCALL218 LoadLibraryA(const char *name)
{
    uint32_t base=trap(K32_LOAD336,(uint32_t)(uintptr_t)name,0);
    if (!base || base==REDE54_ERR) { SetLastError(126u); return 0; }
    return (void *)(uintptr_t)base;
}

K32_WINAPI218 REDE_FARPROC K32_STDCALL218 GetProcAddress(void *module,const char *name)
{
    uintptr_t symbol=(uintptr_t)name;
    uint32_t address=trap3(K32_EXPORT336,(uint32_t)(uintptr_t)module,
                           symbol>0xffffu?(uint32_t)symbol:0,
                           symbol<=0xffffu?(uint32_t)symbol:0);
    if (!address || address==REDE54_ERR) { SetLastError(127u); return 0; }
    return (REDE_FARPROC)(uintptr_t)address;
}

K32_WINAPI218 int K32_STDCALL218 FreeLibrary(void *module)
{
    if (!trap(K32_FREE336,(uint32_t)(uintptr_t)module,0)) return 1;
    SetLastError(6u);
    return 0;
}

/* Win32 names and stdcall ABI; error state belongs to the calling guest process. */
K32_WINAPI218 uint32_t K32_STDCALL218 GetLastError(void)
{
    return trap(REDE218_GET_LAST_ERROR, 0, 0);
}
K32_WINAPI218 void K32_STDCALL218 SetLastError(uint32_t error)
{
    (void)trap(REDE218_SET_LAST_ERROR, error, 0);
}
_Static_assert(sizeof(REDE_DOS21_REGS) == 32, "INT 21h register ABI");
K32_WINAPI218 int K32_STDCALL218 RedeDosInt21(REDE_DOS21_REGS *registers)
{
    if (!registers)
        return 0;
#if defined(__i386__) || defined(_M_IX86)
    /* Keep the buffer pointer on the stack so EBP can be passed as an
       ordinary register. Restore the caller's frame pointer before return. */
    __asm__ volatile(
        "pushl %[buffer]\n\t"
        "pushl %%ebp\n\t"
        "movl 4(%%esp), %%ebp\n\t"
        "movl 0(%%ebp), %%eax\n\t"
        "movl 4(%%ebp), %%ebx\n\t"
        "movl 8(%%ebp), %%ecx\n\t"
        "movl 12(%%ebp), %%edx\n\t"
        "movl 16(%%ebp), %%esi\n\t"
        "movl 20(%%ebp), %%edi\n\t"
        "movl 24(%%ebp), %%ebp\n\t"
        "int $0x21\n\t"
        "pushfl\n\t"
        "pushl %%ebp\n\t"
        "movl 12(%%esp), %%ebp\n\t"
        "movl %%eax, 0(%%ebp)\n\t"
        "movl %%ebx, 4(%%ebp)\n\t"
        "movl %%ecx, 8(%%ebp)\n\t"
        "movl %%edx, 12(%%ebp)\n\t"
        "movl %%esi, 16(%%ebp)\n\t"
        "movl %%edi, 20(%%ebp)\n\t"
        "popl %%eax\n\t"
        "movl %%eax, 24(%%ebp)\n\t"
        "popl %%eax\n\t"
        "movl %%eax, 28(%%ebp)\n\t"
        "popl %%ebp\n\t"
        "addl $4, %%esp"
        : : [buffer] "m"(registers)
        : "eax","ebx","ecx","edx","esi","edi","memory","cc");
#else
    registers->eax = 1;
    registers->flags = REDE_DOS21_CF;
#endif
    return (registers->flags & REDE_DOS21_CF) == 0;
}

K32_WINAPI218 int K32_STDCALL218 StartProcess(const char *path, uint32_t *exit_code)
{
    uint32_t result = REDE_DOS21_EXEC;
#if defined(__i386__) || defined(_M_IX86)
    uint32_t resident = 0;
    unsigned char carry;
    __asm__ volatile("int $0x21; setc %2"
                     : "+a"(result), "+b"(resident), "=qm"(carry)
                     : "d"(path) : "memory", "cc");
    if (!carry) {
        if (exit_code)
            *exit_code = result;
        return 1;
    }
#else
    (void)path;
    (void)exit_code;
    result = 1;
#endif
    SetLastError(result);
    return 0;
}

K32_WINAPI218 void K32_STDCALL218 ExitProcess(uint32_t code)
{
#if !defined(REDE_K32_GUI386) && (defined(__i386__) || defined(_M_IX86))
    uint32_t function = REDE_DOS21_EXIT32;
    __asm__ volatile("int $0x21" : "+a"(function) : "d"(code) : "memory", "cc");
#endif
    /* Compatibility with supervisors that only implement the INT 80h exit. */
    (void)trap(0x100u, code, 0);
#if defined(__i386__) || defined(_M_IX86)
    __asm__ volatile("ud2");
#endif
}
K32_API uint32_t RedePcmCall(rede_pcm187 *r)
{
    return trap(REDE_PCM187, (uint32_t)(uintptr_t)r, 0);
}
K32_API uint32_t RedeFsCall(rede_request54 *r)
{
    return trap(REDE54_FS, (uint32_t)(uintptr_t)r, 0);
}
K32_API uint32_t RedeReadFile(rede_request54 *r)
{
    if (!r)
        return REDE54_ERR;
    r->op = R54_READ;
    return RedeFsCall(r);
}
K32_API uint32_t RedeWriteFile(rede_request54 *r)
{
    if (!r || (r->op != R54_WRITE && r->op != R54_EXTEND))
        return REDE54_ERR;
    return RedeFsCall(r);
}
K32_API uint32_t RedePresent(const uint16_t *f, int caret)
{
    return trap(REDE54_PRESENT, (uint32_t)(uintptr_t)f, (uint32_t)caret);
}
K32_API uint32_t RedePollBreak263(void)
{
    return trap(REDE_BREAK263, 0, 0);
}
K32_API uint32_t RedeGetDate(void)
{
    return trap(REDE54_DATE, 0, 0);
}
K32_API uint32_t RedeBeep(void)
{
    return trap(REDE54_BEEP, 0, 0);
}

static uint32_t cd56(rede_cd56 *r, uint32_t op)
{
    if (!r)
        return REDE54_ERR;
    r->version = REDE54_ABI;
    r->op = op;
    return trap(REDE56_CD, (uint32_t)(uintptr_t)r, 0);
}
K32_API uint32_t RedeCdStat(rede_cd56 *r)
{
    return cd56(r, R56_STAT);
}
K32_API uint32_t RedeCdRead(rede_cd56 *r)
{
    return cd56(r, R56_READ);
}
K32_API uint32_t RedeCdNext(rede_cd56 *r)
{
    return cd56(r, R56_NEXT);
}

static void zero_request69(rede_request54 *r)
{
    volatile uint8_t *p = (volatile uint8_t *)r;
    for (unsigned i = 0; i < sizeof(*r); i++)
        p[i] = 0;
}
K32_API uint32_t RedeMountVolume(rede_request54 *r, char drive)
{
    if (!r || (drive != 'C' && (drive < 'E' || drive > 'Z')))
        return REDE54_ERR;
    zero_request69(r);
    r->version = REDE54_ABI;
    r->op = R54_MOUNT;
    if (drive != 'C')
    {
        r->path[0] = drive;
        r->path[1] = ':';
    }
    return RedeFsCall(r);
}
K32_API uint32_t RedeEjectVolume(rede_request54 *r, char drive)
{
    if (!r || drive < 'E' || drive > 'Z' || !(r->flags & REDE69_GENERATION_MASK))
        return REDE54_ERR;
    uint32_t cookie = r->flags & REDE69_GENERATION_MASK;
    zero_request69(r);
    r->version = REDE54_ABI;
    r->op = R54_USB_EJECT69;
    r->flags = cookie;
    r->path[0] = drive;
    r->path[1] = ':';
    return RedeFsCall(r);
}

#include "../shell32/net.h"
NET70_KAPI uint32_t RedeNetCall(rede_net70 *r)
{
    return trap(REDE_NET70, (uint32_t)(uintptr_t)r, 0);
}
#include "../shell32/app.h"
NET70_KAPI uint32_t RedeAppCall(rede_app70 *r)
{
    return trap(REDE_APP70, (uint32_t)(uintptr_t)r, 0);
}

#include "../shell32/gui.h"
K32_API uint32_t RedeGuiCall(rede_gui *r)
{
    return trap(REDE_GUI, (uint32_t)(uintptr_t)r, 0);
}

#include "../shell32/memory.h"
K32_API uint32_t RedeMemoryInfo(rede_memory *r)
{
    return trap(REDE_MEMORY, (uint32_t)(uintptr_t)r, 0);
}

#include "../shell32/heap.h"
K32_API void *VirtualAlloc(void *address, uint32_t size, uint32_t type, uint32_t protect)
{
    if (address || !size || type != (MEM_RESERVE | MEM_COMMIT) || protect != PAGE_READWRITE)
        return 0;
    uint32_t r = trap(REDE_VM_ALLOC, size, 0);
    return r == REDE54_ERR ? 0 : (void *)(uintptr_t)r;
}
K32_API int VirtualFree(void *address, uint32_t size, uint32_t type)
{
    return address && !size && type == MEM_RELEASE &&
           trap(REDE_VM_FREE, (uint32_t)(uintptr_t)address, 0) == 0;
}
#define HEAP_HANDLE ((void*)(uintptr_t)1)
#define HEAP_MAGIC 0x48454150u
/* One page-backed allocation per block. The header belongs to the calling
 * process; the kernel validates the base and owns the real extent. */
typedef struct
{
    uint32_t magic, size, reserved[2];
} heap_block;
K32_API void *GetProcessHeap(void)
{
    return HEAP_HANDLE;
}
K32_API void *HeapAlloc(void *h, uint32_t flags, uint32_t size)
{
    if (h != HEAP_HANDLE || (flags & ~HEAP_ZERO_MEMORY) || size > 0xffffffefu)
        return 0;
    heap_block *b = VirtualAlloc(0, size + sizeof(*b), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!b)
        return 0;
    b->magic = HEAP_MAGIC;
    b->size = size;
    return b + 1;
}
K32_API int HeapFree(void *h, uint32_t flags, void *ptr)
{
    if (h != HEAP_HANDLE || flags || !ptr)
        return 0;
    heap_block *b = (heap_block *)ptr - 1;
    return b->magic == HEAP_MAGIC && VirtualFree(b, 0, MEM_RELEASE);
}
K32_API void *HeapReAlloc(void *h, uint32_t flags, void *ptr, uint32_t size)
{
    if (!ptr)
        return HeapAlloc(h, flags, size);
    if (h != HEAP_HANDLE || (flags & ~HEAP_ZERO_MEMORY))
        return 0;
    heap_block *b = (heap_block *)ptr - 1;
    if (b->magic != HEAP_MAGIC)
        return 0;
    void *q = HeapAlloc(h, flags, size);
    if (!q)
        return 0;
    uint32_t n = b->size < size ? b->size : size;
    for (uint32_t i = 0; i < n; i++)
        ((uint8_t *)q)[i] = ((uint8_t *)ptr)[i];
    if (!HeapFree(h, 0, ptr))
    {
        HeapFree(h, 0, q);
        return 0;
    }
    return q;
}

K32_API uint32_t RedeClipboardSize(void)
{
    uint32_t r = trap(REDE_CLIP_SIZE, 0, 0);
    return r == REDE54_ERR ? 0 : r;
}
K32_API int RedeClipboardSet(const void *p, uint32_t n)
{
    return trap(REDE_CLIP_SET, (uint32_t)(uintptr_t)p, n) == 0;
}
K32_API int RedeClipboardGet(void *p, uint32_t n)
{
    return trap(REDE_CLIP_GET, (uint32_t)(uintptr_t)p, n) == 0;
}

#include "../shell32/swap.h"
K32_API uint32_t RedeSwapCall(rede_swap *r)
{
    return trap(REDE_SWAP, (uint32_t)(uintptr_t)r, 0);
}

#include "../wdm/wdm.h"
K32_API uint32_t RedeDesktopVersion(void)
{
    return trap(REDE_WDM153_VERSION, 0, 0);
}

K32_API uint32_t RedeFolderClipboardSize(void)
{
    uint32_t r=trap(REDE_FOLDER_CLIP_SIZE,0,0);
    return r==REDE54_ERR ? 0 : r;
}
K32_API int RedeFolderClipboardSet(const void *p, uint32_t n)
{ return trap(REDE_FOLDER_CLIP_SET,(uint32_t)(uintptr_t)p,n)==0; }
K32_API int RedeFolderClipboardGet(void *p, uint32_t n)
{ return trap(REDE_FOLDER_CLIP_GET,(uint32_t)(uintptr_t)p,n)==0; }
