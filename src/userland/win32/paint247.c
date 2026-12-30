/* PAINT.EXE owns the artwork. USER32 renders the controls and publishes dirty RGB565 rectangles. */
#include "mdi240.h"
#include "project240.h"
#include "codec247.h"
static char message[96];
static void status(const char *s)
{
    copy(message, sizeof message, s);
}
#ifdef REDE_LEGACY_FILE_PICKER_TEST
#include "../tvision/buttons242.h"
#include "../wdm/menu243.h"
#else
#include "hosted359.h"
enum { FACE=0xc618, WHITE=0xffff, NAVY=0x0010 };
static REDE_HWND paint_window385;
static void artwork_damage385(int,int,int,int);
static void view_damage385(void);
static void paint_prompt385(int);
static void accept247(void);
#endif
enum
{
    BLACK = 0,
    GRAY = 0x8410,
    CX = 91,
    CY = 53
};
static int W = 748, H = 522, iw, ih, zoom = 1, ox, oy, vw, vh, tool = 6, pen = 1, dirty, grid,
           solid;
#ifdef REDE_LEGACY_FILE_PICKER_TEST
static int menu = -1;
#endif
static int dialog, after, all, hold, sx, sy, lx, ly, tx, ty, poly, curve, canUndo,
           canRedo, oldDirty;
static int sel, ax, ay, bx, by, clipw, cliph, clippedFree;
static int freeX[512], freeY[512], freeCount;
static unsigned fg = 0xff000000, bg = 0xffffffff, random247 = 1;
static unsigned *pic, *undoPic, *clipPic;
static byte247 *raw, *encoded;
static char disk250 = 'C';
static unsigned ticket250;
static int original = -1, protectOriginal, snapshotSize250;
static char path[PATH241], name[13], cdTitle251[64], cdPath364[256];
static unsigned short boot_screen247[800 * 600];
static unsigned short *screen=boot_screen247;
static mdi240 *wire;
#ifndef REDE_LEGACY_FILE_PICKER_TEST
static REDE_RECT artwork_clip385={0,0,800,600};
#endif
static unsigned palette[28] = {0,        0x808080, 0x800000, 0x808000, 0x008000, 0x008080,
                               0x000080, 0x800080, 0x808040, 0x004040, 0x0080ff, 0x004080,
                               0x4000ff, 0x804000, 0xffffff, 0xc0c0c0, 0xff0000, 0xffff00,
                               0x00ff00, 0x00ffff, 0x0000ff, 0xff00ff, 0xffff80, 0x00ff80,
                               0x80ffff, 0x8080ff, 0xff0080, 0xff8040};
static int low(int a, int b)
{
    return a < b ? a : b;
}
static int high(int a, int b)
{
    return a > b ? a : b;
}
static unsigned rgba(unsigned c)
{
    return 0xff000000u | (c >> 16) | ((c & 255) << 16) | (c & 0xff00);
}
static unsigned short rgb(unsigned c)
{
    return ((c & 248) << 8) | ((c >> 5) & 2016) | ((c >> 19) & 31);
}
static int inside(int x, int y, int a, int b, int w, int h)
{
    return x >= a && x < a + w && y >= b && y < b + h;
}
static void rect(int x, int y, int w, int h, int color)
{
#ifdef REDE_LEGACY_FILE_PICKER_TEST
    struct {int left,top,right,bottom;} clip={0,0,W,H};
#else
    REDE_RECT clip=artwork_clip385;
#endif
    for (int j = high(y, clip.top); j < low(y + h, clip.bottom); j++)
        for (int i = high(x, clip.left); i < low(x + w, clip.right); i++)
            screen[j * W + i] = color;
}
static void edge(int x, int y, int w, int h, int c, int d)
{
    rect(x, y, w, 1, c);
    rect(x, y, 1, h, c);
    rect(x + w - 1, y, 1, h, d);
    rect(x, y + h - 1, w, 1, d);
}
static void bevel(int x, int y, int w, int h, int down)
{
    rect(x, y, w, h, FACE);
    edge(x, y, w, h, down ? GRAY : WHITE, down ? WHITE : BLACK);
    edge(x + 1, y + 1, w - 2, h - 2, down ? BLACK : FACE, down ? FACE : GRAY);
}
#ifdef REDE_LEGACY_FILE_PICKER_TEST
static void text(int x, int y, int w, const char *s, int color)
{
    unsigned n = length(s) + 1;
    if (x < 4 || y < 23 || y + 16 > H - 4 || x >= W - 4 || w < 1 || wire->used + n > MDI_TEXT ||
        wire->count >= MDI_COMMANDS)
        return;
    wire->items[wire->count++] = (draw240){x, y, low(w, W - 4 - x), 16, color, 4 + wire->used};
    copy(wire->text + wire->used, n, s);
    wire->used += n;
}
static void menu_text361(int x,int y,int w,const char *s,int color)
{
    unsigned before=wire->count;
    text(x,y,w,s,color);
    if (wire->count>before) wire->items[before].h=MDI_MENU_LINE361;
}

#endif

