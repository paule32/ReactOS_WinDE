#include "../src/userland/shell32/heap.h"
#include <string.h>

static unsigned length;
static char text[1024];

uint32_t RedeClipboardSize(void) { return length; }
int RedeClipboardSet(const void *src,uint32_t n)
{
    if (n>sizeof text) return 0;
    memcpy(text,src,n);
    length=n;
    return 1;
}
int RedeClipboardGet(void *dst,uint32_t n)
{
    if (n!=length) return 0;
    memcpy(dst,text,n);
    return 1;
}
