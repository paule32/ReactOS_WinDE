/* A bounded text buffer with independent horizontal and vertical viewports.
 * Saving a CD sample creates its writable C: override. */
enum
{
    EDIT_CAP241 = 65536
};
typedef struct
{
    unsigned char data[EDIT_CAP241 + 1], before[EDIT_CAP241];
    int n, original, dirty, pos, top, left, rows, cols, ox, oy, pixel, ink;
    char path[PATH241];
    int cat, fresh, number;
    char title[48];
} Editor246;
typedef struct
{
    int pos, removed, added, offset, caret, anchor;
} Change246;
typedef struct
{
    Change246 change[128];
    int count, cursor, clean;
    unsigned char bytes[EDIT_CAP241 * 2];
} History246;
#if APP160_ROLE == 17
#define SLOTS246 (CHILDREN - DOC246)
#else
#define SLOTS246 1
#endif
/* Only open files consume document storage. The host FAT fixture
   uses low static addresses because the test wire has 32-bit pointers. */
typedef struct
{
    Editor246 editor;
    History246 history;
} Document247;
static Document247 *docs247[SLOTS246];
#ifdef _WIN32
#include "../shell32/heap.h"
#else
static Document247 testDocs247[SLOTS246];
#endif
static int reserve247(int i)
{
#ifdef _WIN32
    docs247[i] = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(Document247));
#else
    docs247[i] = testDocs247 + i;
#endif
    return docs247[i] != 0;
}
static void release247(int i)
{
#ifdef _WIN32
    if (docs247[i])
        HeapFree(GetProcessHeap(), 0, docs247[i]);
#endif
    docs247[i] = 0;
}
static int slot246;
#define edit241 (docs247[slot246]->editor)
#define history246 (docs247[slot246]->history)
static void remember246(int at, int removed, const unsigned char *src, int added);
static void replay246(int redo);
static int link246(int, const char *);

#include "code243.h"
static int bmp241(const unsigned char *p, int n)
{
    return n == 3126 && p[0] == 'B' && p[1] == 'M' && p[10] == 54 && !p[11] && !p[12] && !p[13] &&
           p[18] == 32 && !p[19] && !p[20] && !p[21] && p[22] == 32 && !p[23] && !p[24] && !p[25] &&
           p[28] == 24 && !p[29] && !p[30] && !p[31] && !p[32] && !p[33];
}
static int start_edit241(int cat, const char *path, int fresh, int n)
{
    int local = 0;
    edit241.cat = cat;
    edit241.fresh = fresh;
    if (!fresh)
        n = read_named241(cat, path, edit241.data, EDIT_CAP241, &local);
    if (n < 0)
    {
        status("File unavailable or over 64 KiB.");
        return 0;
    }
    edit241.pixel = cat == 5;
    if (edit241.pixel && !bmp241(edit241.data, n))
    {
        status("Graphics editor requires a 32 x 32 uncompressed 24-bit BMP.");
        return 0;
    }
    for (int i = 0; i < n; i++)
    {
        if (!edit241.pixel && !edit241.data[i])
        {
            status("Binary content cannot be edited as text.");
            return 0;
        }
        edit241.before[i] = edit241.data[i];
    }
    copy(edit241.path, PATH241, path);
    edit241.original = local ? n : -1;
    edit241.data[n] = 0;
    edit241.n = n;
    edit241.pos = edit241.top = edit241.left = edit241.dirty = edit241.ink = 0;
    code243.dragAxis = -1;
    code243.frame = (Rect){0};
    history246.count = history246.cursor = 0;
    history246.clean = fresh ? -1 : 0;
    if (!edit241.pixel)
        index243(1);
    if (fresh)
    {
        edit241.dirty = 1;
        status("New document. Ctrl+S saves on C: and adds it to the project.");
        return 1;
    }
    status(local ? "Editing C: file. F2 saves changes."
                 : "Editing CD example. F2 saves a copy on C:.");
    return 1;
}
static int save_editor246(const char *target)
{
    if (!publish241(target, edit241.data, edit241.n, edit241.before,
                    equal(target, edit241.path) ? edit241.original : -1))
        return 0;
    for (int i = 0; i < edit241.n; i++)
        edit241.before[i] = edit241.data[i];
    edit241.original = edit241.n;
    edit241.dirty = 0;
    history246.clean = history246.cursor;
    int add = edit241.fresh || !equal(edit241.path, target);
    if (target != edit241.path)
        copy(edit241.path, PATH241, target);
    edit241.fresh = 0;
    char display[128];
    path_text241(display, sizeof display, edit241.path);
    status("Saved ");
    append(message, sizeof message, display);
    if (add)
        link246(edit241.cat, target);
    return 1;
}
static int write_edit241(void)
{
    return save_editor246(edit241.path);
}
static const int palette241[] = {INK,  WHITE,  NAVY,   BLUE,   TEAL, 0x07e0,
                                 GOLD, 0xf800, 0x7810, SHADOW, FACE, 0x07ff};
