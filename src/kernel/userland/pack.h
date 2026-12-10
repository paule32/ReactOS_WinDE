#ifndef REDE_PACK120_H
#define REDE_PACK120_H
#include "platform.h"
#include "../../common/cabinet.h"
typedef struct
{
    ul32 base, meta, code, bytes, scratch, state;
} ul_pack120;
/* On ordinary PE images state is zero. Reserved packing sections must all be
 * present and structurally valid, otherwise the automatic loader rejects. */
int ul_pack_info120(const ul_pe *, const ul8 *, ul32, ul_pack120 *);
ul32 ul_pack_gate120(ul_platform43 *, ul32, ul_pack120 *, ul32, ul32, ul32);
#endif
