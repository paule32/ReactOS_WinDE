#include "savefile362.h"
#include "../shell32/savefile362_wire.h"
#include "../shell32/abi.h"

int REDE_GDI_CALL RedeSaveFileA(REDE_HWND owner,const REDE_SAVEFILEA *options,
                              const void *data,uint32_t bytes)
{
    if (!IsWindow(owner) || !options || (!data && bytes) || bytes>REDE_SAVE_FILE_LIMIT) return 0;
    rede_savefile362 packet={*options,(uint32_t)(uintptr_t)data,bytes};
    rede_request54 r={.version=REDE54_ABI,.op=R54_SAVE_DIALOG362,.offset=SAVE362_START,
                      .length=sizeof packet,.buffer=(uint32_t)(uintptr_t)&packet};
    return RedeFsCall(&r)==0;
}

int REDE_GDI_CALL RedeSaveFileResult(REDE_HWND owner)
{
    if (!IsWindow(owner)) return REDE_SAVE_FAILED;
    rede_request54 r={.version=REDE54_ABI,.op=R54_SAVE_DIALOG362,.offset=SAVE362_RESULT};
    return RedeFsCall(&r)==0?(int)r.result:REDE_SAVE_FAILED;
}

int REDE_GDI_CALL RedeOpenFileA(REDE_HWND owner,const REDE_OPENFILEA *options)
{
    if (!IsWindow(owner) || !options) return 0;
    rede_request54 r={.version=REDE54_ABI,.op=R54_SAVE_DIALOG362,.offset=OPEN363_START,
                      .length=sizeof *options,.buffer=(uint32_t)(uintptr_t)options};
    return RedeFsCall(&r)==0;
}

int REDE_GDI_CALL RedeOpenFileResult(REDE_HWND owner,REDE_OPENFILE_RESULTA *selected)
{
    if (!IsWindow(owner) || !selected) return REDE_OPEN_FAILED;
    rede_request54 r={.version=REDE54_ABI,.op=R54_SAVE_DIALOG362,.offset=OPEN363_RESULT,
                      .length=sizeof *selected,.buffer=(uint32_t)(uintptr_t)selected};
    return RedeFsCall(&r)==0?(int)r.result:REDE_OPEN_FAILED;
}
