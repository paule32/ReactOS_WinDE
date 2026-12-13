#include "tvision.h"
#include "utf8.h"
TV_API void tv_put(tv_surface *s, int x, int y, unsigned char ch, unsigned char a)
{
    if (s && s->cells && x >= 0 && y >= 1 && x < s->cols && y < s->rows - 1)
        s->cells[y * s->cols + x] = (tv_cell)(ch | ((unsigned)a << 8));
}
TV_API void tv_text(tv_surface *s, int x, int y, const char *t, unsigned char a, int n)
{
    if (!t)
        return;
    for (int i = 0; i < n && t[i]; i++)
        tv_put(s, x + i, y, (unsigned char)t[i], a);
}
TV_API void tv_frame(tv_surface *s, tv_rect r, const char *title, unsigned char a)
{
    if (!s || r.w < 4 || r.h < 3 || r.w > 1024 || r.h > 1024 || r.x < 0 || r.y < 1 ||
        r.x > s->cols || r.y >= s->rows)
        return;
    for (int y = 0; y < r.h; y++)
        for (int x = 0; x < r.w; x++)
        {
            unsigned char c = ' ';
            if (y == 0 || y == r.h - 1)
                c = x == 0 ? (y == 0 ? 218 : 192) : x == r.w - 1 ? (y == 0 ? 191 : 217) : 196;
            else if (x == 0 || x == r.w - 1)
                c = 179;
            tv_put(s, r.x + x, r.y + y, c, a);
        }
    tv_text(s, r.x + 1, r.y, "[X]", a, 3);
    tv_text(s, r.x + 5, r.y, title, a, r.w - 6);
    tv_put(s, r.x + r.w - 1, r.y + r.h - 1, 217, a);
}
TV_API void tv_move(tv_rect *r, int x, int y, int cols, int rows)
{
    if (!r || cols < 2 || rows < 3)
        return;
    r->x = x < 0 ? 0 : x > cols - 2 ? cols - 2 : x;
    r->y = y < 1 ? 1 : y > rows - 2 ? rows - 2 : y;
}
TV_API int tv_scroll(int value, int total, int visible, int delta)
{
    int max;
    if (total < 0 || visible < 0)
        return 0;
    max = total > visible ? total - visible : 0;
    if (value < 0)
        value = 0;
    if (value > max)
        value = max;
    if (delta > max - value)
        return max;
    if (delta < -value)
        return 0;
    return value + delta;
}
/* key: ASCII, 256=left, 257=right, 258=delete, 259=home, 260=end.
   capacity includes terminator; mode 1 accepts uppercase DBF identifiers. */
