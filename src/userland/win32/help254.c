#include "frame565.h"
/* HELP.EXE - Ring 3, local GNU gettext catalog viewer. */
#include "mdi240.h"
#include "project240.h"
#include "codec247.h"
#include "../tvision/buttons242.h"
#include "catalog254.h"
#include "html254.h"
static unsigned short boot_screen254[REDE_BOOT_FRAME_PIXELS];
static unsigned short *screen=boot_screen254;
static frame565 expanded254;
static int clipTop, clipBottom, clipRight, modal, all254, pressed, drag, heldLink;
static tv_press242 press254;
static char filename[112];
static const char *cd254 = "D:/WIN32/HELP/HELP.MO";
static unsigned short pixel254(unsigned c)
{
    return ((c >> 8) & 0xf800) | ((c >> 5) & 0x7e0) | ((c >> 3) & 31);
}
static void fill254(int x, int y, int w, int h, int color)
{
    int r = min254(x + w, clipRight), b = min254(y + h, clipBottom);
    unsigned short c = pixel254(color);
    for (int j = max254(y, clipTop); j < b; j++)
        for (int i = max254(4, x); i < r; i++)
            screen[j * W + i] = c;
}
static void blend254(int x, int y, int color, int alpha)
{
    if (!alpha || x < 4 || x >= clipRight || y < clipTop || y >= clipBottom)
        return;
    unsigned short *q = screen + y * W + x;
    if (alpha == 255)
    {
        *q = pixel254(color);
        return;
    }
    unsigned v = *q;
    int r = ((color >> 16) * alpha + ((v >> 8) & 248) * (255 - alpha)) / 255;
    int g = (((color >> 8) & 255) * alpha + ((v >> 3) & 252) * (255 - alpha)) / 255;
    int b = ((color & 255) * alpha + ((v << 3) & 248) * (255 - alpha)) / 255;
    *q = pixel254((r << 16) | (g << 8) | b);
}
static void glyphAt254(int x, int y, int c, Style254 s)
{
    const Glyph254 *g = &glyph254[s.face][c - 32];
    int w = advance254(c, s);
    for (int j = 0; j < g->h; j++)
    {
        int dx = s.flags & ITALIC254 ? (g->h - 4 - j) / 4 : 0;
        for (int i = 0; i < g->w; i++)
        {
            int a = (mask254[g->off + (j * g->w + i) / 4] >> (6 - 2 * (i % 4))) & 3;
            if (!a)
                continue;
            blend254(x + i + dx, y + j, s.color, a * 85);
            if (s.flags & BOLD254)
                blend254(x + i + dx + 1, y + j, s.color, a * 85);
        }
    }
    if (s.flags & UNDER254)
        fill254(x, y + g->h - 3, w, 1, s.color);
    if (s.flags & STRIKE254)
        fill254(x, y + g->h / 2, w, 1, s.color);
}
static void label254(int x, int y, const char *s, int color)
{
    Style254 a = {color, 0, 0, 0, 0};
    while (*s && x < clipRight - 5)
    {
        int c = code254(&s);
        glyphAt254(x, y, c, a);
        x += advance254(c, a);
    }
}
static void bevel254(int x, int y, int w, int h, int down)
{
    int a = down ? 0x494949 : 0xffffff, b = down ? 0xffffff : 0x494949;
    fill254(x, y, w, h, 0xc0c0c0);
    fill254(x, y, w, 1, a);
    fill254(x, y, 1, h, a);
    fill254(x + w - 1, y, 1, h, b);
    fill254(x, y + h - 1, w, 1, b);
}
#include "toc258.h"
static void pageDraw254(void)
{
    clipTop = 61;
    clipBottom = H - 26;
    clipRight = W - 24;
    fill254(6 + pane258, 61, W - 30 - pane258, H - 87, 0xffffff);
    for (int i = 0; i < count254; i++)
    {
        Node254 *n = &nodes[i];
        int x = n->x, y = n->y + 61 - scroll254, w = n->w, h = n->h, b = n->ch;
        if (y >= clipBottom || y + h <= clipTop || x >= clipRight)
            continue;
        if (n->kind == FILL254)
            fill254(x, y, w, h, n->color);
        else if (n->kind == FRAME254)
        {
            fill254(x, y, w, b, n->color);
            fill254(x, y, b, h, n->color);
            fill254(x + w - b, y, b, h, n->color);
            fill254(x, y + h - b, w, b, n->color);
        }
        else if (n->kind == IMAGE254)
        {
            Image254 *pic = &images254[b];
            for (int j = max254(clipTop - y, 0); j < min254(h, clipBottom - y); j++)
                for (int k = 0; k < w; k++)
                {
                    unsigned c = pic->pixels[(j * pic->h / h) * pic->w + k * pic->w / w];
                    blend254(x + k, y + j, ((c & 255) << 16) | (c & 0xff00) | ((c >> 16) & 255),
                             c >> 24);
                }
        }
        else
        {
            int color = n->link && n->link == heldLink ? 0xb00000 : n->color;
            glyphAt254(x, y, b, (Style254){color, n->face, n->flags, 0, 0});
        }
    }
    clipTop = 23;
    clipBottom = H - 4;
    clipRight = W - 4;
}
static int track254(int *size, int *range)
{
    int track = H - 121;
    *size = limit(track * viewHeight254() / max254(viewHeight254(), docHeight), 14, track);
    *range = track - *size;
    return 78 + (int)((unsigned)scroll254 * (unsigned)*range / (unsigned)max254(1, maxScroll254()));
}
static const char *buttons254[] = {"Back", "Index", "Open...", "Reload", "Load", "Cancel"};
static tv_rect buttonRect254(int i)
{
    if (i < 4)
        return (tv_rect){9 + i * 72, 28, 67, 25};
    return (tv_rect){W / 2 + (i == 4 ? -88 : 4), H / 2 + 16, 84, 25};
}
static void drawButton254(int i)
{
    tv_rect r = buttonRect254(i);
    tv_button242 b;
    int down = pressed == i + 1 && press254.armed;
    TButtonCreate242(&b, r.x, r.y, r.w, r.h, length(buttons254[i]), down);
    bevel254(r.x, r.y, r.w, r.h, b.bevel == 2);
    label254(b.labelX, b.labelY - 1, buttons254[i], !i && !historyN ? 0x686868 : 0x101010);
}
static void render254(mdi240 *m)
{
    panel159_wire *p = &m->panel;
    m->count = m->used = 0;
    m->run.action = 0;
    p->mode = p->help = p->fields[0][0] = 0;
    p->adapter = (uint32_t)(uintptr_t)screen;
    p->focus = !!(heldLink || pressed || drag || splitDrag258 || down258 || thumbDrag258);
    p->available = 4 + (23 << 16);
    p->selected = W - 4 + ((H - 4) << 16);
    m->items[m->count++] = (draw240){4, 23, W - 8, H - 27, 0, 3};
    clipTop = 23;
    clipBottom = H - 4;
    clipRight = W - 4;
    fill254(4, 23, W - 8, H - 27, 0xc0c0c0);
    if (W < 310 || H < 200)
    {
        label254(10, 34, "Enlarge the Help window.", 0);
        return;
    }
    for (int i = 0; i < 4; i++)
        drawButton254(i);
    if (page254 >= 0)
        label254(311, 31, title258(id254(page254)), 0x000080);
    bevel254(5, 59, W - 10, H - 83, 1);
    pageDraw254();
    drawTree258();
    int x = W - 23, len, range, thumb = track254(&len, &range);
    fill254(x, 61, 17, H - 87, 0xe0e0e0);
    for (int k = 0; k < 2; k++)
    {
        int y = k ? H - 43 : 61;
        bevel254(x, y, 17, 17, 0);
        for (int i = 0; i < 5; i++)
            fill254(x + 8 - i, y + (k ? 10 - i : 6 + i), 1 + i * 2, 1, 0x151515);
    }
    bevel254(x, thumb, 17, len, 0);
    label254(11, H - 24, notice254 ? notice254 : source254, notice254 ? 0x920000 : 0x303030);
    if (modal)
    {
        int w = min254(W - 22, 510), x = (W - w) / 2, y = H / 2 - 59;
        fill254(x + 4, y + 4, w, 110, 0x555555);
        bevel254(x, y, w, 110, 0);
        fill254(x + 3, y + 3, w - 6, 21, 0x000080);
        label254(x + 9, y + 4, "Open help catalog  (.MO)", 0xffffff);
        bevel254(x + 12, y + 34, w - 24, 27, 1);
        fill254(x + 14, y + 36, w - 28, 23, all254 ? 0x000080 : 0xffffff);
        int start = max254(0, (int)length(filename) - (w - 38) / 10);
        label254(x + 18, y + 37, filename + start, all254 ? 0xffffff : 0);
        drawButton254(4);
        drawButton254(5);
    }
}
static void load254(const char *file)
{
    int id = openBook254(file);
    if (id >= 0)
    {
        modal = historyN = 0;
        page254 = id;
        int ready = buildTree258();
        setPage254(id, 0);
        if (!ready)
            notice254 = "Invalid index.toc or insufficient memory";
    }
}
static void action254(int i)
{
    if (i == 0 && historyN)
    {
        History254 h = history254[--historyN];
        setPage254(h.page, h.offset);
        sync258();
    }
    else if (i == 1 && page254 >= 0)
    {
        follow254("index");
        sync258();
    }
    else if (i == 2)
    {
        copy(filename, sizeof filename, *source254 ? source254 : "C:/HELP.MO");
        all254 = modal = 1;
    }
    else if (i == 3)
        load254(*source254 ? source254 : cd254);
    else if (i == 4)
        load254(filename);
    else if (i == 5)
        modal = 0;
}
static void key254(unsigned c, unsigned sc)
{
    if (modal)
    {
        if (c == 27)
            modal = 0;
        else if (c == 13)
            action254(4);
        else if (c == 1)
            all254 = 1;
        else if (c == 8 || sc == 83 || (c >= 32 && c < 127))
        {
            int n = all254 ? 0 : (int)length(filename);
            if (c == 8 || sc == 83)
                n = max254(0, n - 1);
            else if (n < (int)sizeof filename - 1)
                filename[n++] = c;
            filename[n] = 0;
            all254 = 0;
        }
        return;
    }
    if (pane258 && treeKey258(c, sc))
        return;
    int step = viewHeight254() - 20;
    if (c == 15)
        action254(2);
    else if (sc == 63)
        action254(3);
    else if (c == 8 || sc == 75)
        action254(0);
    else if (sc == 59)
        action254(1);
    else if (sc == 72)
        scroll254 -= 24;
    else if (sc == 80)
        scroll254 += 24;
    else if (sc == 73)
        scroll254 -= step;
    else if (sc == 81)
        scroll254 += step;
    else if (sc == 71)
        scroll254 = 0;
    else if (sc == 79)
        scroll254 = maxScroll254();
}
static int hit254(int x, int y)
{
    if (y < 61 || y >= H - 26 || x < 6 + pane258 || x >= W - 24)
        return 0;
    y += scroll254 - 61;
    for (int i = 0; i < count254; i++)
    {
        Node254 *n = &nodes[i];
        if (n->link && x >= n->x && x < n->x + n->w && y >= n->y && y < n->y + n->h)
            return n->link;
    }
    return 0;
}
static void mouse254(int op, int x, int y)
{
    int size, range, thumb = track254(&size, &range);
    if (x == -32768)
    {
        drag = heldLink = pressed = 0;
        down258 = splitDrag258 = thumbDrag258 = 0;
        press254 = (tv_press242){0};
        return;
    }
    if (!modal && pane258 && treeMouse258(op, x, y))
        return;
    if (op == MDI_DOWN)
    {
        for (int i = modal ? 4 : 0; i < (modal ? 6 : 4); i++)
        {
            press254.bounds = buttonRect254(i);
            TButtonEvent242(&press254, op, x, y);
            if (press254.held)
            {
                pressed = i + 1;
                return;
            }
        }
        if (modal)
        {
            all254 = 0;
            return;
        }
        if (x >= W - 23 && y >= 61 && y < H - 26)
        {
            if (y < 78)
                scroll254 -= 24;
            else if (y >= H - 43)
                scroll254 += 24;
            else if (y < thumb)
                scroll254 -= viewHeight254();
            else if (y >= thumb + size)
                scroll254 += viewHeight254();
            else
                drag = 1 + y - thumb;
        }
        else
            heldLink = hit254(x, y);
    }
    else if (pressed)
    {
        int i = pressed - 1;
        if (TButtonEvent242(&press254, op, x, y))
            action254(i);
        if (op == MDI_UP)
            pressed = 0;
    }
    else if (drag)
    {
        int pos = limit(y - 77 - drag, 0, range);
        scroll254 = (unsigned)pos * maxScroll254() / max254(1, range);
        if (op == MDI_UP)
            drag = 0;
    }
    else if (heldLink)
    {
        if (heldLink != hit254(x, y))
            heldLink = 0;
        else if (op == MDI_UP)
        {
            int id = heldLink;
            heldLink = 0;
            follow254(links254[id - 1]);
            sync258();
        }
    }
}
uint32_t panel_entry159(panel159_wire *p)
{
    if (!p || p->version != PANEL159_ABI || p->kind != HELP254)
        return 1;
    /* The desktop sends its caption close request as a reserved pointer value. */
    if (p->op == MDI_DOWN && p->a == ~0u)
    {
        if (modal)
        {
            modal = pressed = heldLink = drag = 0;
            render254((mdi240 *)p);
        }
        else
        {
            p->mode = 1;
            p->focus = 0;
            p->fields[0][0] = 1;
            ((mdi240 *)p)->count = ((mdi240 *)p)->used = 0;
            ((mdi240 *)p)->run.action = 0;
        }
        return 0;
    }
    if (!p->op)
    {
        nodes = ALLOC247(MAX_NODES254 * sizeof *nodes);
        if (!nodes)
            return 1;
        load254("C:/HELP.MO");
        if (page254 < 0)
            load254(cd254);
    }
    else if (p->op == 1)
    {
        W = limit(p->a, 10, REDE_DESKTOP_WIDTH);
        H = limit(p->b, 30, REDE_DESKTOP_HEIGHT);
        screen=frame565_pixels(&expanded254,boot_screen254,W,H);
        if (!screen) return 1;
        drag = heldLink = pressed = 0;
        down258 = splitDrag258 = thumbDrag258 = 0;
        if (topicsN258)
            pane258 = paneSize258();
        top258 = limit(top258, 0, lastTop258());
        layout254();
    }
    else if (p->op == MDI_KEY)
        key254(p->a, p->b & 255);
    else if (p->op == MDI_WHEEL)
    {
        if (!modal && treeFocus258)
            top258 = limit(top258 - limit((int)p->a, -32, 32) * 3, 0, lastTop258());
        else if (!modal)
            scroll254 -= limit((int)p->a, -32, 32) * 48;
    }
    else if (W >= 310 && H >= 200)
        mouse254(p->op, (int16_t)p->a, (int16_t)(p->a >> 16));
    scroll254 = limit(scroll254, 0, maxScroll254());
    render254((mdi240 *)p);
    return 0;
}
