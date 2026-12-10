/* Exercise the actual SHELL32 editor, not just a separate decoder. */
#define main dialog57_original_main
#include "dialog57_host.c"
#undef main
#include "../kernel/userland/boot/glyphbits.h"
static void verify_charset(void)
{
    unsigned char bytes[4], cells[10], seen[256] = {0};
    for (unsigned cp = 0; cp <= 255; cp++)
    {
        int n = utf59_encode(cp, bytes), q = 0;
        assert(n == (cp < 128 ? 1 : 2));
        assert(utf59_decode(bytes, n, 0, &q) == (cp == 13 ? 10 : cp) && q == n);
        assert(utf59_prev(bytes, n, q) == 0);
        int width = utf59_cells(cp, 1, cells);
        if (cp == 10 || cp == 13)
        {
            assert(width == 0);
            continue;
        }
        if (cp < 32 || (cp >= 127 && cp <= 160) || cp == 173)
        {
            assert(width == 4 && cells[0] == '\\' && cells[1] == 'x');
            continue;
        }
        assert(width == 1 && !seen[cells[0]]);
        seen[cells[0]] = 1;
    }
    for (unsigned i = 0; i < 32; i++)
    {
        unsigned cp = utf59_key(128 + i);
        int n = utf59_encode(cp, bytes), q = 0;
        assert(utf59_decode(bytes, n, 0, &q) == (cp == 13 ? 10 : cp) && q == n);
        if (cp > 255)
        {
            assert(utf59_cells(cp, 1, cells) == 1 && !seen[cells[0]]);
            seen[cells[0]] = 1;
        }
    }
    assert(utf59_glyph(0xe4, 1) == 0x84 && utf59_glyph(0xdf, 1) == 0xe1);
    assert(utf59_glyph(0x20ac, 1) && !utf59_glyph(0x20ac, 0));
    assert(utf59_cells(0x20ac, 0, cells) == 6 && !memcmp(cells, "\\u20AC", 6));
    assert(utf59_cells(0x1f642, 1, cells) == 10 && !memcmp(cells, "\\U0001F642", 10));
    /* No newly assigned glyph may replace a shell frame/scrollbar glyph. */
    unsigned char slots[256] = {0};
    const unsigned char ui[] = {0,    24,   25,   26,   27,   176,  179,  191,  192,
                                196,  217,  218,  219,  220,  223,  255,  0x84, 0x94,
                                0x81, 0x8e, 0x99, 0x9a, 0xe1, 0x82, 0x8a, 0xf8};
    for (unsigned i = 0; i < sizeof ui; i++)
        slots[ui[i]] = 1;
    for (unsigned i = 32; i < 127; i++)
        slots[i] = 1;
    for (unsigned i = 0; i < sizeof(glyphbits59) / sizeof(glyphbits59[0]); i++)
    {
        unsigned g = glyphbits59[i].slot, any = 0;
        assert(!slots[g] && seen[g]);
        slots[g] = 1;
        for (unsigned j = 0; j < 16; j++)
        {
            any |= glyphbits59[i].bits[j];
            if (g >= 0xc0 && g <= 0xdf)
                assert(!(glyphbits59[i].bits[j] & 1));
        }
        assert(any);
    }
    for (unsigned i = 0; i < 96; i++)
        if (latin59[i] & 256)
            assert(slots[latin59[i] & 255]);
    for (unsigned i = 0; i < sizeof(extra59) / sizeof(extra59[0]); i++)
        if (extra59[i].glyph & 256)
            assert(slots[extra59[i].glyph & 255]);
}
static void verify_malformed(void)
{
    unsigned char d[] = {0xc0, 0xaf, 0xe0, 0x80, 0x80, 0xed, 0xa0, 0x80, 0xf4, 0x90, 0x80, 0x80,
                         0xff, 0xc3, 0xa4, 0xf0, 0x9f, 0x99, 0x82, '\r', '\n', 0xe2, 0x82};
    for (int p = 0; p < (int)sizeof d;)
    {
        int q;
        unsigned u = utf59_decode(d, sizeof d, p, &q);
        assert(q > p && q <= (int)sizeof d && utf59_prev(d, sizeof d, q) == p);
        if (p < 13 || p >= 21)
            assert(u == 0x110000u + d[p] && q == p + 1);
        p = q;
    }
    /* Deterministic random invalid/valid byte combinations: backwards movement
  * always returns to the preceding complete token. */
    unsigned rnd = 0x1234;
    for (unsigned j = 0; j < 2000; j++)
    {
        for (unsigned i = 0; i < sizeof d; i++)
        {
            rnd = rnd * 1664525u + 1013904223u;
            d[i] = (unsigned char)(rnd >> 24);
        }
        for (int p = 0; p < (int)sizeof d;)
        {
            int q = utf59_next(d, sizeof d, p);
            assert(q > p && q <= (int)sizeof d && utf59_prev(d, sizeof d, q) == p);
            p = q;
        }
    }
}
static void screen_has(int x, int y, const char *ascii)
{
    for (int i = 0; ascii[i]; i++)
        assert((s.frame[y * W + x + i] & 255) == (unsigned char)ascii[i]);
}
static void verify_editor(void)
{
    static const u8 sample[] = {'A',  0xc3, 0xa4, 0xe2, 0x82, 0xac, 0,    '\t', '\r',
                                '\n', 'B',  0xc3, 0x9f, 0xc2, 0x85, 0xff, 'Z'};
    text_fixture = sample;
    text_fixture_size = sizeof sample;
    textui_init();
    editor_custom59 = 1;
    of_show();
    of_switch(1);
    of.sel[0] = 0;
    of_pick(0);
    of.sel[1] = 0;
    of_pick(1);
    of_accept();
    assert(!of.open && ed->len == (int)sizeof sample && !memcmp(ed->doc, sample, sizeof sample));
    assert(!ed->show_eol);
    key(0x57, 0, 0);
    render();
    int x = ed->x + 1, y = ed->y + 1;
    assert((s.frame[y * W + x] & 255) == 'A' && (s.frame[y * W + x + 1] & 255) == 0x84 &&
           (s.frame[y * W + x + 2] & 255) == utf59_glyph(0x20ac, 1));
    screen_has(x + 3, y, "\\x00\\x09\\x0D\\x0A");
    screen_has(x + 2, y + 1, "\\x85\\xFFZ");
    assert((s.frame[(y + 1) * W + x + 6] >> 8) == 0x1d);
    assert(line_index(1) == 10 && line_end(0) == 8 && column_pos(0, 5) == 6);
    int r, c;
    TEditorCoords(ed->doc, 8, &r, &c);
    assert(r == 0 && c == 11);
    TEditorCoords(ed->doc, 10, &r, &c);
    assert(r == 1 && c == 0);
    key(0x4d, 0, 0);
    assert(ed->pos == 1);
    key(0x4d, 0, 0);
    assert(ed->pos == 3);
    key(0x4d, 0, 0);
    assert(ed->pos == 6);
    key(0x4d, 0, 0);
    assert(ed->pos == 7);
    key(0x4d, 0, 0);
    assert(ed->pos == 8);
    key(0x4d, 0, 0);
    assert(ed->pos == 10);
    key(0x4b, 0, 0);
    assert(ed->pos == 8);
    key(0x57, 0, 0);
    render();
    assert(!ed->show_eol && (s.frame[y * W + x + 11] & 255) == ' ' &&
           !memcmp(ed->doc, sample, sizeof sample));
    key(0x57, 0, 0);
    render();
    screen_has(x + 11, y, "\\x0D\\x0A");
    /* Copy/paste preserves raw bytes including NUL, invalid bytes and CRLF. */
    action(A_ALL);
    action(A_COPY);
    assert(s.cliplen == (int)sizeof sample && !memcmp(s.clip, sample, sizeof sample));
    action(A_CUT);
    assert(!ed->len);
    action(A_PASTE);
    assert(ed->len == (int)sizeof sample && !memcmp(ed->doc, sample, sizeof sample));
    /* Delete a whole multibyte character, then type a CP1252 key as UTF-8. */
    setpos(1, 0);
    key(0x53, 0, 0);
    assert(ed->len == (int)sizeof sample - 2 && ed->doc[1] == 0xe2);
    key(0, 0xe4, 0);
    assert(ed->len == (int)sizeof sample && !memcmp(ed->doc, sample, sizeof sample));
    setpos(6, 0);
    key(0, 8, 0);
    assert(ed->pos == 3 && ed->len == (int)sizeof sample - 3);
    key(0, 0x80, 0);
    assert(ed->len == (int)sizeof sample && !memcmp(ed->doc, sample, sizeof sample));
    /* CRLF is one logical newline but both bytes survive copy/paste. */
    setpos(10, 0);
    key(0, 8, 0);
    assert(ed->pos == 8 && ed->len == (int)sizeof sample - 2 && ed->doc[8] == 'B');
    /* Fallback when no programmable VGA font: no private glyph indexes. */
    editor_custom59 = 0;
    setpos(0, 0);
    render();
    screen_has(x + 2, y, "\\u20AC");
    assert(ed->doc[0] == 'A' && ed->doc[1] == 0xc3);
}
static void verify_eol61(void)
{
    textui_init();
    new_doc();
    const u8 mixed[] = {'A', '\r', 'B', '\n', 'C', '\r', '\n', 'D', '\r'};
    insert(mixed, sizeof mixed);
    setpos(0, 0);
    assert(!ed->show_eol);
    assert(line_index(1) == 2 && line_index(2) == 4 && line_index(3) == 7 && line_index(4) == 9);
    assert(line_end(0) == 1 && line_end(2) == 3 && line_end(4) == 5 && line_end(7) == 8);
    assert(line_start(7) == 7 && line_start(9) == 9);
    int r, c;
    coords(9, &r, &c);
    assert(r == 4 && c == 0);
    render();
    int x = ed->x + 1, y = ed->y + 1;
    screen_has(x, y, "A ");
    screen_has(x, y + 1, "B ");
    screen_has(x, y + 2, "C ");
    screen_has(x, y + 3, "D ");
    key(0x57, 0, 0);
    render();
    screen_has(x, y, "A\\x0D");
    screen_has(x, y + 1, "B\\x0A");
    screen_has(x, y + 2, "C\\x0D\\x0A");
    assert(!memcmp(ed->doc, mixed, sizeof mixed));
    setpos(7, 0);
    key(0, 8, 0);
    assert(ed->len == 7 && ed->doc[5] == 'D');
}
int main(void)
{
    verify_eol61();
    verify_charset();
    verify_malformed();
    verify_editor();
    puts(
        "UTF8 Fix59: 256 codepoints, CP1252 extras, malformed bytes, exact file load, editing, controls and fallback OK");
    return 0;
}
