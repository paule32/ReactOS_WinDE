#ifndef WDM_MENU243_H
#define WDM_MENU243_H
#include "mdi242.h"
#include "commands243.h"
/* The client owns the document captions. All other entries, accelerators,
 * presentation metrics and keyboard traversal are supplied by WDM.DLL. */
enum
{
    WM_FILE243,
    WM_EDIT243,
    WM_WINDOW243,
    WM_HELP243,
    WM_ICONS243,
    WM_FIELD243,
    WM_SOURCE243,
    WM_HEAD243,
    WM_NEW246, WM_FILENAME250
};
enum
{
    WM_CUT243 = 24,
    WM_COPY243 = 3,
    WM_PASTE243 = 22,
    WM_DELETE243 = 127,
    WM_ALL243 = 1,
    WM_TIPS243 = 256
};
enum { WDM_POPUP_ICON361=16, WDM_POPUP_WIDTH361=207+WDM_POPUP_ICON361 };
typedef struct
{
    int role, active, state, selected, count, allow, first, page;
    int id[CHILDREN];
    const char *name[CHILDREN];
    const char *group[7];
} WdmContext243;
typedef struct
{
    const char *name, *key;
    int action, arg, enabled, x, y, w, h, fg, bg;
} WdmRow243;
typedef struct
{
    WdmRow243 rows[3 + CHILDREN];
    int count, x, y, w, h, face, shadow;
} WdmMenu243;
WDM242 void WdmMenuBuild243(WdmMenu243 *, const WdmContext243 *, int, int, int, int, int, int);
WDM242 int WdmMenuNext243(const WdmMenu243 *, int, int);
#if defined(REDE_WDM_BUILD) || !defined(_WIN32)
static void wdmAdd243(WdmMenu243 *m, const char *s, const char *key, int cmd, int arg, int enabled)
{
    if (m->count >= 3 + CHILDREN)
        return;
    WdmRow243 *r = &m->rows[m->count++];
    r->name = s;
    r->key = key;
    r->action = cmd;
    r->arg = arg;
    r->enabled = enabled;
}
WDM242 int WdmMenuNext243(const WdmMenu243 *m, int row, int direction)
{
    if (!m->count)
        return -1;
    for (int k = 0; k < m->count; k++)
    {
        row =
            row < 0 ? (direction > 0 ? 0 : m->count - 1) : (row + m->count + direction) % m->count;
        if (m->rows[row].enabled)
            return row;
    }
    return -1;
}
WDM242 void WdmMenuBuild243(WdmMenu243 *m, const WdmContext243 *c, int kind, int x, int y,
                            int width, int height, int hot)
{
    static const char *const titles[] = {"File", "Edit", "Window", "Help"};
    static const int hx[] = {5, 47, 91, 157, 205};
    m->count = 0;
    m->face = FACE;
    m->shadow = 0x4208;
    int id = c->active;
    switch (kind)
    {
    case WM_HEAD243:
        for (int i = 0; i < 4; i++)
            wdmAdd243(m, titles[i], "", HEADER, i, 1);
        break;
    case WM_FILE243:
        if (c->role == 17)
        {
            int canSave = id == PROJECT || id >= DOC246 || id == DESIGN || id == VIEWER;
            wdmAdd243(m, "New", "", NEW_MENU246, 0, 1);
            wdmAdd243(m, "Open", "Ctrl+O", OPEN_DOC246, 0, 1);
            wdmAdd243(m, "Save", "Ctrl+S", SAVE_DOC246, 0, canSave);
            wdmAdd243(m, "Save As ...", "", SAVE_AS246, 0, canSave);
            wdmAdd243(m, 0, 0, 0, 0, 0);
            wdmAdd243(m, "Close", "Ctrl+F4", CLOSE, 0, id >= 0);
            break;
        }
        else
        {
            wdmAdd243(m, "Run form1.wfm", "", OPEN, 0, 1);
            wdmAdd243(m, "Run program1.prg", "", OPEN, 1, 1);
        }
        if (id == DESIGN)
            wdmAdd243(m, "Save DBF", "Ctrl+S", SAVE, 0, 1);
        if (id == VIEWER)
            wdmAdd243(m, "Apply", "Ctrl+S", RECORD242, 0, 1);
        if (id >= 0)
            wdmAdd243(m, "Close child", "Ctrl+F4", CLOSE, 0, 1);
        wdmAdd243(m, "Exit", "", EXIT, 0, 1);
        break;
    case WM_NEW246:
    {
        static const char *const types[] = {"Form",  "Program", "Table",
                                            "Query", "Report",  "Graphic","Project"};
        for (int i = 0; i < 7; i++)
            wdmAdd243(m, types[i], "", NEW_DOC246, i, 1);
        break;
    }
    case WM_EDIT243:
        if (c->role == 17)
        {
            wdmAdd243(m, "Undo", "Ctrl+Z", TEXT_ITEM243, 26, c->allow & 2);
            wdmAdd243(m, "Redo", "Ctrl+Y", TEXT_ITEM243, 25, c->allow & 4);
            wdmAdd243(m, 0, 0, 0, 0, 0);
            wdmAdd243(m, "Cut", "Ctrl+X", TEXT_ITEM243, 24, c->allow & 1);
            wdmAdd243(m, "Copy", "Ctrl+C", TEXT_ITEM243, 3, c->allow & 1);
            wdmAdd243(m, "Paste", "Ctrl+V", TEXT_ITEM243, 22, c->allow & 1);
            wdmAdd243(m, "Select All", "Ctrl+A", TEXT_ITEM243, 1, c->allow & 1);
            break;
        }
        if (id == DESIGN)
        {
            wdmAdd243(m, "Add field", "Ins", ADD, 0, 1);
            wdmAdd243(m, "Delete field", "", REMOVE, 0, 1);
        }
        else if (id == FORM || id == PROGRAM)
            wdmAdd243(m, "Run again", "", RERUN, id - FORM, 1);
        else if (id == VIEWER)
        {
            wdmAdd243(m, "Add record", "Ins", RECORD242, 1, 1);
            wdmAdd243(m, "Delete record", "", RECORD242, 2, 1);
        }
        else
            wdmAdd243(m, "Run form", "", OPEN, 0, 1);
        break;
    case WM_WINDOW243:
        wdmAdd243(m, "Cascade", "", CASCADE, 0, 1);
        if (c->role == 17)
        {
            wdmAdd243(m, "Tile", "", TILE246, 0, 1);
            wdmAdd243(m, 0, 0, 0, 0, 0);
            wdmAdd243(m, "Command Window", "", FOCUS, COMMAND285, 1);
        }
        else
        {
            wdmAdd243(m, "Restore all", "", RESTORE, 0, 1);
            if (id >= 0)
            {
                wdmAdd243(m, "Minimize", "", MINIMIZE, 0, 1);
                wdmAdd243(m, c->state == 1 ? "Maximize" : "Restore", "", ZOOM, 0, 1);
            }
        }
        if(c->first)wdmAdd243(m,"Previous windows","PgUp",WINDOWS_PAGE247,-1,1);
        for(int i=c->first;i<c->count && i<CHILDREN && i<c->first+c->page;i++)
            if(c->id[i]!=COMMAND285) wdmAdd243(m,c->name[i],"",FOCUS,c->id[i],1);
        if(c->first+c->page<c->count)wdmAdd243(m,"More windows","PgDn",WINDOWS_PAGE247,1,1);
        break;
    case WM_HELP243:
        if (c->role == 17)
        {
            wdmAdd243(m, "About ...", "", ABOUT246, 0, 1);
            break;
        }
        if (id == VIEWER)
            wdmAdd243(m, "Table Viewer", "F1", RECORD242, 8, 1);
        wdmAdd243(m, "About / Shortcuts", id == VIEWER ? "" : "F1", FOCUS, HELP, 1);
        break;
    case WM_ICONS243:
        wdmAdd243(m, "Run", "F2", CTX_ITEM, 4, c->allow);
        wdmAdd243(m, "Edit", "F5", CTX_ITEM, 2, c->allow);
        wdmAdd243(m, "Add", "", CTX_ITEM, 1, 1);
        wdmAdd243(m, "New", "Ins", CTX_ITEM, 0, 1);
        wdmAdd243(m, 0, 0, 0, 0, 0);
        wdmAdd243(m, "Delete", "Del", CTX_ITEM, 3, c->allow);
        break;
    case WM_FILENAME250:
    case WM_FIELD243:
    case WM_SOURCE243:
        wdmAdd243(m, "Cut", "Ctrl+X", TEXT_ITEM243, WM_CUT243, c->allow);
        wdmAdd243(m, "Copy", "Ctrl+C", TEXT_ITEM243, WM_COPY243, c->allow);
        wdmAdd243(m, "Paste", "Ctrl+V", TEXT_ITEM243, WM_PASTE243, c->allow);
        if (kind != WM_SOURCE243)
            wdmAdd243(m, "Delete", "Del", TEXT_ITEM243, WM_DELETE243, c->allow);
        if (kind != WM_FIELD243)
            wdmAdd243(m, "Select All ...", "Ctrl+A", TEXT_ITEM243, WM_ALL243, 1);
        wdmAdd243(m, 0, 0, 0, 0, 0);
        wdmAdd243(m, "Help", "F1", TEXT_ITEM243, WM_TIPS243, 1);
        break;
    }
    m->w = kind == WM_NEW246             ? 138 + WDM_POPUP_ICON361
           : kind == WM_ICONS243         ? 142 + WDM_POPUP_ICON361
           : kind == WM_FIELD243 || kind == WM_SOURCE243 || kind == WM_FILENAME250
                                         ? 191 + WDM_POPUP_ICON361
           : kind == WM_WINDOW243        ? 242 + WDM_POPUP_ICON361
                                         : WDM_POPUP_WIDTH361;
    m->h = 6;
    for (int i = 0; i < m->count; i++)
        m->h += m->rows[i].name ? 22 : 8;
    if (kind >= 0 && kind <= WM_HELP243)
    {
        x = hx[kind];
        y = 44;
    }
    if (kind == WM_NEW246 && x + m->w + 7 > width && x >= WDM_POPUP_WIDTH361-3 + m->w)
        x -= WDM_POPUP_WIDTH361-4 + m->w;
    if (x + m->w + 7 > width)
        x = width - m->w - 7;
    if (y + m->h + 8 > height)
        y = height - m->h - 8;
    m->x = x < 4 ? 4 : x;
    m->y = y < 23 ? 23 : y;
    int top = m->y + 3;
    for (int i = 0; i < m->count; i++)
    {
        WdmRow243 *r = m->rows + i;
        r->x = m->x + 3;
        r->y = top;
        r->w = m->w - 6;
        r->h = r->name ? 22 : 8;
        top += r->h;
        if (kind == WM_HEAD243)
        {
            r->x = hx[i];
            r->y = 24;
            r->w = hx[i + 1] - hx[i];
            r->h = 20;
        }
        r->fg = !r->enabled ? SHADOW : i == hot ? WHITE : INK;
        r->bg = i == hot && r->enabled ? NAVY : FACE;
    }
}
#endif
#endif