static void line(int x, int y, int u, int v, int size, unsigned c, int raster)
{
    int dx = abs(u - x), dy = -abs(v - y), h = x < u ? 1 : -1, k = y < v ? 1 : -1, e = dx + dy;
    for (;;)
    {
        if (raster)
            rect(x, y, size, size, c);
        else
            for (int j = y - size / 2; j <= y + (size - 1) / 2; j++)
                for (int i = x - size / 2; i <= x + (size - 1) / 2; i++)
                    if (inside(i, j, 0, 0, iw, ih))
                        pic[j * iw + i] = c;
        if (x == u && y == v)
            break;
        int t = e * 2;
        if (t >= dy)
        {
            e += dy;
            x += h;
        }
        if (t <= dx)
        {
            e += dx;
            y += k;
        }
    }
}
static void glyph(int x, int y, int t)
{
#define L(a, b, c, d) line(x + a, y + b, x + c, y + d, 2, BLACK, 1)
#define R(a, b, c, d, e) rect(x + a, y + b, c, d, e)
    for (int i = 0; i < 20; i += 4)
        if (t == 1)
        {
            R(i, 3, 2, 1, 0);
            R(i, 19, 2, 1, 0);
            R(0, i + 3, 1, 2, 0);
            R(19, i + 3, 1, 2, 0);
        }
    switch (t)
    {
    case 0:
        L(1, 12, 5, 4);
        L(5, 4, 11, 7);
        L(11, 7, 17, 2);
        L(17, 2, 19, 13);
        L(19, 13, 9, 16);
        L(9, 16, 6, 20);
        L(2, 13, 14, 9);
        break;
    case 2:
        for (int i = 0; i < 9; i++)
        {
            R(10 - i, 5 + i, 11, 7, 0);
            R(11 - i, 6 + i, 9, 5, 0xffac);
        }
        break;
    case 3:
        L(2, 9, 10, 1);
        L(10, 1, 19, 10);
        L(2, 9, 11, 18);
        L(11, 18, 19, 10);
        for (int i = 0; i < 8; i++)
        {
            R(7 + i, 9 + i, 10 - i, 2, 0x040f);
        }
        R(18, 10, 3, 11, 0x040f);
        break;
    case 4:
        L(1, 20, 16, 5);
        L(5, 19, 18, 6);
        L(11, 4, 18, 11);
        R(15, 1, 6, 6, NAVY);
        break;
    case 5:
        for (int j = -7; j <= 7; j++)
            for (int i = -7; i <= 7; i++)
            {
                int n = i * i + j * j;
                if (n >= 35 && n <= 53)
                    R(8 + i, 8 + j, 1, 1, 0);
            }
        line(x + 13, y + 13, x + 19, y + 19, 4, NAVY, 1);
        break;
    case 6:
        for (int i = 0; i < 6; i++)
            line(x + 2 + i, y + 16, x + 13 + i, y + 2, 1, (i == 0 || i == 5) ? 0 : 0xffe0, 1);
        L(1, 20, 2, 16);
        L(1, 20, 7, 16);
        L(13, 2, 18, 2);
        break;
    case 7:
        line(x + 8, y + 13, x + 17, y + 2, 4, 0, 1);
        line(x + 4, y + 17, x + 8, y + 12, 6, 0x8200, 1);
        L(1, 20, 7, 19);
        break;
    case 8:
        R(10, 8, 7, 12, NAVY);
        R(10, 6, 6, 3, 0);
        for (int i = 0; i < 13; i++)
            R(i % 9, i * 7 % 14, 1, 1, 0);
        break;
    case 9:
        L(2, 19, 10, 2);
        L(10, 2, 18, 19);
        L(6, 12, 14, 12);
        L(1, 19, 6, 19);
        L(15, 19, 20, 19);
        break;
    case 10:
        L(1, 1, 19, 19);
        break;
    case 11:
        L(6, 20, 13, 15);
        L(13, 15, 7, 8);
        L(7, 8, 14, 2);
        break;
    case 12:
        edge(x + 1, y + 3, 20, 15, 0, 0);
        edge(x + 2, y + 4, 18, 13, 0, 0);
        break;
    case 13:
        L(1, 17, 5, 2);
        L(5, 2, 19, 7);
        L(19, 7, 11, 11);
        L(11, 11, 17, 18);
        L(17, 18, 1, 17);
        break;
    case 14:
        for (int i = -10; i <= 10; i++)
            for (int j = -7; j <= 7; j++)
            {
                int k = i * i * 49 + j * j * 100;
                if (k > 3300 && k <= 5000)
                    R(10 + i, 10 + j, 1, 1, 0);
            }
        break;
    case 15:
        L(4, 3, 16, 3);
        L(4, 18, 16, 18);
        L(1, 6, 1, 15);
        L(19, 6, 19, 15);
        L(1, 6, 4, 3);
        L(16, 3, 19, 6);
        L(1, 15, 4, 18);
        L(16, 18, 19, 15);
        break;
    }
#undef R
#undef L
}
static void bounds(void)
{
    vw = high(1, W - CX - 26);
    vh = high(1, H - CY - 114);
    ox = limit(ox, 0, high(0, iw * zoom - vw));
    oy = limit(oy, 0, high(0, ih * zoom - vh));
}
#ifdef REDE_LEGACY_FILE_PICKER_TEST
static void bar(int vertical)
{
    int n = vertical ? vh : vw, x = vertical ? CX + vw : CX, y = vertical ? CY : CY + vh;
    int total = zoom * (vertical ? ih : iw), pos = vertical ? oy : ox;
    if (n < 50)
        return;
    rect(x, y, vertical ? 19 : n, vertical ? n : 19, 0xdedb);
    for (int j = 0; j < 2; j++)
    {
        int a = x + (vertical ? 0 : j * (n - 19)), b = y + (vertical ? j * (n - 19) : 0);
        bevel(a, b, 19, 19, 0);
        for (int k = 0; k < 6; k++)
        {
            int u = j ? 12 - k : 6 + k;
            if (vertical)
                rect(a + 9 - k, b + u, 1 + 2 * k, 1, 0);
            else
                rect(a + u, b + 9 - k, 1, 1 + 2 * k, 0);
        }
    }
    int sz = limit((n - 38) * n / high(1, total), 12, n - 38),
        off = 19 + (n - 38 - sz) * pos / high(1, total - n);
    bevel(x + (vertical ? 0 : off), y + (vertical ? off : 0), vertical ? 19 : sz,
          vertical ? sz : 19, 0);
}
#endif
static void history(void)
{
    memcpy(undoPic, pic, iw * ih * 4);
    oldDirty = dirty;
    dirty = canUndo = 1;
    canRedo = 0;
}
static void swap247(int redo)
{
    if (redo ? !canRedo : !canUndo)
        return;
    unsigned *t = pic;
    pic = undoPic;
    undoPic = t;
    int d = dirty;
    dirty = oldDirty;
    oldDirty = d;
    canUndo = redo;
    canRedo = !redo;
    poly = curve = 0;
}
static void reset247(void)
{
    zoom = 1;
    ox = oy = sel = hold = curve = poly = canUndo = canRedo = 0;
    tx = ty = 0;
    bounds();
#ifndef REDE_LEGACY_FILE_PICKER_TEST
    view_damage385();
#endif
}
static void blank(int w, int h)
{
    iw = w;
    ih = h;
    for (int i = 0; i < w * h; i++)
        pic[i] = 0xffffffffu;
    reset247();
    path[0] = cdTitle251[0] = cdPath364[0] = 0;
    disk250 = 'C';
    ticket250 = 0;
    dirty = 0;
    original = -1;
    snapshotSize250 = 0;
    protectOriginal = 0;
    status("For Help, click Help Topics on the Help Menu.");
}
#include "paint_io250.h"
/* CD paths use ISO names, while C: and removable volumes use packed 8.3
   names. Never pass a CD path to the FAT writer or the project link. */
