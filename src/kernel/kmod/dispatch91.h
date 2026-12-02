#ifndef REDE_DISPATCH91_H
#define REDE_DISPATCH91_H
#include "broker91.h"
#include "subsystem_api91.h"
/* Single serialized boot supervisor. Clear before destroying the broker. */
void pe_dispatch91_set(kmod_broker91*);
const pe_service91 *pe_dispatch91_acquire(void);
void pe_dispatch91_release(void);
const fat_service91 *fat_dispatch91_acquire(void);
void fat_dispatch91_release(void);
#endif
