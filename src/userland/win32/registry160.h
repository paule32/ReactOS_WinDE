#ifndef REDE_REGISTRY160_H
#define REDE_REGISTRY160_H
#include "panel159.h"
#define REG160_KEYS 32u
#define REG160_VALUES 32u
#define REG160_BYTES (32u*40u+32u*108u)
#define REG160_KIND 5u
/* A read-only copy of the live CM store, not a pointer to kernel memory. */
typedef struct
{
    uint32_t parent;
    char name[32];
    uint32_t reserved;
} reg160_key;
typedef struct
{
    uint32_t key, type, length;
    char name[32];
    unsigned char data[64];
} reg160_value;
typedef struct
{
    panel159_wire panel;
    reg160_key keys[REG160_KEYS];
    reg160_value values[REG160_VALUES];
} registry160_wire;
_Static_assert(sizeof(reg160_key) == 40, "CM key layout");
_Static_assert(sizeof(reg160_value) == 108, "CM value layout");
#endif
