#ifndef REDE_FILE_OVERLAY364_H
#define REDE_FILE_OVERLAY364_H
static int sameBytes250(const void *x, const void *y, unsigned n)
{
    const unsigned char *a = x, *b = y;
    for (unsigned i = 0; i < n; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
static void box250(int x, int y, int w, int h, int color, int style)
{
    if (w > 0 && h > 0 && x >= 4 && y >= 23 && x + w <= W && y + h <= H &&
        wire->count < MDI_COMMANDS)
        wire->items[wire->count++] = (draw240){x, y, w, h, color, style};
}
static void ink250(int x, int y, int w, int h, int color)
{
    box250(x, y, w, h, color, 0);
}
#endif