static int fetchCD251(const char *file)
{
    rede_cd56 r = {0};
    r.version = REDE54_ABI;
    r.op = R56_STAT;
    if (length(file) >= sizeof r.path)
        return -1;
    copy(r.path, sizeof r.path, file);
    if (RedeCdStat(&r) || (r.attr & 16) || !r.size || r.size > FILE_MAX247)
        return -1;
    unsigned size = r.size;
    for (unsigned off = 0; off < size;)
    {
        unsigned n = low(REDE54_IO, size - off);
        r.op = R56_READ;
        r.offset = off;
        r.length = n;
        r.buffer = (uint32_t)(uintptr_t)(encoded + off);
        if (RedeCdRead(&r) || r.result != n)
            return -1;
        off += n;
    }
    return (int)size;
}
static int load251(const char *file, char drive, unsigned generation, int sample)
{
    int w, h, cd = drive == 'D';
    int n = cd ? fetchCD251(file) : fetch250(drive, generation, file, encoded);
    int local = !cd && n >= 0;
    if (sample && n < 0 && drive == 'C' && equal(file, fatnames[5]))
        n = read_named241(5, file, encoded, FILE_MAX247, &local);
    if (n <= 0)
    {
        status("Cannot read picture. Check name, drive and file size.");
        return 0;
    }
    unsigned *img = decode247(encoded, n, &w, &h);
    if (!img)
    {
        status("Cannot open picture. Check type, size (800 x 600) and file.");
        return 0;
    }
    memcpy(pic, img, w * h * 4);
    FREE247(img);
    memcpy(raw, encoded, n);
    snapshotSize250 = n;
    disk250 = cd ? 'C' : drive;
    ticket250 = cd ? 0 : generation;
    original = local ? n : -1;
    protectOriginal = local && (leaf241(file)[8] == 'G' || leaf241(file)[8] == 'I');
    iw = w;
    ih = h;
    copy(path, PATH241, cd ? "" : file);
    copy(cdTitle251, sizeof cdTitle251, cd ? leaf241(file) : "");
    copy(cdPath364,sizeof cdPath364,cd?file:"");
    dirty = 0;
    reset247();
    status(cd ? "Opened from CD-ROM. Use Save As to save a copy."
           : equal(leaf241(path) + 8, "GIF")
               ? "GIF: editing first frame. Save As keeps the original."
               : "Picture opened.");
    return 1;
}
static int encode_picture364(const char *ext,int *scaled)
{
    int w = iw, h = ih;
    unsigned *source = pic, *tmp = 0;
    if (ext[0] == 'I' && (iw > 256 || ih > 256))
    {
        w = high(1, iw * 256 / high(iw, ih));
        h = high(1, ih * 256 / high(iw, ih));
        tmp = ALLOC247(w * h * 4);
        if (!tmp)
        {
            status("Not enough memory to scale the icon.");
            return 0;
        }
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                tmp[y * w + x] = pic[y * ih / h * iw + x * iw / w];
        source = tmp;
    }
    int n = encode247(ext, encoded, source, w, h);
    if (tmp)
        FREE247(tmp);
    if (!n)
    {
        status("Could not encode picture.");
        return 0;
    }
    *scaled=w!=iw || h!=ih;
    return n;
}

