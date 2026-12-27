#ifndef REDE_SAVEFILE362_H
#define REDE_SAVEFILE362_H

#include "window357.h"

enum {
    REDE_SAVE_WAITING=0, REDE_SAVE_WRITTEN=1, REDE_SAVE_CANCELLED=2, REDE_SAVE_FAILED=3,
    REDE_SAVEFILE_EVENT=0x53415646u, REDE_SAVE_FILE_LIMIT=8*1024*1024
};

typedef struct {
    char caption[48], filename[32], extension[4]; /* ASCII; extension without dot, "" for any. */
} REDE_SAVEFILEA;

/* Start an owned desktop dialog and copy the document bytes. The event-driven
 * host delivers MDI_WHEEL with b==REDE_SAVEFILE_EVENT when the dialog finishes.
 * Take the result once with RedeSaveFileResult. */
REDE_CONTROLS_API int REDE_GDI_CALL RedeSaveFileA(REDE_HWND,const REDE_SAVEFILEA *,const void *,uint32_t);
REDE_CONTROLS_API int REDE_GDI_CALL RedeSaveFileResult(REDE_HWND);

enum {
    REDE_OPEN_WAITING=0, REDE_OPEN_SELECTED=1, REDE_OPEN_CANCELLED=2, REDE_OPEN_FAILED=3,
    REDE_FILE_PATH_CAPACITY=256, REDE_OPEN_FILTER_COUNT=4
};
#define REDE_FILE_DIALOG_EVENT REDE_SAVEFILE_EVENT

typedef struct {
    char caption[48], filename[64];
    char extensions[REDE_OPEN_FILTER_COUNT][4]; /* ASCII; no dots, all zero for any. */
} REDE_OPENFILEA;

typedef struct {
    char drive;
    uint32_t generation;
    char path[REDE_FILE_PATH_CAPACITY];
} REDE_OPENFILE_RESULTA;

/* Asynchronous owned Open File dialog. The owner takes the selected path once
 * after the host delivers REDE_FILE_DIALOG_EVENT. No file data is copied. */
REDE_CONTROLS_API int REDE_GDI_CALL RedeOpenFileA(REDE_HWND,const REDE_OPENFILEA *);
REDE_CONTROLS_API int REDE_GDI_CALL RedeOpenFileResult(REDE_HWND,REDE_OPENFILE_RESULTA *);

#endif