static void draw_edit241(int x, int y, int w, int h)
{
    int a = x + 12, b = y + 36;
    edit241.ox = a + 6;
    edit241.oy = b + 4;
    if (edit241.pixel)
    {
        int side = limit(min(w - 148, h - 95) / 32, 1, 9);
        edit241.cols = side;
        box(a, b, side * 32 + 4, side * 32 + 4, SHADOW, 2);
        edit241.ox = a + 2;
        edit241.oy = b + 2;
        for (int j = 0; j < 32; j++)
            for (int i = 0; i < 32; i++)
            {
                unsigned char *p = edit241.data + 54 + ((31 - j) * 32 + i) * 3;
                int start = i;
                while (i < 31 && p[0] == p[(i - start + 1) * 3] &&
                       p[1] == p[(i - start + 1) * 3 + 1] && p[2] == p[(i - start + 1) * 3 + 2])
                    i++;
                fill(a + 2 + start * side, b + 2 + j * side, side * (i - start + 1), side,
                     (p[2] >> 3) * 2048 + (p[1] >> 2) * 32 + (p[0] >> 3));
            }
        hit(a + 2, b + 2, side * 32, side * 32, EDIT_POS, 0);
        int px = a + side * 32 + 14;
        for (int i = 0; i < 12; i++)
        {
            int u = px + i % 3 * 30, v = b + i / 3 * 30;
            box(u, v, 27, 27, palette241[i], edit241.ink == i ? 2 : 1);
            hit(u, v, 27, 27, EDIT_PALETTE, i);
        }
        label(px, b + 128, 105, "Pick a color,", INK);
        label(px, b + 146, 105, "then a pixel.", INK);
    }
    else
    {
        draw_code243(a, b, w - 24, h - 92);
        char coord[48] = "Ln ", n[12];
        int ln = line243(edit241.pos);
        digits(n, ln + 1);
        append(coord, 48, n);
        append(coord, 48, "   Col ");
        digits(n, edit241.pos - starts246[ln] + 1);
        append(coord, 48, n);
        if (w >= 482)
            label(x + 252, y + h - 35, w - 362, coord, TEAL);
        else if (w >= 404)
        {
            copy(coord, sizeof coord, "Ln ");
            digits(n, ln + 1);
            append(coord, sizeof coord, n);
            label(x + 242, y + h - 35, w - 352, coord, TEAL);
        }
    }
    if (!edit241.pixel && w < 355)
    {
        int size = (w - 32) / 3;
        button(x + 8, y + h - 41, size, 28, "Save", EDIT_WRITE, 0);
        if (edit241.cat < 2)
            button(x + 16 + size, y + h - 41, size, 28, "Run", EDIT_EXEC, 0);
        button(x + w - 8 - size, y + h - 41, size, 28, "Close", DLG_CANCEL, 0);
        return;
    }
    button(x + 12, y + h - 41, 99, 28, "Save   F2", EDIT_WRITE, 0);
    if (edit241.cat < 2)
        button(x + 119, y + h - 41, 117, 28, "Run   F5", EDIT_EXEC, 0);
    button(x + w - 103, y + h - 41, 91, 28, "Close", DLG_CANCEL, 0);
}
static void editor_pointer241(int x, int y, int start)
{
    int i = max(0, x - edit241.ox), j = max(0, y - edit241.oy);
    if (edit241.pixel)
    {
        i /= edit241.cols;
        j /= edit241.cols;
        if (i >= 32 || j >= 32)
            return;
        unsigned char *p = edit241.data + 54 + ((31 - j) * 32 + i) * 3;
        int rgb = palette241[edit241.ink];
        unsigned char sample[3] = {(rgb & 31) * 255 / 31, ((rgb >> 5) & 63) * 255 / 63,
                                   (rgb >> 11) * 255 / 31};
        if (p[0] == sample[0] && p[1] == sample[1] && p[2] == sample[2])
            return;
        remember246((int)(p - edit241.data), 3, sample, 3);
        p[0] = (rgb & 31) * 255 / 31;
        p[1] = ((rgb >> 5) & 63) * 255 / 63;
        p[2] = (rgb >> 11) * 255 / 31;
        edit241.dirty = 1;
    }
    else
        code_point243(x, y);
    (void)start;
}
