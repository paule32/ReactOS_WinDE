#ifndef REDE_HOSTED_FILE_DIALOG364_H
#define REDE_HOSTED_FILE_DIALOG364_H
#include "../shell32/savefile362_wire.h"
#include "../shell32/abi.h"

/* For desktop-hosted applications that do not use a USER32 client HWND.
 * The broker binds every operation to the calling process and its desktop slot. */
static inline int file_dialog364(unsigned command,const void *packet,unsigned size)
{
    rede_request54 r={.version=REDE54_ABI,.op=R54_SAVE_DIALOG362,.offset=command,
                      .length=size,.buffer=(uint32_t)(uintptr_t)packet};
    return RedeFsCall(&r)?-1:(int)r.result;
}
#endif
