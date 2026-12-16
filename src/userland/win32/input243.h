static Hit *target242(int, int);
static void draw_text_overlays243(Rect full)
{
    owner = -1;
    clip = full;
    if (editorHelp243)
    {
        nhits = 0;
        int x, y, w = min(width - 10, 440), h = 176;
        float_origin243(3, w, h, &x, &y);
        fill(x + 4, y + 4, w, h, 0x4208);
        box(x, y, w, h, FACE, 1);
        fill(x + 3, y + 3, w - 6, 21, NAVY);
        if (!dialog241 && document246(active) && edit241.design)
        {
            label(x + 12, y + 5, w - 24, "Form Designer  |  Help", WHITE);
            label(x + 12, y + 34, w - 24, "Choose a palette item, then click or draw on the form.", INK);
            label(x + 12, y + 56, w - 24, "Drag to move. Resize with a square handle. Esc cancels.", INK);
            label(x + 12, y + 78, w - 24, "Double-click OnClick to create or open a procedure.", INK);
            label(x + 12, y + 100, w - 24, "Drag tool titles to dock left, right or float. F4 Source.", INK);
        }
        else
        {
            label(x + 12, y + 5, w - 24,
                  (!dialog241 && document246(active)) ? "Source editor  |  Help"
                  : dialog241 == NEW241               ? "File name  |  Help"
                                                      : "Field name  |  Help",
                  WHITE);
            label(x + 12, y + 34, w - 24,
                  dialog241 == NEW241 ? "Double-click or press Ctrl+A to select the file name."
                                      : "Shift + arrows selects text. Ctrl+A selects all.",
                  INK);
            label(x + 12, y + 56, w - 24, "Ctrl+X cuts, Ctrl+C copies, Ctrl+V pastes.", INK);
            if ((!dialog241 && document246(active)))
            {
                label(x + 12, y + 78, w - 24, "Click a line number to go to the start of that line.",
                      INK);
                label(x + 12, y + 100, w - 24,
                      "Ctrl+S saves. F2 runs. Ctrl+Ins copies, Shift+Ins pastes.", INK);
            }
            else if (dialog241 == NEW241)
                label(x + 12, y + 78, w - 24,
                      "Use a DOS file name with up to 8 characters plus extension.", INK);
            else
                label(x + 12, y + 78, w - 24, "Up to 10 characters. Enter accepts, Esc cancels.", INK);
        }
        button(x + w - 103, y + h - 40, 88, 26, "OK", TEXT_CLOSE243, 0);
    }
    if (context243)
        draw_menu243(context243, contextX243, contextY243, contextRow243,
                     context243 == WM_SOURCE243 || dialog241 == NEW241 || cell.mode);
}
static int right_text243(int x, int y)
{
    context243 = 0;
    if (viewerHelp || viewerAsk || pending_close || editorHelp243 || motion243 ||
        code243.dragAxis >= 0)
        return 1;
    Hit *h = target242(x, y);
    if (!dialog241 && h && document246(h->owner) && h->action == EDIT_POS &&
        !docs247[h->owner - DOC246]->editor.pixel)
    {
        if (!finish_cell242())
            return 1;
        bring(h->owner);
        context243 = WM_SOURCE243;
    }
    else if (dialog241 == NEW241 && h && h->action == EDIT_BACK)
        context243 = WM_FIELD243;
    else if (!dialog241 && h && (h->action == VALUE242 || (h->action == FIELD && !(h->arg % 4))))
    {
        int mode = h->action == VALUE242 ? VIEWER : DESIGN;
        int index = mode == VIEWER ? h->arg : h->arg / 4;
        if (cell.mode != mode || cell.index != index)
        {
            if (!finish_cell242())
                return 1;
            bring(mode);
            begin_cell242(mode, index);
        }
        context243 = WM_FIELD243;
    }
    else
        return 0;
    menu = sysId = last = -1;
    contextX243 = x;
    contextY243 = y;
    contextRow243 = -1;
    return 1;
}
static void context_cmd243(int cmd)
{
    int source = context243 == WM_SOURCE243;
    context243 = 0;
    if (cmd == WM_TIPS243)
    {
        if (!dialog241 && active == VIEWER)
            viewerHelp = 1;
        else
            editorHelp243 = 1;
    }
    else if (source)
        text_input241(cmd, 0);
    else if (dialog241 == NEW241)
        dialog_key241(cmd == WM_DELETE243 ? 0 : cmd, cmd == WM_DELETE243 ? 0x53 : 0);
    else if (cell.mode)
        edit_key242(cmd == WM_DELETE243 ? 0 : cmd, cmd == WM_DELETE243 ? 0x53 : 0);
}
static void context_row243(int row)
{
    if (row >= 0 && row < popup243.count && popup243.rows[row].enabled)
        context_cmd243(popup243.rows[row].arg);
    else
        context243 = 0;
}
static void context_key243(unsigned c, unsigned sc)
{
    if (sc == 0x48 || sc == 0x50)
        contextRow243 = WdmMenuNext243(&popup243, contextRow243, sc == 0x48 ? -1 : 1);
    else if (c == 13)
        context_row243(contextRow243);
    else if (c == 27)
        context243 = 0;
    else if (sc == 0x3b)
        context_cmd243(WM_TIPS243);
    else if (sc == 0x53 && context243 == WM_FIELD243)
        context_cmd243(WM_DELETE243);
    else if (c == 1 || c == 3 || c == 24 || c == 22)
        context_cmd243(c);
}
static void move_ui243(int op, int x, int y)
{
#if APP160_ROLE == 17
    if (motion243 == SIZE_DOCK276 || motion243 == SLIDE_DOCK276)
    {
        motion_dock276(op,x,y);
        return;
    }
    if (motion243 == DRAG_DOCK275)
    {
        dock_move275(op,x,y);
        return;
    }
    if (motion243 == DRAG_FORM273)
    {
        motion273(op, x, y);
        return;
    }
#endif
    if (motion243 == GEOMETRY245)
        adjust245(op, x, y);
    if (motion243 == SPLIT243)
        treeWidth243 = limit(x - splitOrigin243, 109, treeMax243);
    if (motion243 == FLOAT243)
    {
        floatX243[floatId243] = limit(x - grabX243, 4, max(4, width - floatW243 - 5));
        floatY243[floatId243] = limit(y - grabY243, 24, max(24, height - floatH243 - 5));
    }
    if (op == MDI_UP)
        motion243 = 0;
}
static void hover_menu243(int x, int y)
{
    Hit *h = target242(x, y);
    int row = h && h->action == MENUITEM ? h->arg : -1;
    if (context243)
        contextRow243 = row;
    else if (dialog241 == POP241)
        menuChoice241 = row;
    else if (menu >= 0)
    {
        if (h && h->action == SUBITEM246)
        {
            newRow246 = h->arg;
            return;
        }
        if (h && h->action == HEADER)
        {
            menu = h->arg;
            newMenu246 = 0;
        }
        if (menu == 0 && row == 0 && APP160_ROLE == 17)
        {
            if (!newMenu246)
                newRow246 = -1;
            newMenu246 = 1;
        }
        else if (row >= 0)
            newMenu246 = 0;
        menurow = newMenu246 ? 0 : row;
    }
}

