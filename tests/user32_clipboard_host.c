#include "../src/userland/shell32/heap.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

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


/* Use a real generated strike when requested, otherwise model a missing ISO resource. */
uint32_t RedeCdRead(rede_cd56 *r)
{
    const char *path=getenv("REDE_TEST_UI_FONT");
    if (!path || strcmp(r->path,"D:/WIN32/FONTS/ui10.a8")) return REDE54_ERR;
    FILE *f=fopen(path,"rb");
    if (!f) return REDE54_ERR;
    uint32_t result=REDE54_ERR;
    if (!fseek(f,0,SEEK_END)) {
        long size=ftell(f);
        if (size>=0 && r->offset<=(unsigned long)size && !fseek(f,r->offset,SEEK_SET)) {
            r->size=(uint32_t)size;
            r->result=(uint32_t)fread((void *)(uintptr_t)r->buffer,1,r->length,f);
            if (!ferror(f)) result=0;
        }
    }
    fclose(f);
    return result;
}
