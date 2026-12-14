/* EDIT marks a bold letter with the otherwise invisible black-on-black
   attribute. Translate at presentation only. The document and clipboard
   retain the original case. Borrow only unused VGA character positions. */
static const char letters248[] = "DOWITHdowith";
enum
{
    GLYPHS248 = sizeof letters248 - 1
};
typedef struct
{
    ul8 slot[GLYPHS248], original[2][GLYPHS248][16];
    unsigned base[2], banks, height;
} bold248;
static inline int letter248(ul16 cell)
{
    if (cell > 127)
        return -1;
    for (int k = 0; k < GLYPHS248; k++)
        if (cell == (ul8)letters248[k])
            return k;
    return -1;
}
static inline void restore248(bold248 *s)
{
    if (!s->banks)
        return;
    ul32 irq = font59_irq_save();
    font59_regs r;
    font59_enter(&r);
    for (unsigned b = 0; b < s->banks; b++)
        for (int k = 0; k < GLYPHS248; k++)
            for (unsigned j = 0; j < s->height; j++)
                font59_write(s->base[b] + s->slot[k] * 32u + j, s->original[b][k][j]);
    font59_leave(&r);
    font59_irq_restore(irq);
    s->banks = 0;
}
static inline void prepare248(bold248 *s, const ul16 *f, unsigned cells)
{
    ul32 used = 1;
    int need = 0;
    for (unsigned i = 0; i < cells; i++)
    {
        unsigned ch = f[i] & 255u;
        if (ch < 32)
            used |= 1u << ch;
        if (letter248(f[i]) >= 0)
            need = 1;
    }
    if (!need)
    {
        restore248(s);
        return;
    }
    if (s->banks)
    {
        int conflict = 0;
        for (int k = 0; k < GLYPHS248; k++)
            if (used & (1u << s->slot[k]))
                conflict = 1;
        if (!conflict)
            return;
        restore248(s);
    }
    unsigned n = 0;
    for (unsigned c = 1; c < 32 && n < GLYPHS248; c++)
        if (!(used & (1u << c)))
            s->slot[n++] = c;
    if (n < GLYPHS248)
        return;
    ul32 irq = font59_irq_save();
    ul8 ci = in8(0x3d4), si = in8(0x3c4), gi = in8(0x3ce);
    unsigned map = font59_get(0x3c4, 3);
    s->height = (font59_get(0x3d4, 9) & 31) + 1;
    int ok =
        (s->height == 16 || s->height == 8) && !(map & 0xc0) && (font59_get(0x3ce, 6) & 13) == 12;
    out8(0x3d4, ci);
    out8(0x3c4, si);
    out8(0x3ce, gi);
    if (!ok)
    {
        font59_irq_restore(irq);
        return;
    }
    s->base[0] = font59_base(((map >> 2) & 3) | ((map >> 3) & 4));
    s->base[1] = font59_base((map & 3) | ((map >> 2) & 4));
    s->banks = s->base[0] == s->base[1] ? 1u : 2u;
    font59_regs r;
    font59_enter(&r);
    for (unsigned b = 0; b < s->banks; b++)
        for (int k = 0; k < GLYPHS248; k++)
            for (unsigned j = 0; j < s->height; j++)
            {
                unsigned dst = s->base[b] + s->slot[k] * 32u + j;
                ul8 a = font59_read(s->base[b] + (ul8)letters248[k] * 32u + j);
                s->original[b][k][j] = font59_read(dst);
                ul8 ink = (ul8)(a | (a >> 1));
                font59_write(dst, ink);
                if (font59_read(dst) != ink)
                    ok = 0;
            }
    font59_leave(&r);
    font59_irq_restore(irq);
    if (!ok)
        restore248(s);
}
static inline ul16 display_cell248(const bold248 *s, ul16 cell)
{
    int k = letter248(cell);
    return k < 0 ? cell : (ul16)(0x1f00u | (s->banks ? s->slot[k] : cell));
}
