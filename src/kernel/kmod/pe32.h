#ifndef RD_PE32_H
#define RD_PE32_H
#include <stdint.h>
#include <stddef.h>
enum pe_type
{
    PE_UNKNOWN,
    PE_EXE,
    PE_DLL,
    PE_SYS,
    PE_KMOD
};
struct pe_info
{
    uint32_t base, size, entry, headers, sections, count, reloc, reloc_size;
    enum pe_type type;
};
int pe_inspect(const void *, size_t, struct pe_info *);
int pe_map(const void *, size_t, void *, size_t, uint32_t);
#endif
