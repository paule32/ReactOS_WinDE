#ifndef REDE_PE40_H
#define REDE_PE40_H
typedef unsigned char ul8;
typedef unsigned short ul16;
typedef unsigned int ul32;
#define UL_MAX_IMAGE (32u*1024u*1024u)
#define UL_MAX_SECTIONS 96
#define UL_DLL 0x2000u
/* All buffers are caller-owned, disjoint, and accessible to the kernel. */
typedef struct
{
    /* raw: section file offset in the plain headers, size: initialized bytes. */
    ul32 va, span, raw, size, flags;
} ul_section;
typedef struct
{
    ul32 base, size, headers, entry, flags, count;
    ul32 dir[16][2];
    ul_section sec[UL_MAX_SECTIONS];
} ul_pe;
int ul_pe_parse(const ul8 *, ul32, ul_pe *);
int ul_pe_map(const ul8 *, ul32, const ul_pe *, ul8 *, ul32, ul32);
int ul_pe_range(const ul_pe *, ul32, ul32);
ul32 ul_get32(const ul8 *);
void ul_put32(ul8 *, ul32);
/* After a successful PE parse. Only the old CAB120 wrapper requires the
 * cooperative loader. The full PE formats are decoded by ul_pe_map and can be
 * used by the standalone loader, with its normal import-free policy. */
static inline int ul_pe_packed120(const ul_pe *p, const ul8 *f)
{
    ul32 h = ul_get32(f + 60), table = h + 24 + (ul32)f[h + 20] + ((ul32)f[h + 21] << 8);
    for (ul32 i = 0; i < p->count; i++)
    {
        const ul8 *s = f + table + i * 40;
        const char *n = ".packed";
        ul32 j;
        for (j = 0; j < 8; j++)
            if (s[j] != (ul8)n[j])
                break;
        if (j == 8)
            return 1;
    }
    return 0;
}
#endif
