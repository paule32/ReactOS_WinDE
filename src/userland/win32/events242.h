static Hit *target242(int x, int y)
{
    for (int i = nhits - 1; i >= 0; i--)
        if (contains(hits[i].area, x, y))
            return hits + i;
    return 0;
}
static void hover242(int x, int y)
{
    Hit *h = target242(x, y);
    hot = h && h->action == SYSTEM_ITEM242 ? h->arg - 1 : -1;
}
static void press242(int x, int y, unsigned ticks)
{
    Hit *p = target242(x, y);
#if APP160_ROLE == 17
    if (pathFocus259 && (!p || p->action != PROJECT_PATH259))
    {
        if (p && p->action == PROJECT_BROWSE259)
            pathFocus259 = 0;
        else if (!commitPath259())
            return;
    }
#endif
    if (context243)
    {
        context_row243(p && p->action == MENUITEM ? p->arg : -1);
        return;
    }
    if (p && p->action == FLOAT243)
    {
        motion243 = FLOAT243;
        grabX243 = x - floatX243[p->arg];
        grabY243 = y - floatY243[p->arg];
        return;
    }
    if (sysId >= 0 && !p)
    {
        sysId = -1;
        hot = -1;
        framePress.lastSystem = 0;
        return;
    }
    if (!p || p->action != FRAME242 || p->arg != WDM_SYSTEM242)
        framePress.lastSystem = 0;
    int same = p && ((cell.mode == DESIGN && p->action == FIELD && p->arg == cell.index * 4) ||
                     (cell.mode == VIEWER && p->action == VALUE242 && p->arg == cell.index));
    int inMenu = p && (p->action == HEADER || (p->action == MENUITEM && menu == WM_EDIT243));
    if (!same && !inMenu && !editorHelp243 && !viewerHelp && !finish_cell242())
        return;
    if (begin_geometry245(p, x, y))
        return;
    if (menu >= 0 || !p || !p->kind)
    {
        down(x, y, ticks);
        return;
    }
    pressed242 = *p;
    if (p->owner >= 0)
        bring(p->owner);
    if (p->kind == 2)
    {
        WdmMdiEvent242(&framePress, 2, p->owner, p->arg, 1, ticks);
        if (sysId >= 0)
            hover242(x, y);
    }
    else
    {
        tvPress.bounds = (tv_rect){p->area.x, p->area.y, p->area.w, p->area.h};
        TButtonEvent242(&tvPress, 2, x, y);
    }
}
static void pointer242(int op, int x, int y, unsigned ticks)
{
    int fire = 0, cmd = pressed242.arg;
    if (sysId >= 0)
        hover242(x, y);
    if (barGrab >= 0)
    {
        Bar242 *s = bars242 + barGrab;
        if (s->travel > 0)
            scroll_table242(barGrab,
                            (limit(y - s->y - barOffset, 0, s->travel) * s->range + s->travel / 2) /
                                s->travel);
        if (op == MDI_UP)
            barGrab = -1;
        return;
    }
    if (framePress.held)
    {
        cmd = WdmMdiEvent242(&framePress, op, pressed242.owner, pressed242.arg,
                             contains(pressed242.area, x, y), ticks);
        fire = cmd >= 0;
    }
    else if (tvPress.held)
        fire = TButtonEvent242(&tvPress, op, x, y);
    if (!fire)
        return;
    Hit *h = target242(x, y);
    if (!h || h->owner != pressed242.owner || h->action != pressed242.action ||
        h->arg != pressed242.arg)
        return;
    if (h->action == TEXT_CLOSE243)
    {
        editorHelp243 = 0;
        return;
    }
    if (dialog241)
        dialog_click241(x, y, ticks);
    else
        dispatch(h->action, cmd, x, y, ticks);
}
/* Compare presentation values, not the offsets into the two text pools.
 * Include the old AND new bounds, including any removed popup or caret. */
static struct
{
    unsigned count, used;
    draw240 cmd[MDI_COMMANDS];
    char text[MDI_TEXT];
} priorFrame242;
static int equivalent242(draw240 a, draw240 b)
{
    if (a.x != b.x || a.y != b.y || a.w != b.w || a.h != b.h || a.color != b.color)
        return 0;
    if (a.style < 4 || b.style < 4)
        return a.style == b.style;
    return ((a.style ^ b.style) & 0xc000) == 0 &&
           equal(priorFrame242.text + ((a.style & 16383) - 4), out->text + ((b.style & 16383) - 4));
}
static void damage242(void)
{
    int x0 = 800, y0 = 600, x1 = 0, y1 = 0;
    unsigned old = priorFrame242.count, now = out->count;
    for (unsigned i = 0; i < old || i < now; i++)
    {
        if (i < old && i < now && equivalent242(priorFrame242.cmd[i], out->items[i]))
            continue;
        for (int k = 0; k < 2; k++)
        {
            if (i >= (k ? now : old))
                continue;
            draw240 d = k ? out->items[i] : priorFrame242.cmd[i];
            x0 = min(x0, d.x);
            y0 = min(y0, d.y);
            x1 = max(x1, d.x + d.w);
            y1 = max(y1, d.y + d.h);
        }
    }
    for (unsigned i = 0; i < now; i++)
        priorFrame242.cmd[i] = out->items[i];
    for (unsigned i = 0; i < out->used; i++)
        priorFrame242.text[i] = out->text[i];
    priorFrame242.count = now;
    priorFrame242.used = out->used;
    out->panel.available = x0 + (y0 << 16);
    out->panel.selected = x1 + (y1 << 16);
}
