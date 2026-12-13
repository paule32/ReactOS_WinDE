/* A bounded text buffer with independent horizontal and vertical viewports.
 * Saving a CD sample creates its writable C: override. */
enum
{
    EDIT_CAP241 = 65536
};
static struct
{
    unsigned char data[EDIT_CAP241 + 1], before[EDIT_CAP241];
    int n, original, dirty, pos, top, left, rows, cols, ox, oy, pixel, ink;
    char path[PATH241];
} edit241;
#include "code243.h"
static int bmp241(const unsigned char *p, int n)
{
    return n == 3126 && p[0] == 'B' && p[1] == 'M' && p[10] == 54 && !p[11] && !p[12] && !p[13] &&
           p[18] == 32 && !p[19] && !p[20] && !p[21] && p[22] == 32 && !p[23] && !p[24] && !p[25] &&
           p[28] == 24 && !p[29] && !p[30] && !p[31] && !p[32] && !p[33];
}
static int start_edit241(void)
{
    int local;
    const char *path = chosen241(selected);
    int n = read_named241(selected, path, edit241.data, EDIT_CAP241, &local);
    if (n < 0)
    {
        status("File unavailable or over 64 KiB.");
        return 0;
    }
    edit241.pixel = selected == 5;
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
    if (!edit241.pixel)
        index243(1);
    status(local ? "Editing C: file. F2 saves changes."
                 : "Editing CD example. F2 saves a copy on C:.");
    return 1;
}
static int write_edit241(void)
{
    if (!publish241(edit241.path, edit241.data, edit241.n, edit241.before, edit241.original))
        return 0;
    for (int i = 0; i < edit241.n; i++)
        edit241.before[i] = edit241.data[i];
    edit241.original = edit241.n;
    edit241.dirty = 0;
    status("Saved on C:");
    return 1;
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
                fill(a + 2 + i * side, b + 2 + j * side, side, side,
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
        digits(n, edit241.pos - code243.starts[ln] + 1);
        append(coord, 48, n);
        if (w >= 482)
            label(x + 252, y + h - 35, w - 362, coord, TEAL);
        else if (w >= 404)
        {
            digits(n, ln + 1);
            label(x + 242, y + h - 35, w - 352, n, TEAL);
        }
    }
    if (!edit241.pixel && w < 355)
    {
        int size = (w - 32) / 3;
        button(x + 8, y + h - 41, size, 28, "Save", EDIT_WRITE, 0);
        if (selected < 2)
            button(x + 16 + size, y + h - 41, size, 28, "Run", EDIT_EXEC, 0);
        button(x + w - 8 - size, y + h - 41, size, 28, "Close", DLG_CANCEL, 0);
        return;
    }
    button(x + 12, y + h - 41, 99, 28, "Save   F2", EDIT_WRITE, 0);
    if (selected < 2)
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
        p[0] = (rgb & 31) * 255 / 31;
        p[1] = ((rgb >> 5) & 63) * 255 / 63;
        p[2] = (rgb >> 11) * 255 / 31;
        edit241.dirty = 1;
    }
    else
        code_point243(x, y);
    (void)start;
}