static void saved_picture364(const char *file,char drive,unsigned generation,int n,int scaled)
{
    memcpy(raw, encoded, n);
    original = snapshotSize250 = n;
    protectOriginal = 0;
    dirty = 0;
    oldDirty = 1;
    if (file != path)
        copy(path, PATH241, file);
    cdTitle251[0] = cdPath364[0] = 0;
    disk250 = drive;
    ticket250 = generation;
    if (drive == 'C')
        wire->run.action = RUN_LINK247;
    copy(wire->run.path, 96, path);
    char saved[112];
    path_text241(saved, sizeof saved, path);
    saved[0] = drive;
    status(scaled ? "Saved icon (scaled) " : "Saved ");
    append(message, sizeof message, saved);
}
static int write247(const char *file, char drive, unsigned generation, const byte247 *expected,
                    int previous)
{
    int same = drive == disk250 && generation == ticket250 && equal(file, path);
    if (!valid241(5, file))
    {
        status("Choose BMP, ICO, PNG, JPG or GIF.");
        return 0;
    }
    const char *ext = leaf241(file) + 8;
    if (same && protectOriginal)
    {
        status("Use Save As for GIF and ICO to preserve additional images.");
        return 0;
    }
    int scaled=0;
    int n=encode_picture364(ext,&scaled);
    if (!n || !store250(drive,generation,file,n,expected,previous)) return 0;
    saved_picture364(file,drive,generation,n,scaled);
    return 1;
}
static void fill247(int x, int y)
{
    unsigned old = pic[y * iw + x];
    if (old == fg)
        return;
    int *q = ALLOC247(iw * ih * 4);
    if (!q)
    {
        status("Out of memory.");
        return;
    }
    int n = 1;
    q[0] = y * iw + x;
    pic[q[0]] = fg;
    while (n)
    {
        int f = q[--n], near[4] = {f - 1, f + 1, f - iw, f + iw};
        for (int j = 0; j < 4; j++)
        {
            int u = near[j];
            if (u < 0 || u >= iw * ih || (j == 0 && f % iw == 0) || (j == 1 && u % iw == 0) ||
                pic[u] != old)
                continue;
            pic[u] = fg;
            q[n++] = u;
        }
    }
    FREE247(q);
}
static int inSelection(int x, int y)
{
    if (!sel || freeCount < 3)
        return 1;
    int in = 0;
    for (int i = 0, k = freeCount - 1; i < freeCount; k = i++)
        if ((freeY[i] > y) != (freeY[k] > y) &&
            x < (freeX[k] - freeX[i]) * (y - freeY[i]) / (freeY[k] - freeY[i]) + freeX[i])
            in = !in;
    return in;
}
static void clipboard247(int op)
{
    int a = sel ? ax : 0, b = sel ? ay : 0, w = sel ? bx - ax + 1 : iw, h = sel ? by - ay + 1 : ih;
    if (op == 3 || op == 24)
    {
        clipw = w;
        cliph = h;
        clippedFree = freeCount >= 3 && sel;
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
                clipPic[j * w + i] = inSelection(i + a, j + b) ? pic[(b + j) * iw + a + i] : 0;
        if (op == 3)
        {
            status("Selection copied.");
            return;
        }
    }
    if (op == 22)
    {
        if (!clipw)
            return;
        history();
        a = sel ? ax : limit(tx, 0, high(0, iw - clipw));
        b = sel ? ay : limit(ty, 0, high(0, ih - cliph));
        w = low(clipw, iw - a);
        h = low(cliph, ih - b);
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
                if (!clippedFree || clipPic[j * clipw + i])
                    pic[(b + j) * iw + a + i] = clipPic[j * clipw + i];
        sel = 1;
        freeCount = 0;
        ax = a;
        ay = b;
        bx = a + w - 1;
        by = b + h - 1;
        return;
    }
    history();
    for (int j = b; j < b + h; j++)
        for (int i = a; i < a + w; i++)
            if (inSelection(i, j))
                pic[j * iw + i] = bg;
    sel = 0;
}
static int shape_inset(int j, int a, int b, int c, int d, int r)
{
    if (tool == 14 && b != d)
    {
        int q = (2 * j - b - d) * 1024 / (d - b);
        int m = 0, n = 1025;
        while (n - m > 1)
        {
            int k = (m + n) / 2;
            if (k * k + q * q <= 1048576)
                m = k;
            else
                n = k;
        }
        return (c - a) * (1024 - m) / 2048;
    }
    if (tool == 15)
    {
        int inset = 0, v = high(0, r - low(j - b, d - j));
        while ((r - inset) * (r - inset) + v * v > r * r)
            inset++;
        return inset;
    }
    return 0;
}
static void shape247(int x, int y)
{
    int a = low(x, sx), b = low(y, sy), c = high(x, sx), d = high(y, sy);
    if (tool == 10 || tool == 13 || (tool == 11 && !curve))
    {
        line(sx, sy, x, y, pen, fg, 0);
        return;
    }
    if (tool == 11)
    {
        int px = sx, py = sy;
        for (int t = 1; t <= 128; t++)
        {
            int u = 128 - t;
            int xx = (u * u * sx + 2 * u * t * x + t * t * tx) / 16384,
                yy = (u * u * sy + 2 * u * t * y + t * t * ty) / 16384;
            line(px, py, xx, yy, pen, fg, 0);
            px = xx;
            py = yy;
        }
        return;
    }
    int r = low(10, low(c - a, d - b) / 3), prevL = 0, prevR = 0;
    if (solid)
        for (int j = b; j <= d; j++)
        {
            int inset = shape_inset(j, a, b, c, d, r);
            line(a + inset, j, c - inset, j, 1, bg, 0);
        }
    for (int j = b; j <= d; j++)
    {
        int inset = shape_inset(j, a, b, c, d, r);
        int l = a + inset, u = c - inset;
        if (j == b || j == d)
            line(l, j, u, j, pen, fg, 0);
        if (j > b)
        {
            line(prevL, j - 1, l, j, pen, fg, 0);
            line(prevR, j - 1, u, j, pen, fg, 0);
        }
        prevL = l;
        prevR = u;
    }
}
static void stroke247(int x, int y, int op)
{
    if (op == MDI_DOWN)
    {
        hold = 1;
        if (tool == 4)
        {
            fg = pic[y * iw + x];
            hold = 0;
            return;
        }
        if (tool == 5)
        {
            zoom = zoom == 8 ? 1 : zoom * 2;
            ox = x * zoom - vw / 2;
            oy = y * zoom - vh / 2;
            bounds();
            hold = 0;
            return;
        }
        if (tool == 9)
        {
            tx = x;
            ty = y;
            hold = 0;
            status("Type text. Enter starts a new line.");
            return;
        }
        if (tool != 11 || !curve)
        {
            sx = lx = x;
            sy = ly = y;
            if (tool == 13 && poly)
            {
                sx = lx = tx;
                sy = ly = ty;
            }
            if (tool > 1)
            {
                history();
                sel = 0;
            }
        }
        if (tool == 3)
        {
            fill247(x, y);
            hold = 0;
            return;
        }
        if (tool < 2)
        {
            freeCount = 0;
            sel = 1;
            ax = bx = x;
            ay = by = y;
        }
    }
    if (tool < 2)
    {
        if (tool == 0 && freeCount < 512)
        {
            freeX[freeCount] = x;
            freeY[freeCount++] = y;
        }
        ax = low(tool ? sx : ax, x);
        ay = low(tool ? sy : ay, y);
        bx = high(tool ? sx : bx, x);
        by = high(tool ? sy : by, y);
    }
    else if (tool == 8)
    {
        for (int i = 0; i < 36; i++)
        {
            random247 = random247 * 1664525u + 1013904223u;
            int u = x + (int)(random247 >> 28) - 8, v = y + (int)((random247 >> 20) & 15) - 8;
            if (inside(u, v, 0, 0, iw, ih))
                pic[v * iw + u] = fg;
        }
    }
    else if (tool >= 10)
    {
        memcpy(pic, undoPic, iw * ih * 4);
        shape247(x, y);
        if (op == MDI_UP)
        {
            if (tool == 11)
                curve = !curve;
            if (tool == 13)
                poly = 1;
            tx = x;
            ty = y;
        }
    }
    else
        line(lx, ly, x, y, tool == 2 ? 10 : tool == 7 ? pen + 4 : pen, tool == 2 ? bg : fg, 0);
    lx = x;
    ly = y;
    if (op == MDI_UP)
        hold = 0;
}
static void type247(int c)
{
    static const byte247 font[][5] = {
        {62, 81, 73, 69, 62},   {0, 66, 127, 64, 0},   {66, 97, 81, 73, 70},  {33, 65, 69, 75, 49},
        {24, 20, 18, 127, 16},  {39, 69, 69, 69, 57},  {60, 74, 73, 73, 48},  {1, 113, 9, 5, 3},
        {54, 73, 73, 73, 54},   {6, 73, 73, 41, 30},   {126, 9, 9, 9, 126},   {127, 73, 73, 73, 54},
        {62, 65, 65, 65, 34},   {127, 65, 65, 34, 28}, {127, 73, 73, 73, 65}, {127, 9, 9, 9, 1},
        {62, 65, 73, 73, 122},  {127, 8, 8, 8, 127},   {0, 65, 127, 65, 0},   {32, 64, 65, 63, 1},
        {127, 8, 20, 34, 65},   {127, 64, 64, 64, 64}, {127, 2, 12, 2, 127},  {127, 4, 8, 16, 127},
        {62, 65, 65, 65, 62},   {127, 9, 9, 9, 6},     {62, 65, 81, 33, 94},  {127, 9, 25, 41, 70},
        {70, 73, 73, 73, 49},   {1, 1, 127, 1, 1},     {63, 64, 64, 64, 63},  {31, 32, 64, 32, 31},
        {127, 32, 24, 32, 127}, {99, 20, 8, 20, 99},   {3, 4, 120, 4, 3},     {97, 81, 73, 69, 67},
        {0, 0, 96, 0, 0},       {0, 0, 95, 0, 0},      {8, 8, 8, 8, 8},       {2, 1, 81, 9, 6}};
    if (c == 13)
    {
        tx = 0;
        ty += 16;
        return;
    }
    if (c < ' ' || c > 126)
        return;
    if (c >= 'a' && c <= 'z')
        c -= 32;
    int k = c >= 'A' && c <= 'Z'   ? c - 'A' + 10
            : c >= '0' && c <= '9' ? c - '0'
            : c == '.'             ? 36
            : c == '!'             ? 37
            : c == '-'             ? 38
                                   : 39;
    if (c != ' ')
    {
        history();
        for (int j = 0; j < 7; j++)
            for (int i = 0; i < 5; i++)
                if (font[k][i] & (1 << j))
                    line(tx + 2 * i, ty + 2 * j, tx + 2 * i, ty + 2 * j, 2, fg, 0);
    }
    tx = low(iw, tx + 12);
}
static const char *heads[] = {"File", "Edit", "View", "Image", "Options", "Help"};
#ifdef REDE_LEGACY_FILE_PICKER_TEST
static const int hx[] = {7, 55, 104, 161, 224, 299, 353};
#endif
/* Independent label and accelerator columns, also used for keyboard navigation. */
typedef struct
{
    const char *label, *key;
} paintRow251;
static const paintRow251 rows[6][8] = {
    {{"New", "Ctrl+N"},
     {"Open ...", "Ctrl+O"},
     {"Save", "Ctrl+S"},
     {"Save As ...", "Ctrl+Shift+S"},
     {"Exit", 0}},
    {{"Undo", "Ctrl+Z"},
     {"Redo", "Ctrl+Y"},
     {"Cut", "Ctrl+X"},
     {"Copy", "Ctrl+C"},
     {"Paste", "Ctrl+V"},
     {"Select All", "Ctrl+A"},
     {"Clear selection", "Del"}},
    {{"Actual Size", 0}, {"Zoom In", 0}, {"Zoom Out", 0}, {"Show Grid", 0}},
    {{"Flip Horizontal", 0},
     {"Flip Vertical", 0},
     {"Invert Colors", 0},
     {"Clear Image", 0},
     {"Attributes ...", 0}},
    {{"Outline", 0}, {"Filled shapes", 0}, {"Swap colors", 0}, {"Reset colors", 0}},
    {{"Help Topics", "F1"}, {"About Paint ...", 0}}};
