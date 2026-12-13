static WdmMenu243 bar243, popup243;
static int context243, contextX243, contextY243, contextRow243 = -1, editorHelp243;
static int grabX243, grabY243;
static int floatX243[4] = {-1, -1, -1, -1}, floatY243[4], floatW243, floatH243, floatId243;
static void build_menu243(WdmMenu243 *m, int kind, int x, int y, int lit, int enabled)
{
    WdmContext243 ctx;
    ctx.role = APP160_ROLE;
    ctx.active = active;
    ctx.state = active < 0 ? 0 : children[active].state;
    ctx.selected = selected;
    ctx.allow = enabled;
    ctx.count = count;
    for (int i = 0; i < 7; i++)
        ctx.group[i] = groups[i];
    for (int i = 0; i < count; i++)
    {
        ctx.id[i] = order[i];
        ctx.name[i] = caption(order[i]);
    }
    WdmMenuBuild243(m, &ctx, kind, x, y, width, height, lit);
}
static void draw_menu243(int kind, int x, int y, int lit, int enabled)
{
    int bar = kind == WM_HEAD243;
    WdmMenu243 *m = bar ? &bar243 : &popup243;
    build_menu243(m, kind, x, y, lit, enabled);
    if (!bar)
    {
        fill(m->x + 3, m->y + 3, m->w, m->h, m->shadow);
        box(m->x, m->y, m->w, m->h, m->face, 1);
        hit(m->x, m->y, m->w, m->h, MENUITEM, -1);
    }
    for (int i = 0; i < m->count; i++)
    {
        WdmRow243 *r = m->rows + i;
        if (!r->name)
        {
            fill(r->x + 5, r->y + 3, r->w - 10, 1, SHADOW);
            fill(r->x + 5, r->y + 4, r->w - 10, 1, WHITE);
            continue;
        }
        fill(r->x, r->y, r->w, r->h, r->bg);
        int key = *r->key ? min(r->w / 2, 8 + (int)length(r->key) * 7) : 0;
        label(r->x + (bar ? 6 : 9), r->y + (r->h - 16) / 2, r->w - key - 10, r->name, r->fg);
        if (key)
            label(r->x + r->w - key, r->y + 3, key - 3, r->key, r->fg);
        hit(r->x, r->y, r->w, r->h, bar ? HEADER : MENUITEM, r->enabled ? i : -1);
    }
}
static void float_origin243(int id, int w, int h, int *x, int *y)
{
    floatId243 = id;
    floatW243 = w;
    floatH243 = h;
    if (floatX243[id] < 0)
    {
        floatX243[id] = (width - w) / 2;
        floatY243[id] = (height - h) / 2;
    }
    *x = floatX243[id] = limit(floatX243[id], 4, max(4, width - w - 5));
    *y = floatY243[id] = limit(floatY243[id], 24, max(24, height - h - 5));
    hit(*x + 3, *y + 3, w - 6, 21, FLOAT243, id);
}
