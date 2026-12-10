#ifndef REDE_SWAP_H
#define REDE_SWAP_H
#include "abi.h"
#define REDE_SWAP 0x014eu
#define REDE_SWAP_ABI 1u
enum
{
    SWAP_STATUS = 1,
    SWAP_ENABLE,
    SWAP_DISABLE
};
typedef struct
{
    uint32_t version, op, active, slots, used, page_in, page_out, io_errors;
} rede_swap;
K32_API uint32_t RedeSwapCall(rede_swap *);
#endif
