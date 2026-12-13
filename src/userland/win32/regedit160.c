#include "registry160.h"
#include "../printing/settings209.h"
static unsigned selected = 1, first, value_first;
static unsigned ids[32], depths[32], count;
static void append(char *d, unsigned cap, const char *s)
{
    unsigned n = 0;
    while (n < cap && d[n])
        n++;
    while (n + 1 < cap && *s)
        d[n++] = *s++;
    if (n < cap)
        d[n] = 0;
}
static void bounded(char *d, unsigned cap, const char *s, unsigned len)
{
    unsigned n = 0;
    while (n + 1 < cap && n < len && s[n])
    {
        unsigned char c = (unsigned char)s[n];
        d[n] = (c >= 32 && c <= 126) ? (char)c : '?';
        n++;
    }
    d[n] = 0;
}
static void visit(const registry160_wire *w, unsigned id, unsigned depth)
{
    if (count >= 32 || depth >= 32)
        return;
    ids[count] = id;
    depths[count++] = depth;
    for (unsigned i = id; i < 32; i++)
        if (w->keys[i].parent == id)
            visit(w, i + 1, depth + 1);
}
static void hex(char *d, unsigned cap, const unsigned char *b, unsigned n)
{
    const char *h = "0123456789ABCDEF";
    for (unsigned i = 0; i < n; i++)
    {
        char x[4] = {h[b[i] >> 4], h[b[i] & 15], ' ', 0};
        append(d, cap, x);
    }
}
uint32_t panel_entry159(panel159_wire *p)
{
    if (!p || p->version != PANEL159_ABI || p->kind != REG160_KIND || p->op > 3)
        return 1;
    registry160_wire *w = (registry160_wire *)p;
    count = 0;
    if (w->keys[0].parent != 0xffffffffu)
        return 1;
    visit(w, 1, 0);
    if (p->op == 0)
    {
        print_settings209 cfg;
        (void)psregistry209(&cfg,0);
        volatile char *secret=(volatile char*)&cfg;for(unsigned i=0;i<sizeof cfg;i++)secret[i]=0;
        selected = 1;
        first = value_first = 0;
    }
    unsigned at = 0;
    for (unsigned i = 0; i < count; i++)
        if (ids[i] == selected)
            at = i;
    unsigned old = selected;
    if (p->op == 2 && p->a >= 10 && p->a < 22 && first + p->a - 10 < count)
        at = first + p->a - 10;
    if (p->op == 3)
    {
        if (p->b == 0x48 && at)
            at--;
        else if (p->b == 0x50 && at + 1 < count)
            at++;
        else if (p->b == 0x49 && value_first >= 12)
            value_first -= 12;
        else if (p->b == 0x51 && value_first < 24)
            value_first += 12;
    }
    selected = ids[at];
    if (selected != old)
        value_first = 0;
    if (at < first)
        first = at;
    else if (at - first >= 12)
        first = at - 11;
    p->mode = p->adapter = p->available = p->automatic = p->focus = p->help = 0;
    p->selected = at - first;
    for (unsigned i = 0; i < 12; i++)
    {
        char *l = p->lines[i], *r = l + 24;
        for (unsigned j = 0; j < 48; j++)
            l[j] = 0;
        if (first + i < count)
        {
            unsigned k = ids[first + i], d = depths[first + i];
            if (d > 5)
                d = 5;
            for (unsigned j = 0; j < d; j++)
                l[j] = ' ';
            bounded(l + d, 24 - d, k == 1 ? "Registry" : w->keys[k - 1].name, k == 1 ? 8 : 32);
        }
        r[0] = 0;
    }
    unsigned seen = 0, row = 0;
    for (unsigned i = 0; i < 32 && row < 12; i++)
    {
        reg160_value *v = &w->values[i];
        if (v->key != selected || !v->length || v->length > 64)
            continue;
        if (seen++ < value_first)
            continue;
        char *r = p->lines[row++] + 24;
        bounded(r, 24, v->name, 32);
        append(r, 24, ": ");
        if (v->name[0]=='P' && v->name[1]=='r' && v->name[2]=='i' && v->name[3]=='n' && v->name[4]=='t' && v->name[5]=='T' && v->name[6]=='o' && v->name[7]=='k' && v->name[8]=='e' && v->name[9]=='n' && !v->name[10])
            append(r,24,"(hidden)");
        else if (v->type == 1 || v->type == 7)
        {
            char text[65];
            bounded(text, 65, (const char *)v->data, v->length);
            append(r, 24, text);
        }
        else
        {
            append(r, 24, v->type == 4 ? "DWORD " : "BIN ");
            hex(r, 24, v->data, v->length);
        }
    }
    bounded(p->status, sizeof p->status, "Read-only registry | Up/Down: keys | PgUp/PgDn: values",
            54);
    return 0;
}
