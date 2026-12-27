/* Exercise the actual relocated loader instruction subset with guarded host RAM. */
#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include "native_layout.h"
#define CODE_BYTES (NATIVE_CODE_END-NATIVE_LOAD_BASE)
#define HIGH_BYTES (NATIVE_BSS_END-NATIVE_LOAD_BASE)
extern int relocate119(void), usable119(void);
extern unsigned native_sector119(unsigned);
uint16_t map_count;
uint32_t map_entries119[128][6];
static void region(unsigned i, uint32_t base, uint32_t size, uint32_t type, uint32_t flags)
{
    map_entries119[i][0] = base;
    map_entries119[i][1] = 0;
    map_entries119[i][2] = size;
    map_entries119[i][3] = 0;
    map_entries119[i][4] = type;
    map_entries119[i][5] = flags;
}
static void *fixed(unsigned address, unsigned size)
{
    void *p = mmap((void *)(uintptr_t)address, size, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    assert(p == (void *)(uintptr_t)address);
    return p;
}
int main(void)
{
    unsigned char *stage = fixed(NATIVE_STAGE_BASE, CODE_BYTES + 4096),
                  *dest = fixed(NATIVE_LOAD_BASE, HIGH_BYTES + 4096);
    uint32_t *meta = (uint32_t *)(stage + NATIVE_META_OFFSET);
    const unsigned size = 70000;
    for (unsigned i = 0; i < CODE_BYTES; i++)
        stage[i] = (unsigned char)(i * 13u + 5u);
    memcpy(stage, "RDN4\1\0\0\0", 8);
    meta[0] = NATIVE_META_MAGIC;
    meta[1] = size;
    meta[2] = NATIVE_BSS_BASE;
    meta[3] = NATIVE_BSS_BASE + 120000;
    memset(stage + CODE_BYTES, 0x5a, 4096);
    memset(dest, 0xa5, HIGH_BYTES + 4096);
    unsigned char expected[70000];
    memcpy(expected, stage, size);
    meta[0] = 0;
    assert(relocate119() == 1);
    assert(dest[0] == 0xa5 && stage[0] == 'R');
    meta[0] = NATIVE_META_MAGIC;
    meta[1] = CODE_BYTES + 1;
    assert(relocate119() == 1);
    assert(dest[0] == 0xa5);
    meta[1] = size;
    meta[3] = NATIVE_BSS_END + 1;
    assert(relocate119() == 1);
    assert(dest[0] == 0xa5);
    meta[3] = NATIVE_BSS_BASE + 120000;
    assert(relocate119() == 0);
    assert(!memcmp(dest, expected, size));
    for (unsigned i = size; i < HIGH_BYTES; i++)
        assert(dest[i] == 0);
    for (unsigned i = 0; i < CODE_BYTES; i++)
        assert(stage[i] == 0);
    for (unsigned i = 0; i < 4096; i++)
        assert(stage[CODE_BYTES + i] == 0x5a && dest[HIGH_BYTES + i] == 0xa5);
    for (unsigned i = 0; i < NATIVE_SECTORS; i++)
        assert(native_sector119(NATIVE_DISK_LBA119 + i) == NATIVE_STAGE_BASE + i * 512);
    map_count = 0;
    assert(usable119() == 1);
    map_count = 1;
    region(0, 0x100000, NATIVE_BSS_END - 0x100000, 1, 1);
    assert(usable119() == 0);
    region(0, 0x100000, NATIVE_BSS_END - 0x100000 - 4096, 1, 1);
    assert(usable119() == 1);
    region(0, 0x100000, NATIVE_BSS_END - 0x100000, 1, 1);
    map_count = 2;
    region(1, NATIVE_LOAD_BASE, 4096, 2, 1);
    assert(usable119() == 1);
    region(1, NATIVE_LOAD_BASE, 4096, 2, 0);
    assert(usable119() == 0);
    region(1, NATIVE_BSS_END, 4096, 2, 1);
    assert(usable119() == 0);
    map_count = 129;
    assert(usable119() == 1);
    return 0;
}