/* Never resize through an overlaid window, a button, or an open menu.
 * Hit records are clipped and already in the application's Z order. */
static int frame_hit245(Hit *p, int x, int y)
{
    if (!p || menu >= 0 || sysId >= 0 || context243 || pending_close || editorHelp243 ||
        viewerHelp || viewerAsk)
        return -1;
    if (dialog241 || !resizable246(p->owner) || children[p->owner].state != 1 ||
        (p->action != ACTIVATE && p->action != TITLE))
        return -1;
    Rect r = frames246[p->owner];
    int u = x - r.x, v = y - r.y;
    unsigned edges = WdmMdiEdge245(u, v, r.w, r.h);
    if (edges)
        return (int)edges;
    if (u >= r.w - 12 && v >= r.h - 12)
        return WDM153_RIGHT | WDM153_BOTTOM;
    return -1;
}

static int begin_geometry245(Hit *p, int x, int y)
{
    int edges = frame_hit245(p, x, y);
    if (edges < 0)
        return 0;
    motion243 = GEOMETRY245;
    drag = last = -1;
    sizing245.id = p->owner;
    sizing245.edges = edges;
    sizing245.x = x;
    sizing245.y = y;
    bring(p->owner);
    Rect a = children[p->owner].normal;
    sizing245.original = a;
    /* Permit growth beyond the viewport. The existing MDI scrollbars
           expose the overflow without changing the saved normal size. */
    int l = max(0, a.x + a.w - 800), t = max(0, a.y + a.h - 600);
    sizing245.bounds = (Rect){l, t, a.x + 800 - l, a.y + 600 - t};
    return 1;
}

/* PN_HELP: bit 0 menu hover, bit 1 deferred save, bit 2 clipboard,
 * bit 3 geometry hover, upper nibble WDM153 edge mask. */
static unsigned cursor245(int x, int y)
{
    unsigned flags = save242.phase ? 2u : 0u;
    if (typeCombo.open || sysId >= 0 || menu >= 0 || context243 || dialog241 == POP241)
        return flags | 1u | ((context243 || menu == 1) ? 4u : 0u);
#if APP160_ROLE == 17
    if (motion243 == SIZE_DOCK276)
        return flags | 8u | (WDM153_BOTTOM << 4);
    if (motion243 == SLIDE_DOCK276)
        return flags | 8u;
    if (motion243 == DRAG_FORM273)
        return flags | 8u | ((unsigned)(gesture273.operation & 15) << 4);
#endif
    if (motion243 == GEOMETRY245)
        return flags | 8u | (sizing245.edges << 4);
    if (motion243 == SPLIT243)
        return flags | 8u | (WDM153_LEFT << 4);
    if (editorHelp243 || viewerHelp || viewerAsk || pending_close || save242.phase || dialog241)
        return flags;
    if (selecting259 || tvPress.held || framePress.held || drag >= 0 || barGrab >= 0 || code243.dragAxis >= 0)
        return flags | 8u;
    Hit *h = target242(x, y);
    int edges = h && h->action == DOCK_SIZE276 ? (int)WDM153_BOTTOM :
                h && h->action == HANDLE273 ? h->arg :
                h && h->action == SPLIT243 ? 1 : frame_hit245(h, x, y);
    return flags | 8u | ((unsigned)max(0, edges) << 4);
}
