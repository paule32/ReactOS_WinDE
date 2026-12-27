static int first247;
static int page247(void)
{
    return limit((height - (APP160_ROLE == 17 ? 186 : 164)) / 22, 1, 18);
}
static void windows247(int delta)
{
    int n = page247();
    first247 = limit(first247 + delta * n, 0, max(0, count - 1) / n * n);
    menu = WM_WINDOW243;
    menurow = -1;
}
static WdmMenu243 bar243, popup243, submenu246;
static int newMenu246, newRow246;
static int permissions246(void);
static int context243, contextX243, contextY243, contextRow243 = -1, editorHelp243;
static int grabX243, grabY243;
static int floatX243[5] = {-1, -1, -1, -1, -1}, floatY243[5], floatW243, floatH243, floatId243;
static void build_menu243(WdmMenu243 *m, int kind, int x, int y, int lit, int enabled)
{
    WdmContext243 ctx;
    ctx.role = APP160_ROLE;
    ctx.active = active;
    ctx.state = active < 0 ? 0 : children[active].state;
    ctx.selected = selected;
    ctx.allow = kind == WM_EDIT243 ? permissions246() : enabled;
    ctx.count = count;
    ctx.page = page247();
    ctx.first = kind == WM_WINDOW243 ? min(first247, max(0, count - 1) / ctx.page * ctx.page) : 0;
    for (int i = 0; i < 7; i++)
        ctx.group[i] = groups[i];
    for (int i = ctx.first; kind == WM_WINDOW243 && i < count && i < ctx.first + ctx.page; i++)
    {
        ctx.id[i] = order[i];
        ctx.name[i] = caption(order[i]);
    }
    WdmMenuBuild243(m, &ctx, kind, x, y, width, height, lit);
}
static void menu_label361(int x,int y,int w,const char *name,int color)
{
    unsigned before=out->count;
    label(x,y,w,name,color);
    if (out->count>before) out->items[before].h=MDI_MENU_LINE361;
}
static void draw_menu243(int kind, int x, int y, int lit, int enabled)
{
    int bar = kind == WM_HEAD243;
    int sub = kind == WM_NEW246;
    WdmMenu243 *m = sub ? &submenu246 : bar ? &bar243 : &popup243;
    build_menu243(m, kind, x, y, lit, enabled);
    if (!bar)
    {
        fill(m->x + 3, m->y + 3, m->w, m->h, m->shadow);
        box(m->x, m->y, m->w, m->h, m->face, 1);
        hit(m->x, m->y, m->w, m->h, sub ? SUBITEM246 : MENUITEM, -1);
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
        int inset=bar?6:9+WDM_POPUP_ICON361;
        menu_label361(r->x+inset,r->y+(r->h-16)/2,r->w-key-inset-4,r->name,r->fg);
        if (key)
            menu_label361(r->x+r->w-key,r->y+3,key-3,r->key,r->fg);
        if (r->action == NEW_MENU246)
            for (int j = 0; j < 5; j++)
                fill(r->x + r->w - 14 + j, r->y + 7 + j, 1, 9 - 2 * j, r->fg);
        if (kind == WM_WINDOW243 && r->action == FOCUS && r->arg == active)
            fill(r->x + r->w - 16, r->y + 8, 6, 6, r->fg);
        hit(r->x, r->y, r->w, r->h,
            bar   ? HEADER
            : sub ? SUBITEM246
                  : MENUITEM,
            r->enabled ? i : -1);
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