TV_API int tv_input(char *s, tv_u32 cap, tv_u32 *pos, unsigned key, int mode)
{
    tv_u32 n = 0, i;
    if (!s || !pos || !cap)
        return 0;
    while (n < cap && s[n])
        n++;
    if (n == cap || *pos > n)
        return 0;
    i = *pos;
    if (key == 256)
    {
        if (i)
            i--;
    }
    else if (key == 257)
    {
        if (i < n)
            i++;
    }
    else if (key == 259)
        i = 0;
    else if (key == 260)
        i = n;
    else if (key == 8 || key == 258)
    {
        if (key == 8)
        {
            if (!i)
                return 1;
            i--;
        }
        if (i < n)
            for (tv_u32 j = i; j < n; j++)
                s[j] = s[j + 1];
    }
    else
    {
        if (mode)
        {
            if (key >= 'a' && key <= 'z')
                key -= 32;
            if (!((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9') || key == '_'))
                return 0;
        }
        else if (key < 32 || key > 126)
            return 0;
        if (n == cap - 1)
            return 0;
        for (tv_u32 j = n + 1; j > i; j--)
            s[j] = s[j - 1];
        s[i++] = (char)key;
    }
    *pos = i;
    return 1;
}

TV_API void tv_button(tv_surface *s, int x, int y, int w, const char *label, unsigned char a)
{
    if (w < 3 || w > 1024)
        return;
    tv_put(s, x, y, '[', a);
    for (int i = 1; i < w - 1; i++)
        tv_put(s, x + i, y, ' ', a);
    tv_text(s, x + 1, y, label, a, w - 2);
    tv_put(s, x + w - 1, y, ']', a);
}
TV_API void tv_checkbox(tv_surface *s, int x, int y, int checked, unsigned char a)
{
    tv_text(s, x, y, checked ? "[X]" : "[ ]", a, 3);
}
TV_API void tv_scrollbar(tv_surface *s, int x, int y, int n, int vertical, int total, int visible,
                         int value, unsigned char a)
{
    int max, thumb, at;
    if (n < 3 || n > 1024 || total < 0 || visible < 0 || total > 1000000)
        return;
    max = total > visible ? total - visible : 0;
    value = tv_scroll(value, total, visible, 0);
    thumb = max ? 1 : n - 2;
    at = max ? 1 + (value * (n - 3)) / max : 1;
    for (int i = 0; i < n; i++)
    {
        unsigned char ch = i == 0       ? (vertical ? 24 : 27)
                           : i == n - 1 ? (vertical ? 25 : 26)
                                        : (i >= at && i < at + thumb ? 219 : 176);
        tv_put(s, x + (vertical ? 0 : i), y + (vertical ? i : 0), ch, a);
    }
}

static unsigned char tchar(unsigned char c)
{
    switch (c)
    {
    case 0xe4:
        return 0x84;
    case 0xf6:
        return 0x94;
    case 0xfc:
        return 0x81;
    case 0xc4:
        return 0x8e;
    case 0xd6:
        return 0x99;
    case 0xdc:
        return 0x9a;
    case 0xdf:
        return 0xe1;
    default:
        return c >= 32 && c <= 126 ? c : '?';
    }
}
TV_API void TCell(tv_cell *f, int x, int y, int c, int a, int clip)
{
    if (f && x >= 0 && x < 80 && y >= 0 && y < 25 && (!clip || (y >= 1 && y < 24)))
        f[y * 80 + x] = (tv_cell)((a << 8) | c);
}
TV_API void TFill(tv_cell *f, int x, int y, int w, int h, int c, int a, int clip)
{
    if (w < 0 || h < 0 || w > 1024 || h > 1024)
        return;
    for (int j = y < 0 ? 0 : y; j < y + h && j < 25; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < 80; i++)
            TCell(f, i, j, c, a, clip);
}
TV_API void TText(tv_cell *f, int x, int y, const char *p, int a, int end, int clip)
{
    if (!p)
        return;
    while (*p && x < end)
        TCell(f, x++, y, tchar((unsigned char)*p++), a, clip);
}
TV_API void TMenuBar(tv_cell *f)
{
    TFill(f, 0, 0, 80, 1, ' ', 0x70, 0);
}
TV_API void TStatusBar(tv_cell *f)
{
    TFill(f, 0, 24, 80, 1, ' ', 0x30, 0);
}
TV_API void TFrame(tv_cell *f, int x, int y, int w, int h, int a, int clip)
{
    if (w < 2 || h < 2 || w > 1024 || h > 1024)
        return;
    TFill(f, x, y, w, h, ' ', a, clip);
    for (int i = 1; i < w - 1; i++)
    {
        TCell(f, x + i, y, 196, a, clip);
        TCell(f, x + i, y + h - 1, 196, a, clip);
    }
    for (int j = 1; j < h - 1; j++)
    {
        TCell(f, x, y + j, 179, a, clip);
        TCell(f, x + w - 1, y + j, 179, a, clip);
    }
    TCell(f, x, y, 218, a, clip);
    TCell(f, x + w - 1, y, 191, a, clip);
    TCell(f, x, y + h - 1, 192, a, clip);
    TCell(f, x + w - 1, y + h - 1, 217, a, clip);
}
TV_API void TButtonEx(tv_cell *f, int x, int y, int w, const char *label, int pressed, int face,
                      int viewport, int clip)
{
    if (w < 1 || w > 80)
        return;
    int shadow = viewport & 0xf0;
    if (pressed)
        x++;
    else
    {
        TCell(f, x + w, y, 0xdc, shadow, clip);
        for (int i = 1; i <= w; i++)
            TCell(f, x + i, y + 1, 0xdf, shadow, clip);
    }
    TFill(f, x, y, w, 1, ' ', face, clip);
    TText(f, x, y, label, face, x + w, clip);
}
TV_API void TButton(tv_cell *f, int x, int y, int w, const char *label, int pressed, int bg,
                    int clip)
{
    TButtonEx(f, x, y, w, label, pressed, 0x70, bg, clip);
}
TV_API void TEditorInsert(unsigned char *d, int len, int pos, const unsigned char *p, int n)
{
    if (!d || !p || len < 0 || pos < 0 || pos > len || n < 0 || len > 8192 || n > 8192 - len)
        return;
    for (int i = len; i > pos; i--)
        d[i + n - 1] = d[i - 1];
    for (int i = 0; i < n; i++)
        d[pos + i] = p[i];
}
TV_API void TEditorErase(unsigned char *d, int len, int a, int b)
{
    if (!d || a < 0 || b < a || len < b || len > 8192)
        return;
    for (int i = b; i < len; i++)
        d[a + i - b] = d[i];
}
TV_API void TEditorCoords(const unsigned char *d, int p, int *r, int *c)
{
    if (!d || !r || !c || p < 0 || p > 8192)
        return;
    utf59_coords(d, p, 1, r, c);
}
#include "gadgets.inc"

/* Stage 144: the FORM native base is a clipped Turbo Vision window. */
TV_API void TWindowInit(TWindow *w, int x, int y, int width, int height, unsigned char attr)
{
    if (!w)
        return;
    w->bounds.w = width < 4 ? 4 : width > 80 ? 80 : width;
    w->bounds.h = height < 3 ? 3 : height > 23 ? 23 : height;
    w->attr = attr;
    TWindowMove(w, x, y);
}
TV_API void TWindowMove(TWindow *w, int x, int y)
{
    if (!w)
        return;
    int lo = 2 - w->bounds.w;
    w->bounds.x = x < lo ? lo : x > 78 ? 78 : x;
    w->bounds.y = y < 1 ? 1 : y > 23 ? 23 : y;
}
TV_API int TWindowContains(const TWindow *w, int x, int y)
{
    return w && x >= w->bounds.x && x < w->bounds.x + w->bounds.w && y >= w->bounds.y &&
           y < w->bounds.y + w->bounds.h && x >= 0 && x < 80 && y >= 1 && y < 24;
}
TV_API void TWindowDraw(tv_cell *f, const TWindow *w, const char *title)
{
    if (!w)
        return;
    tv_rect r = w->bounds;
    TFrame(f, r.x, r.y, r.w, r.h, w->attr, 1);
    TText(f, r.x + 1, r.y, "[x]", w->attr, r.x + 4, 1);
    TText(f, r.x + 5, r.y, title, w->attr, r.x + r.w - 1, 1);
}
TV_API void TWindowPut(tv_cell *f, const TWindow *w, int x, int y, int c, int attr)
{
    if (!w || x < 0 || y < 0 || x >= w->bounds.w - 2 || y >= w->bounds.h - 2)
        return;
    TCell(f, w->bounds.x + 1 + x, w->bounds.y + 1 + y, c, attr, 1);
}
TV_API int TWindowChildBounds(const TWindow *w, int x, int y, int width, int height, tv_rect *out)
{
    if (!w || !out || x < 0 || y < 0 || width <= 0 || height <= 0 || x >= w->bounds.w - 2 ||
        y >= w->bounds.h - 2 || width > w->bounds.w - 2 - x || height > w->bounds.h - 2 - y)
        return 0;
    *out = (tv_rect){w->bounds.x + 1 + x, w->bounds.y + 1 + y, width, height};
    return 1;
}

/* Stage 146: exact restore, including windows partially outside the desktop. */
TV_API int TWindowToggleMaximize(TWindow *w, TWindowZoom *z)
{
    if (!w || !z)
        return 0;
    if (z->maximized)
    {
        w->bounds = z->normal;
        z->maximized = 0;
    }
    else
    {
        z->normal = w->bounds;
        w->bounds = (tv_rect){0, 1, 80, 23};
        z->maximized = 1;
    }
    return z->maximized;
}

/* Stage 217: packed surfaces of arbitrary supported desktop dimensions.
 * Only the visible portion is touched; the logical window may extend outside
 * either horizontal edge or below the workspace. */
TV_API void TFillSurface(tv_surface *s, int x, int y, int w, int h, int c, int a)
{
    if (!s || w < 0 || h < 0 || w > 1024 || h > 1024) return;
    for (int j = y < 1 ? 1 : y; j < y + h && j < s->rows - 1; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < s->cols; i++)
            tv_put(s, i, j, (unsigned char)c, (unsigned char)a);
}
TV_API void TTextSurface(tv_surface *s, int x, int y, const char *p, int a, int end)
{
    if (!p) return;
    while (*p && x < end)
        tv_put(s, x++, y, tchar((unsigned char)*p++), (unsigned char)a);
}
TV_API void TButtonSurface(tv_surface *s, int x, int y, int w, const char *label,
                           int pressed, int face, int viewport)
{
    if (!s || w < 1 || w > 1024) return;
    int shadow = viewport & 0xf0;
    if (pressed) x++;
    else {
        tv_put(s, x+w, y, 0xdc, (unsigned char)shadow);
        for (int i=1;i<=w;i++) tv_put(s,x+i,y+1,0xdf,(unsigned char)shadow);
    }
    TFillSurface(s,x,y,w,1,' ',face);
    TTextSurface(s,x,y,label,face,x+w);
}
TV_API void TWindowMoveEx(TWindow *w, int x, int y, int cols, int rows)
{
    if (!w || cols < 2 || rows < 3) return;
    int lo=2-w->bounds.w;
    w->bounds.x=x<lo?lo:x>cols-2?cols-2:x;
    w->bounds.y=y<1?1:y>rows-2?rows-2:y;
}
TV_API void TWindowInitEx(TWindow *w,int x,int y,int width,int height,unsigned char attr,
                          int cols,int rows)
{
    if (!w) return;
    w->bounds.w=width<4?4:width>1024?1024:width;
    w->bounds.h=height<3?3:height>1024?1024:height;
    w->attr=attr;
    TWindowMoveEx(w,x,y,cols,rows);
}
TV_API int TWindowContainsEx(const TWindow *w,int x,int y,int cols,int rows)
{
    return w && x>=0 && x<cols && y>=1 && y<rows-1 &&
           x>=w->bounds.x && x<w->bounds.x+w->bounds.w &&
           y>=w->bounds.y && y<w->bounds.y+w->bounds.h;
}
TV_API void TWindowDrawEx(tv_surface *s,const TWindow *w,const char *title)
{
    if (!s || !w) return;
    tv_rect r=w->bounds;
    if (r.w<4 || r.h<3 || r.w>1024 || r.h>1024) return;
    TFillSurface(s,r.x,r.y,r.w,r.h,' ',w->attr);
    for (int x=1;x<r.w-1;x++) {
        tv_put(s,r.x+x,r.y,196,w->attr);
        tv_put(s,r.x+x,r.y+r.h-1,196,w->attr);
    }
    for (int y=1;y<r.h-1;y++) {
        tv_put(s,r.x,r.y+y,179,w->attr);
        tv_put(s,r.x+r.w-1,r.y+y,179,w->attr);
    }
    tv_put(s,r.x,r.y,218,w->attr);
    tv_put(s,r.x+r.w-1,r.y,191,w->attr);
    tv_put(s,r.x,r.y+r.h-1,192,w->attr);
    tv_put(s,r.x+r.w-1,r.y+r.h-1,217,w->attr);
    TTextSurface(s,r.x+1,r.y,"[x]",w->attr,r.x+4);
    TTextSurface(s,r.x+5,r.y,title,w->attr,r.x+r.w-1);
}
TV_API int TWindowToggleMaximizeEx(TWindow *w,TWindowZoom *z,int cols,int rows)
{
    if (!w || !z || cols<4 || rows<5) return 0;
    if (z->maximized) {
        w->bounds=z->normal;
        TWindowMoveEx(w,w->bounds.x,w->bounds.y,cols,rows);
        z->maximized=0;
    } else {
        z->normal=w->bounds;
        w->bounds=(tv_rect){0,1,cols,rows-2};
        z->maximized=1;
    }
    return z->maximized;
}
#include "buttons242.h"
