#ifndef REDE_APP70_H
#define REDE_APP70_H
#include "net.h"
#define REDE_APP70 0x0146u
#define REDE_APP70_ABI 1u
#define APP70_IN 256u
#define APP70_OUT 512u
enum
{
    APP70_START = 1,
    APP70_STEP,
    APP70_INPUT,
    APP70_STOP,
    APP70_STATUS
};
enum
{
    APP70_RUNNING = 1,
    APP70_PROMPT,
    APP70_SECRET,
    APP70_DONE,
    APP70_FAILED,
    APP70_BACKGROUND
};
typedef struct
{
    uint32_t version, op, status, length;
    char program[16];
    char input[APP70_IN];
    char prompt[32];
    uint8_t output[APP70_OUT];
} rede_app70;
NET70_KAPI uint32_t RedeAppCall(rede_app70 *);
#endif
