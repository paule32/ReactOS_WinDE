/* Each MDI child owns its own index, bytes and syntax attributes. Keep
   allocation failures non-destructive, even when Undo restores deleted text. */
#ifdef _WIN32
#include "../shell32/heap.h"
#include <stddef.h>
void *memmove(void *, const void *, size_t);
static void *resize261(void *p, unsigned bytes)
{
    return HeapReAlloc(GetProcessHeap(), 0, p, bytes);
}
static void free261(void *p)
{
    if (p)
        HeapFree(GetProcessHeap(), 0, p);
}
#else
#include <stdlib.h>
#include <string.h>
#define resize261 realloc
#define free261 free
#endif
/* Arithmetic guard above the entire 32-bit process heap, including space for
   a 32-bit line offset per byte. Actual limits are the available VM and FAT. */
enum
{
    MAX_OFFSET261 = 0x1ffffff0
};
static int grow261(void **buffer, int *capacity, int required, int stride)
{
    if (required <= *capacity)
        return 1;
    int extra = required > 262144 ? 65536 : required / 4;
    int count = max(4096 / stride, required + extra);
    void *p = resize261(*buffer, (unsigned)count * stride);
    if (!p)
    {
        status("Not enough memory. Close other documents and retry.");
        return 0;
    }
    *buffer = p;
    *capacity = count;
    return 1;
}
static int reserve247(int i)
{
    Document247 *p = resize261(0, sizeof *p);
    if (!p)
        return 0;
    *p = (Document247){0};
    docs247[i] = p;
    return 1;
}
static void release247(int i)
{
    Document247 *d = docs247[i];
    if (!d)
        return;
    clear_includes266(&d->editor.sources);
#if APP160_ROLE == 17
    free_form293(d->editor.design);
#else
    free261(d->editor.design);
#endif
    free261(d->editor.data);
    free261(d->editor.before);
    free261(d->editor.attrs);
    free261(d->editor.starts);
    free261(d->history.bytes);
    free261(d);
    docs247[i] = 0;
}
static int space261(Editor246 *e, int n)
{
    if (n < 0 || n > MAX_OFFSET261)
    {
        status("File exceeds the 32-bit editor address space.");
        return 0;
    }
    return grow261((void **)&e->data, &e->capacity, n + 1, 1) &&
           (e->cat >= 2 || grow261((void **)&e->attrs, &e->styles, n + 1, 1));
}
static int lines261(Editor246 *e, int count)
{
    return grow261((void **)&e->starts, &e->lineCapacity, count + 1, sizeof(int));
}
static int snapshot261(Editor246 *e)
{
    return grow261((void **)&e->before, &e->snapshot, e->n + 1, 1);
}
static int breaks261(const unsigned char *p, int n)
{
    int lines = 0;
    for (int i = 0; i < n; i++)
        if (p[i] == 13 || (p[i] == 10 && (!i || p[i - 1] != 13)))
            lines++;
    return lines;
}
