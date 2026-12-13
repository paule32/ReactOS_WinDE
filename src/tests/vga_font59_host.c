/* Register/VRAM mock for the exact kernel font-plane code; no real I/O. */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
typedef uint8_t ul8;
typedef uint16_t ul16;
typedef uint32_t ul32;
static ul8 seq[256], gc[256], crt[256], si, gi, ci, plane[65536], original[65536];
static unsigned irq_off;
static ul8 misc;
static ul32 bad_off = 0xffffffffu;
static ul8 in8(ul16 port)
{
    switch (port)
    {
    case 0x3cc:
        return misc;
    case 0x3c4:
        return si;
    case 0x3c5:
        return seq[si];
    case 0x3ce:
        return gi;
    case 0x3cf:
        return gc[gi];
    case 0x3d4:
        return ci;
    case 0x3d5:
        return crt[ci];
    default:
        assert(0);
        return 0;
    }
}
static void out8(ul16 port, ul8 value)
{
    assert(irq_off);
    switch (port)
    {
    case 0x3c2:
        misc = value;
        break;
    case 0x3c4:
        si = value;
        break;
    case 0x3c5:
        seq[si] = value;
        break;
    case 0x3ce:
        gi = value;
        break;
    case 0x3cf:
        gc[gi] = value;
        break;
    case 0x3d4:
        ci = value;
        break;
    case 0x3d5:
        if(ci>7 || !(crt[0x11]&0x80u))crt[ci] = value;
        break;
    default:
        assert(0);
    }
}
static ul32 font59_irq_save(void)
{
    assert(!irq_off);
    irq_off = 1;
    return 0x202;
}
static void font59_irq_restore(ul32 flags)
{
    assert(irq_off && flags == 0x202);
    irq_off = 0;
}
static void access_ok(ul32 off)
{
    assert(irq_off && off < sizeof plane && seq[2] == 4 && (seq[4] & 14) == 6 && gc[1] == 0 &&
           gc[3] == 0 && gc[4] == 2 && gc[5] == 0 && gc[6] == 4 && gc[8] == 255);
}
static ul8 font59_read(ul32 off)
{
    access_ok(off);
    return plane[off];
}
static void font59_write(ul32 off, ul8 v)
{
    access_ok(off);
    if (off != bad_off)
        plane[off] = v;
}
#define REDE_FONT59_HOST 1
#include "../kernel/userland/boot/vga_font.h"
static void reset(unsigned map, unsigned height)
{
    memset(seq, 0, sizeof seq);
    memset(gc, 0, sizeof gc);
    memset(crt, 0, sizeof crt);
    misc=0x67;
    seq[2] = 3;
    seq[3] = (ul8)map;
    seq[4] = 2;
    gc[1] = 5;
    gc[3] = 3;
    gc[4] = 0;
    gc[5] = 16;
    gc[6] = 14;
    gc[8] = 0xf0;
    crt[9] = (ul8)(height - 1);
    si = 9;
    gi = 7;
    ci = 5;
    for (unsigned i = 0; i < sizeof plane; i++)
        plane[i] = (ul8)(i * 11u + 37u);
    memcpy(original, plane, sizeof plane);
}
static void unchanged_regs(unsigned map, unsigned height)
{
    assert(!irq_off && si == 9 && gi == 7 && ci == 5 && seq[2] == 3 && seq[3] == map &&
           seq[4] == 2 && gc[1] == 5 && gc[3] == 3 && gc[4] == 0 && gc[5] == 16 && gc[6] == 14 &&
           gc[8] == 0xf0 && crt[9] == height - 1);
}
int main(void)
{
    const ul32 expected[] = {0, 0x4000, 0x8000, 0xc000, 0x2000, 0x6000, 0xa000, 0xe000};
    for (unsigned map = 0; map < 64; map++)
    {
        font59_state state = {0};
        reset(map, 16);
        assert(font59_apply(&state));
        unchanged_regs(map, 16);
        unsigned a = ((map >> 2) & 3) | ((map >> 3) & 4), b = (map & 3) | ((map >> 2) & 4);
        assert(state.base[0] == expected[a] && state.base[1] == expected[b] &&
               state.count == (a == b ? 1u : 2u));
        static ul8 want[65536];
        memcpy(want, original, sizeof want);
        for (unsigned i = 0; i < state.count; i++)
            for (unsigned j = 0; j < GLYPHS59; j++)
                memcpy(want + state.base[i] + glyphbits59[j].slot * 32u, glyphbits59[j].bits, 16);
        assert(!memcmp(want, plane, sizeof plane));
        assert(font59_apply(&state));
        font59_restore(&state);
        assert(!state.count && !memcmp(original, plane, sizeof plane));
        unchanged_regs(map, 16);
    }
    font59_state state = {0};
    reset(0, 14);
    assert(!font59_apply(&state) && !state.count && !memcmp(original, plane, sizeof plane));
    unchanged_regs(0, 14);
    reset(0, 16);
    bad_off = glyphbits59[0].slot * 32u;
    assert(plane[bad_off] != glyphbits59[0].bits[0]);
    assert(!font59_apply(&state) && !state.count && !memcmp(original, plane, sizeof plane));
    unchanged_regs(0, 16);
    puts(
        "VGA Fix59: 64 bank selections, register restore, glyph readback failure and non-16px fallback OK (mock)");
    return 0;
}