static int rowCount251(int m)
{
    int k = 0;
    while (k < 8 && rows[m][k].label)
        k++;
    return k;
}
#ifdef REDE_LEGACY_FILE_PICKER_TEST
enum
{
    MENU_KEY251 = 134 + WDM_POPUP_ICON361,
    MENU_ROW251 = 22
};
static tv_rect dropdown251(int m)
{
    int w = (m < 2 ? 236 : 176) + WDM_POPUP_ICON361;
    return (tv_rect){low(hx[m], W - w - 8), 44, w, 6 + rowCount251(m) * MENU_ROW251};
}
#endif
static const char *tools247[] = {"Free selection", "Select",    "Eraser",  "Fill",
                                 "Pick color",     "Magnifier", "Pencil",  "Brush",
                                 "Airbrush",       "Text",      "Line",    "Curve",
                                 "Rectangle",      "Polygon",   "Ellipse", "Rounded rectangle"};
#ifdef REDE_LEGACY_FILE_PICKER_TEST
static int hot = -1;
static void drawMenu251(void);
static int D(int d)
{
    return d == 5 ? 206 : 151;
}
static int dw(void)
{
    return low(394, W - 12);
}
static struct
{
    int x, y, drag, offX, offY;
    tv_press242 ok;
} about254;
static void openAbout254(void)
{
    dialog = 6;
    memset(&about254, 0, sizeof about254);
    about254.x = (W - dw()) / 2;
    about254.y = (H - D(6)) / 2;
}
static void fitAbout254(void)
{
    about254.x = limit(about254.x, 4, W - dw() - 6);
    about254.y = limit(about254.y, 23, H - D(6) - 8);
    about254.ok.bounds = (tv_rect){about254.x + (dw() - 94) / 2, about254.y + D(6) - 37, 94, 26};
}
static void aboutInput254(int op, int x, int y, int right)
{
    fitAbout254();
    if (x == -32768 || right)
    {
        about254.drag = about254.ok.held = about254.ok.armed = 0;
        return;
    }
    if (op == MDI_DOWN && inside(x, y, about254.x + 3, about254.y + 3, dw() - 6, 21))
    {
        about254.drag = 1;
        about254.offX = x - about254.x;
        about254.offY = y - about254.y;
    }
    if (about254.drag)
    {
        about254.x = x - about254.offX;
        about254.y = y - about254.offY;
        fitAbout254();
        if (op == MDI_UP)
            about254.drag = 0;
    }
    else if (TButtonEvent242(&about254.ok, op, x, y))
        dialog = 0;
}
static int dx(void)
{
    return (W - dw()) / 2;
}
static int dy(void)
{
    return high(26, (H - D(dialog)) / 2);
}
static void panelButton(int a, int y, int w, const char *label)
{
    bevel(a, y, w, 26, 0);
    text(a + 9, y + 5, w - 12, label, 0);
}
static void prompt(void);
#endif
#include "savefile250.h"
#ifdef REDE_LEGACY_FILE_PICKER_TEST
static void prompt(void)
{
    int x = dx(), y = dy(), w = dw(), h = D(dialog), b = y + h - 37;
    const char *captions[] = {
        "", "Save changes", "", "Save File", "Image attributes", "Help Topics", "About Paint"};
    if (dialog == 6)
    {
        fitAbout254();
        x = about254.x;
        y = about254.y;
        tv_button242 btn;
        tv_rect a = about254.ok.bounds;
        TButtonCreate242(&btn, a.x, a.y, a.w, a.h, 2, about254.ok.armed);
        ink250(x + 3, y + 3, w, h, GRAY);
        box250(x, y, w, h, FACE, 1);
        ink250(x + 3, y + 3, w - 6, 21, NAVY);
        text(x + 10, y + 5, w - 20, captions[6], WHITE);
        text(x + 16, y + 39, w - 32, "Paint  |  ReactOS DE Stage 254", NAVY);
        text(x + 16, y + 67, w - 32, "PE32   BMP, ICO, PNG, JPG and GIF   |   stb", 0);
        box250(a.x, a.y, a.w, a.h, FACE, btn.bevel);
        text(btn.labelX, btn.labelY, 32, "OK", BLACK);
        wire->panel.focus = about254.drag || about254.ok.held;
        return;
    }
    rect(x + 4, y + 4, w, h, GRAY);
    bevel(x, y, w, h, 0);
    rect(x + 3, y + 3, w - 6, 21, NAVY);
    text(x + 10, y + 5, w - 20, captions[dialog], WHITE);
    if (dialog == 4)
    {
        text(x + 14, y + 34, w - 28, "Width x height in pixels    (max. 800 x 600)", 0);
        bevel(x + 14, y + 59, w - 28, 27, 1);
        rect(x + 16, y + 61, w - 32, 23, WHITE);
        if (all)
            rect(x + 18, y + 63, 100, 19, NAVY);
        text(x + 21, y + 65, w - 48, name, all ? WHITE : 0);
        if (!all)
            rect(x + 22 + length(name) * 7, y + 65, 1, 16, 0);
    }
    else if (dialog == 1)
    {
        text(x + 14, y + 43, w - 28, "Save the picture before continuing?", 0);
        panelButton(x + 12, b, 97, "Discard");
    }
    panelButton(x + w - 204, b, 94, dialog == 1 ? "Save" : "OK");
    if (dialog < 5)
        panelButton(x + w - 102, b, 90, "Cancel");
}
static void canvas250(void)
{
    bounds();
    wire->count = wire->used = 0;
    char title[13];
    if (*path)
        short241(title, path);
    else
        copy(title, 13, "untitled");
    copy(wire->panel.status, 96, *cdTitle251 ? cdTitle251 : title);
    append(wire->panel.status, 96, dirty ? " * - Paint" : " - Paint");
    wire->panel.adapter = (uint32_t)(uintptr_t)screen;
    wire->panel.focus = hold != 0;
    wire->panel.help = menu >= 0 ? 1 : 0;
    wire->panel.available = 4 + (23 << 16);
    wire->panel.selected = (W - 4) + ((H - 4) << 16);
    if (W < 10 || H < 30)
        return;
    wire->items[wire->count++] = (draw240){4, 23, W - 8, H - 27, 0, 3};
    rect(4, 23, W - 8, H - 27, FACE);
    if (W < 356 || H < 348)
    {
        text(10, 33, W - 22, "Enlarge the Paint window to continue.", 0);
        return;
    }
#else
static void draw_artwork385(void)
{
    rect(4,24,W-8,H-28,FACE);
    if (W<356 || H<348) return;
#endif
    edge(5, 45, W - 10, H - 131, GRAY, WHITE);
    bevel(CX - 4, CY - 4, vw + 27, vh + 27, 1);
    rect(CX, CY, vw, vh, GRAY);
#ifndef REDE_LEGACY_FILE_PICKER_TEST
    int bottom=low(vh,artwork_clip385.bottom-CY), right=low(vw,artwork_clip385.right-CX);
    int top=high(0,artwork_clip385.top-CY), left=high(0,artwork_clip385.left-CX);
#else
    int bottom=vh,right=vw,top=0,left=0;
#endif
    for (int j = top; j < bottom && j + oy < ih * zoom; j++)
        for (int i = left; i < right && i + ox < iw * zoom; i++)
        {
            unsigned c = pic[(j + oy) / zoom * iw + (i + ox) / zoom];
            screen[(CY + j) * W + CX + i] =
                grid && zoom > 2 && ((i + ox) % zoom == 0 || (j + oy) % zoom == 0) ? GRAY
                : (c >> 24) < 128 ? (((i / 6 + j / 6) & 1) ? WHITE : FACE)
                                  : rgb(c);
        }
    if (sel)
    {
        int l = ax * zoom - ox, t = ay * zoom - oy, r = (bx + 1) * zoom - ox - 1,
            b = (by + 1) * zoom - oy - 1;
        for (int i = high(0, l); i <= low(vw - 1, r); i++)
            for (int j = 0; j < 2; j++)
            {
                int v = j ? b : t;
                if (v >= 0 && v < vh)
                    rect(CX + i, CY + v, 1, 1, i & 2 ? WHITE : 0);
            }
        for (int i = high(0, t); i <= low(vh - 1, b); i++)
            for (int j = 0; j < 2; j++)
            {
                int u = j ? r : l;
                if (u >= 0 && u < vw)
                    rect(CX + u, CY + i, 1, 1, i & 2 ? WHITE : 0);
            }
    }
#ifdef REDE_LEGACY_FILE_PICKER_TEST
    bar(0);
    bar(1);
#endif
    int step = limit((H - 144) / 8, 25, 34);
    for (int i = 0; i < 16; i++)
    {
        int a = 10 + i % 2 * 34, b = 48 + i / 2 * step, on = tool == i;
        bevel(a, b, 34, step, on);
        if (on)
            rect(a + 2, b + 2, 30, step - 4, 0xe71c);
        glyph(a + 6 + on, b + (step - 21) / 2 + on, i);
    }
    int yy = 52 + step * 8;
    if (H - yy > 133)
    {
        bevel(12, yy, 63, H - yy - 90, 1);
        for (int i = 0; i < 4; i++)
        {
            int y = yy + 5 + i * 14;
            if (y > H - 109)
                break;
            int on = pen == 1 + 2 * i;
            if (on)
                rect(17, y, 51, 13, NAVY);
            rect(23, y + 6 - i, 39, 1 + 2 * i, on ? WHITE : 0);
        }
    }
    int py = H - 78, sw = low(24, (W - 63) / 14);
    bevel(9, py, 43, 43, 1);
    bevel(25, py + 16, 23, 23, 0);
    rect(28, py + 19, 17, 17, rgb(bg));
    bevel(13, py + 4, 23, 23, 0);
    rect(16, py + 7, 17, 17, rgb(fg));
    for (int i = 0; i < 28; i++)
    {
        int x = 56 + i % 14 * sw, y = py + i / 14 * 22;
        bevel(x, y, sw, 22, 1);
        rect(x + 2, y + 2, sw - 4, 18, rgb(rgba(palette[i])));
    }
    edge(5, H - 30, W - 256, 24, GRAY, WHITE);
    edge(W - 250, H - 30, 132, 24, GRAY, WHITE);
    edge(W - 116, H - 30, 110, 24, GRAY, WHITE);
#ifdef REDE_LEGACY_FILE_PICKER_TEST
    text(10, H - 26, W - 267, message, 0);
    char v[40], n[12];
    digits(v, iw);
    append(v, 40, " x ");
    digits(n, ih);
    append(v, 40, n);
    append(v, 40, "    ");
    digits(n, zoom * 100);
    append(v, 40, n);
    append(v, 40, "%");
    text(W - 244, H - 26, 123, v, 0);
    text(W - 109, H - 26, 96, tools247[tool], 0);
    for (int i = 0; i < 6; i++)
        menu_text361(hx[i] + 6, 26, hx[i + 1] - hx[i] - 7, heads[i], BLACK);
    if (dialog && dialog != 3 && dialog != 6)
        prompt();
#endif
}
#ifdef REDE_LEGACY_FILE_PICKER_TEST
/* Commands overlay the cached RGB565 canvas. Even the unselected rows
   emit fills, so a change of highlight only damages the affected rows. */
static void drawMenu251(void)
{
    tv_rect a = dropdown251(menu);
    int x = a.x, y = a.y, w = a.w;
    ink250(hx[menu], 24, hx[menu + 1] - hx[menu], 20, NAVY);
    menu_text361(hx[menu] + 6, 26, hx[menu + 1] - hx[menu] - 7, heads[menu], WHITE);
    ink250(x + 3, y + 3, w, a.h, GRAY);
    box250(x, y, w, a.h, FACE, 1);
    for (int i = 0; i < rowCount251(menu); i++)
    {
        int top = y + 3 + i * MENU_ROW251, fgColor = i == hot ? WHITE : BLACK;
        const paintRow251 *r = &rows[menu][i];
        ink250(x + 3, top, w - 6, MENU_ROW251, i == hot ? NAVY : FACE);
        menu_text361(x+11+WDM_POPUP_ICON361,top+3,(r->key?MENU_KEY251:w)-18-WDM_POPUP_ICON361,r->label,fgColor);
        if (r->key)
            menu_text361(x + MENU_KEY251, top + 3, w - MENU_KEY251 - 7, r->key, fgColor);
    }
}
#endif

static void file247(int op)
{
    if ((op == 1 || op == 2 || op == 5) && dirty)
    {
        after = op;
#ifdef REDE_LEGACY_FILE_PICKER_TEST
        dialog = 1;
#else
        paint_prompt385(1);
#endif
        return;
    }
    if (op == 1)
        blank(640, 480);
    if (op == 2)
        begin250(1);
    if (op == 3 && *path && !protectOriginal)
    {
        queue250(path, disk250, ticket250, original);
        return;
    }
    if (op == 3 || op == 4)
        begin250(0);
    if (op == 5)
        wire->panel.mode = 1;
}
static void accept247(void)
{
    if (dialog == 1)
    {
        file247(3);
        return;
    }
    if (dialog == 4)
    {
        int x = 0, y = 0, i = 0;
        while (i < 4 && name[i] >= '0' && name[i] <= '9')
            x = 10 * x + name[i++] - 48;
        if (name[i] != 'X' && name[i] != 'x')
            return;
        i++;
        while (i < 9 && name[i] >= '0' && name[i] <= '9')
            y = 10 * y + name[i++] - 48;
        if (name[i] || x < 1 || x > 800 || y < 1 || y > 600)
        {
            status("Use WIDTHxHEIGHT up to 800x600.");
            return;
        }
        for (int j = 0; j < y; j++)
            for (int k = 0; k < x; k++)
                undoPic[j * x + k] = j < ih && k < iw ? pic[j * iw + k] : bg;
        memcpy(pic, undoPic, x * y * 4);
        iw = x;
        ih = y;
        reset247();
        dirty = 1;
    }
    dialog = 0;
}
static void action247(int m, int r)
{
#ifdef REDE_LEGACY_FILE_PICKER_TEST
    menu = -1;
    if (m != 0 || (r != 1 && r != 3))
        prev250.live = 0;
#else
    if (m==1 || m==2 || (m==3 && r<4)) view_damage385();
#endif
    if (m == 0)
        file247(r + 1);
    if (m == 1)
    {
        if (r < 2)
            swap247(r);
        else if (r == 5)
        {
            sel = 1;
            freeCount = ax = ay = 0;
            bx = iw - 1;
            by = ih - 1;
        }
        else
            clipboard247(r == 2 ? 24 : r == 3 ? 3 : r == 4 ? 22 : 127);
    }
    if (m == 2)
    {
        if (r == 3)
            grid = !grid;
        else
        {
            zoom = r == 0 ? 1 : r == 1 ? low(8, zoom * 2) : high(1, zoom / 2);
            ox = oy = 0;
        }
    }
    if (m == 3)
    {
        if (r == 4)
        {
            char n[8];
            digits(name, iw);
            append(name, 13, "X");
            digits(n, ih);
            append(name, 13, n);
#ifdef REDE_LEGACY_FILE_PICKER_TEST
            dialog = 4;
            all = 1;
#else
            paint_prompt385(4);
#endif
            return;
        }
        history();
        for (int y = 0; y < ih; y++)
            for (int x = 0; x < iw; x++)
            {
                int i = y * iw + x;
                pic[i] = r == 0   ? undoPic[y * iw + iw - 1 - x]
                         : r == 1 ? undoPic[(ih - 1 - y) * iw + x]
                         : r == 2 ? undoPic[i] ^ 0xffffff
                                  : bg;
            }
    }
    if (m == 4)
    {
        if (r < 2)
            solid = r;
        else if (r == 2)
        {
            unsigned t = bg;
            bg = fg;
            fg = t;
        }
        else
        {
            fg = 0xff000000;
            bg = 0xffffffff;
        }
    }
    if (m == 5)
    {
        if (r)
#ifdef REDE_LEGACY_FILE_PICKER_TEST
            openAbout254();
#else
            paint_prompt385(6);
#endif
        else
            wire->run.action = RUN_HELP254;
    }
}
static void key247(unsigned c, int sc)
{
    if (c == 27)
    {
        if (hold == 1 && tool > 1 && canUndo)
            swap247(0);
#ifdef REDE_LEGACY_FILE_PICKER_TEST
        if (menu >= 0)
        {
            menu = -1;
            return;
        }
        menu = -1;
#else
        if (hold || sel) view_damage385();
#endif
        hold = sel = curve = poly = dialog = after = 0;
        return;
    }
    if (dialog)
    {
        if (c == 13)
        {
            accept247();
            return;
        }
        if (dialog == 4)
        {
            int n = length(name);
            if (c == 1)
            {
                all = 1;
                return;
            }
            if (c >= 'a' && c <= 'z')
                c -= 32;
            if (c == 8 || sc == 83)
            {
                name[all ? 0 : high(0, n - 1)] = 0;
                all = 0;
            }
            else if (legal241(c) || c == '.')
            {
                if (all)
                    n = 0;
                all = 0;
                if (n < 12)
                {
                    name[n++] = c;
                    name[n] = 0;
                }
            }
        }
        return;
    }
#ifdef REDE_LEGACY_FILE_PICKER_TEST
    if (sc == 0x44)
    {
        menu = menu < 0 ? 0 : -1;
        hot = 0;
        return;
    }
    if (menu >= 0 && (c == 1 || c == 3 || c == 14 || c == 15 || c == 19 || c == 22 || c == 24 ||
                      c == 25 || c == 26 || sc == 59 || sc == 83))
    {
        menu = -1;
        prev250.live = 0;
    }
    if (menu >= 0)
    {
        if (sc == 0x4b || sc == 0x4d)
        {
            menu = (menu + (sc == 0x4d ? 1 : 5)) % 6;
            hot = 0;
        }
        int n = rowCount251(menu);
        if (sc == 0x48 || sc == 0x50)
            hot = hot < 0 ? (sc == 0x48 ? n - 1 : 0) : (hot + n + (sc == 0x48 ? -1 : 1)) % n;
        if (c == 13 && hot >= 0)
            action247(menu, hot);
        return;
    }
#endif
    if (c == 19 && (wire->panel.b & 0x800))
        file247(4);
    else if (sc == 59)
        wire->run.action = RUN_HELP254;
    else if (c == 14 || c == 15 || c == 19)
        file247(c == 14 ? 1 : c == 15 ? 2 : 3);
    else if (c == 26 || c == 25)
        action247(1,c==25);
    else if (c == 24 || c == 3 || c == 22 || sc == 83) {
#ifndef REDE_LEGACY_FILE_PICKER_TEST
        if (c!=3) view_damage385();
#endif
        clipboard247(sc == 83 ? 127 : c);
    }
    else if (c == 1)
        action247(1, 5);
    else if (sc == 0x48 || sc == 0x50)
        oy += sc == 0x48 ? -24 : 24;
    else if (sc == 0x4b || sc == 0x4d)
        ox += sc == 0x4b ? -24 : 24;
    else if (tool == 9) {
#ifndef REDE_LEGACY_FILE_PICKER_TEST
        artwork_damage385(CX+tx*zoom-ox,CY+ty*zoom-oy,12*zoom,16*zoom);
#endif
        type247(c);
    }
    else if (c == 13)
        poly = curve = 0;
}
static void pointer247(int x, int y, int op, int right)
{
#ifdef REDE_LEGACY_FILE_PICKER_TEST
    if (dialog == 6)
    {
        aboutInput254(op, x, y, right);
        return;
    }
    if (x == -32768 && y == -32768)
    {
        hold = 0;
        return;
    }
    if (dialog)
    {
        if (op != MDI_DOWN)
            return;
        int u = x - dx(), v = y - dy(), w = dw();
        if (inside(u, v, 0, D(dialog) - 37, w, 26))
        {
            if (u >= w - 102)
            {
                dialog = after = 0;
                return;
            }
            if (u >= w - 204)
            {
                accept247();
                return;
            }
            if (dialog == 1 && u >= 12 && u < 109)
            {
                int q = after;
                after = dialog = 0;
                int wasDirty = dirty;
                dirty = 0;
                file247(q);
                if (q == 2)
                    dirty = wasDirty; /* Cancel or a decode error keeps the old picture. */
            }
        }
        return;
    }
    if (hold >= 2)
    {
        int v = hold == 3, n = v ? vh : vw, pt = v ? y - CY : x - CX;
        int *pos = v ? &oy : &ox;
        int total = (v ? ih : iw) * zoom;
        if (pt < 19)
            *pos -= 24;
        else if (pt >= n - 19)
            *pos += 24;
        else
            *pos = (pt - 19) * high(0, total - n) / high(1, n - 38);
        if (op == MDI_UP || (op == MDI_DOWN && (pt < 19 || pt >= n - 19)))
            hold = 0;
        return;
    }
#endif
    int a = limit((x - CX + ox) / zoom, 0, iw - 1), b = limit((y - CY + oy) / zoom, 0, ih - 1);
    if (hold == 1)
    {
#ifndef REDE_LEGACY_FILE_PICKER_TEST
        if (tool==2 || (tool>=6 && tool<=8)) {
            int radius=tool==8?8:tool==2?5:pen/2+2;
            int left=high(0,low(a,lx)-radius),top=high(0,low(b,ly)-radius);
            int right=low(iw,high(a,lx)+radius+1),bottom=low(ih,high(b,ly)+radius+1);
            artwork_damage385(high(CX,CX+left*zoom-ox),high(CY,CY+top*zoom-oy),
                low(CX+vw,CX+right*zoom-ox)-high(CX,CX+left*zoom-ox),
                low(CY+vh,CY+bottom*zoom-oy)-high(CY,CY+top*zoom-oy));
        } else view_damage385();
#endif
        stroke247(a, b, op);
        return;
    }
#ifdef REDE_LEGACY_FILE_PICKER_TEST
    if (op != MDI_DOWN && !(menu >= 0 && op == MDI_MOVE))
        return;
    if (y >= 24 && y < 44)
        for (int i = 0; i < 6; i++)
            if (x >= hx[i] && x < hx[i + 1])
            {
                menu = (menu == i && op == MDI_DOWN) ? -1 : i;
                hot = -1;
                return;
            }
    if (menu >= 0)
    {
        tv_rect a = dropdown251(menu);
        hot = inside(x, y, a.x + 3, a.y + 3, a.w - 6, a.h - 6) ? (y - a.y - 3) / MENU_ROW251 : -1;
        if (op == MDI_DOWN)
        {
            if (hot >= 0)
                action247(menu, hot);
            else
                menu = -1;
        }
        return;
    }
#else
    if (op!=MDI_DOWN) return;
#endif
    int step = limit((H - 144) / 8, 25, 34), sw = low(24, (W - 63) / 14);
    if (inside(x, y, 10, 48, 68, step * 8))
    {
#ifndef REDE_LEGACY_FILE_PICKER_TEST
        if (sel) view_damage385();
#endif
        tool = (x - 10) / 34 + 2 * ((y - 48) / step);
        curve = poly = sel = 0;
        status(tools247[tool]);
        return;
    }
    if (inside(x, y, 14, 57 + step * 8, 57, 56) && y < H - 93)
    {
        pen = 1 + 2 * ((y - 57 - step * 8) / 14);
        return;
    }
    if (inside(x, y, 9, H - 78, 43, 43))
    {
        action247(4, 2);
        return;
    }
    if (inside(x, y, 56, H - 78, sw * 14, 44))
    {
        unsigned c = rgba(palette[(x - 56) / sw + 14 * ((y - H + 78) / 22)]);
        if (right)
            bg = c;
        else
            fg = c;
        return;
    }
    if (right)
        return;
#ifdef REDE_LEGACY_FILE_PICKER_TEST
    if (inside(x, y, CX + vw, CY, 19, vh) || inside(x, y, CX, CY + vh, vw, 19))
    {
        hold = (x >= CX + vw) ? 3 : 2;
        pointer247(x, y, op, 0);
        return;
    }
#endif
    if (inside(x, y, CX, CY, low(vw, iw * zoom - ox), low(vh, ih * zoom - oy))) {
#ifndef REDE_LEGACY_FILE_PICKER_TEST
        if (tool!=4 && tool!=9) view_damage385();
#endif
        stroke247(a, b, op);
    }
}
#ifndef REDE_LEGACY_FILE_PICKER_TEST
#include "paint_host385.h"
#endif
uint32_t panel_entry159(panel159_wire *p)
{
    if (!p || p->kind != PAINT247 || p->version != PANEL159_ABI)
        return 1;
    wire = (mdi240 *)p;
    wire->run.action = 0;
    p->mode = 0;
    p->automatic = 0;
    if (saveInput250(p))
    {
#ifdef REDE_LEGACY_FILE_PICKER_TEST
        render250();
        return 0;
#else
        return paint_present385();
#endif
    }
    if (p->op == 0)
    {
        pic = ALLOC247(PIC_MAX247 * 4);
        undoPic = ALLOC247(PIC_MAX247 * 4);
        clipPic = ALLOC247(PIC_MAX247 * 4);
        raw = ALLOC247(FILE_MAX247);
        encoded = ALLOC247(FILE_MAX247);
        if (!pic || !undoPic || !clipPic || !raw || !encoded)
            return 1;
        blank(640, 480);
        wire->run.path[95] = 0;
        if (*wire->run.path && valid241(5, wire->run.path))
        {
            if (wire->run.file)
            {
                int icon = leaf241(wire->run.path)[8] == 'I';
                if (icon)
                {
                    blank(32, 32);
                    zoom = 8;
                }
                copy(path, 96, wire->run.path);
                dirty = 1;
                status("New picture. Save to add it to the project.");
            }
            else
            {
                if (fat_call(R54_DIR, "", 0, 0, 0) < 0)
                    fat_call(R54_MOUNT, "", 0, 0, 0);
                load251(wire->run.path, 'C', 0, 1);
            }
        }
    }
#ifndef REDE_LEGACY_FILE_PICKER_TEST
    else if (p->op!=1)
        paint_event385(p);
    if (p->op==1 && p->a && p->b) {
        W=limit(p->a,10,REDE_DESKTOP_WIDTH);
        H=limit(p->b,30,REDE_DESKTOP_HEIGHT);
    }
    return paint_present385();
#else
    else if (p->op == 1 && p->a && p->b)
    {
        W = limit(p->a, 10, 800);
        H = limit(p->b, 30, 600);
    }
    else if (p->op == MDI_DOWN && p->a == 0xffffffffu)
    {
        menu = -1;
        dialog = after = 0;
        file247(5);
    }
    else if (p->op == MDI_KEY)
        key247(p->a, p->b & 255);
    else if (p->op == MDI_WHEEL)
    {
        if (!dialog && menu < 0)
            oy -= limit((int)p->a, -32, 32) * 36;
    }
    else if (W >= 356 && H >= 348)
        pointer247((int16_t)p->a, (int16_t)(p->a >> 16), p->op, p->b == ~0u);
    render250();
    return 0;
#endif
}
