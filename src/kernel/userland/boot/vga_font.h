/* Install just the additional glyphs needed by SHELL32's UTF-8 editors.
 * VGA plane 2, no BIOS or user-mode port access; preserve both active font
 * banks and all registers touched. Restore the original glyphs at shell exit.
 * The normal ASCII, German CP437 and desktop/frame glyph slots are unchanged. */
#include "glyphbits.h"
#define GLYPHS59 (sizeof(glyphbits59)/sizeof(glyphbits59[0]))
typedef struct
{
    ul32 base[2];
    ul8 saved[2][GLYPHS59][16];
    unsigned count;
} font59_state;
typedef struct
{
    ul8 si, gi, s2, s4, g1, g3, g4, g5, g6, g8;
} font59_regs;
static ul8 font59_get(ul16 port, ul8 index)
{
    out8(port, index);
    return in8(port + 1);
}
static void font59_put(ul16 port, ul8 index, ul8 value)
{
    out8(port, index);
    out8(port + 1, value);
}
static ul32 font59_base(unsigned bank)
{
    return (bank & 3u) * 0x4000u + ((bank & 4u) ? 0x2000u : 0);
}
#ifndef REDE_FONT59_HOST
static ul32 font59_irq_save(void)
{
    ul32 flags;
    __asm__ volatile("pushfl; popl %0; cli" : "=r"(flags)::"memory");
    return flags;
}
static void font59_irq_restore(ul32 flags)
{
    __asm__ volatile("pushl %0; popfl" ::"r"(flags) : "memory", "cc");
}
static inline ul8 font59_read(ul32 off)
{
    return ((volatile ul8 *)0xa0000u)[off];
}
static inline void font59_write(ul32 off, ul8 value)
{
    ((volatile ul8 *)0xa0000u)[off] = value;
}
#endif
static void font59_enter(font59_regs *r)
{
    r->si = in8(0x3c4);
    r->gi = in8(0x3ce);
    r->s2 = font59_get(0x3c4, 2);
    r->s4 = font59_get(0x3c4, 4);
    r->g1 = font59_get(0x3ce, 1);
    r->g3 = font59_get(0x3ce, 3);
    r->g4 = font59_get(0x3ce, 4);
    r->g5 = font59_get(0x3ce, 5);
    r->g6 = font59_get(0x3ce, 6);
    r->g8 = font59_get(0x3ce, 8);
    font59_put(0x3c4, 2, 4);
    font59_put(0x3c4, 4, (ul8)((r->s4 | 6) & ~8));
    font59_put(0x3ce, 1, 0);
    font59_put(0x3ce, 3, 0);
    font59_put(0x3ce, 4, 2);
    font59_put(0x3ce, 5, 0);
    font59_put(0x3ce, 6, 4);
    font59_put(0x3ce, 8, 255);
    __asm__ volatile("" ::: "memory");
}
static void font59_leave(const font59_regs *r)
{
    __asm__ volatile("" ::: "memory");
    font59_put(0x3ce, 8, r->g8);
    font59_put(0x3ce, 6, r->g6);
    font59_put(0x3ce, 5, r->g5);
    font59_put(0x3ce, 4, r->g4);
    font59_put(0x3ce, 3, r->g3);
    font59_put(0x3ce, 1, r->g1);
    font59_put(0x3c4, 4, r->s4);
    font59_put(0x3c4, 2, r->s2);
    out8(0x3c4, r->si);
    out8(0x3ce, r->gi);
}
static void font59_original(font59_state *s)
{
    for (unsigned b = 0; b < s->count; b++)
        for (unsigned i = 0; i < GLYPHS59; i++)
        {
            ul32 off = s->base[b] + (ul32)glyphbits59[i].slot * 32u;
            for (unsigned j = 0; j < 16; j++)
                font59_write(off + j, s->saved[b][i][j]);
        }
}
static int font59_apply(font59_state *s)
{
    if (s->count)
        return 1;
    ul32 irq = font59_irq_save();
    ul8 ci = in8(0x3d4), si = in8(0x3c4), gi = in8(0x3ce);
    ul8 height = (font59_get(0x3d4, 9) & 31) + 1, map = font59_get(0x3c4, 3),
        gc6 = font59_get(0x3ce, 6);
    out8(0x3d4, ci);
    out8(0x3c4, si);
    out8(0x3ce, gi);
    /* The native shell runs in VGA colour 80x25 mode. Other modes fall back
  * to escaped Unicode text, rather than changing an unrelated font. */
    if (height != 16 || (map & 0xc0) || (gc6 & 13) != 12)
    {
        font59_irq_restore(irq);
        return 0;
    }
    s->base[0] = font59_base(((map >> 2) & 3) | ((map >> 3) & 4));
    s->base[1] = font59_base((map & 3) | ((map >> 2) & 4));
    s->count = s->base[0] == s->base[1] ? 1u : 2u;
    font59_regs r;
    font59_enter(&r);
    for (unsigned b = 0; b < s->count; b++)
        for (unsigned i = 0; i < GLYPHS59; i++)
        {
            ul32 off = s->base[b] + (ul32)glyphbits59[i].slot * 32u;
            for (unsigned j = 0; j < 16; j++)
            {
                s->saved[b][i][j] = font59_read(off + j);
                font59_write(off + j, glyphbits59[i].bits[j]);
            }
        }
    /* A failed VGA write must not cause the shell to use the private glyph map. */
    int ok = 1;
    for (unsigned b = 0; b < s->count; b++)
        for (unsigned i = 0; i < GLYPHS59; i++)
        {
            ul32 off = s->base[b] + (ul32)glyphbits59[i].slot * 32u;
            for (unsigned j = 0; j < 16; j++)
                if (font59_read(off + j) != glyphbits59[i].bits[j])
                    ok = 0;
        }
    if (!ok)
    {
        font59_original(s);
        s->count = 0;
    }
    font59_leave(&r);
    font59_irq_restore(irq);
    return ok;
}
static void font59_restore(font59_state *s)
{
    if (!s->count)
        return;
    ul32 irq = font59_irq_save();
    font59_regs r;
    font59_enter(&r);
    font59_original(s);
    font59_leave(&r);
    s->count = 0;
    font59_irq_restore(irq);
}
