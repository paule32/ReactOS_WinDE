#ifndef REDE_BOOTINFO_H
#define REDE_BOOTINFO_H
#include <stdint.h>
/* Must match bootinfo.inc. Stage 30 Fix 9 appended BI_TARGET at byte 40. */
#define REDE_BI_MAGIC 0x32454452u
#define REDE_BI_LEGACY_SIZE 40u
#define REDE_BI_TARGET_SIZE 44u
static inline int rede_bootinfo_header_valid(const uint32_t *b)
{
    return b && b[0] == REDE_BI_MAGIC &&
           (b[1] == REDE_BI_LEGACY_SIZE || b[1] == REDE_BI_TARGET_SIZE);
}
#endif
