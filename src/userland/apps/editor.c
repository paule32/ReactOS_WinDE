#include "app.h"
/* Text editor session: raw LF/CRLF bytes retained, insertion/deletion and
 * horizontal/vertical position. Saving is requested via the caller ABI. */
static void render(app45 *a)
{
    tv_surface *s = &a->screen;
    int w = s->cols - 2, h = s->rows - 2, x = 0, y = 0;
    tv_u32 i;
    tv_frame(s, (tv_rect){0, 1, w + 2, h}, "EDITOR.EXE", 0x1f);
    for (i = 0; i < a->size; i++)
    {
        unsigned c = a->data[i];
        if (c == '\r' && i + 1 < a->size && a->data[i + 1] == '\n')
            continue;
        if (c == '\n')
        {
            x = 0;
            y++;
            continue;
        }
        if (y >= (int)a->top && y - (int)a->top < h - 3 && x >= (int)a->left &&
            x - (int)a->left < w)
            tv_put(s, 1 + x - (int)a->left, 2 + y - (int)a->top, (unsigned char)(c >= 32 ? c : ' '),
                   i == a->pos ? 0x70 : 0x1f);
        x++;
    }
    tv_scrollbar(s, s->cols - 1, 2, h - 2, 1, y + 1, h - 3, (int)a->top, 0x1f);
    a45_num(s, 2, s->rows - 2, a->pos, 0x1f);
}
int app_entry(app45 *a)
{
    tv_u32 i;
    if (!a45_valid(a) || a->capacity > APP45_MAX_TEXT)
        return APP45_ERROR;
    if (a->event == APP45_OPEN)
    {
        a->pos = a->top = a->left = a->dirty = 0;
        return APP45_OK;
    }
    if (a->pos > a->size)
        return APP45_ERROR;
    if (a->event == APP45_RENDER)
    {
        render(a);
        return APP45_OK;
    }
    if (a->event == APP45_SAVE)
        return a->dirty ? APP45_DIRTY : APP45_OK;
    if (a->event != APP45_KEY)
        return APP45_ERROR;
    switch (a->key)
    {
    case 256:
        if (a->pos)
            a->pos--;
        break;
    case 257:
        if (a->pos < a->size)
            a->pos++;
        break;
    case 259:
        while (a->pos && a->data[a->pos - 1] != '\n')
            a->pos--;
        break;
    case 260:
        while (a->pos < a->size && a->data[a->pos] != '\n')
            a->pos++;
        break;
    case APP45_K_UP:
        if (a->top)
            a->top--;
        break;
    case APP45_K_DOWN:
        if (a->top < a->size)
            a->top++;
        break;
    case 8:
        if (!a->pos)
            break;
        a->pos--; /* fall through */
    case 258:
        if (a->pos < a->size)
        {
            for (i = a->pos; i + 1 < a->size; i++)
                a->data[i] = a->data[i + 1];
            a->size--;
            a->dirty = 1;
        }
        break;
    default:
        if (a->key == 13)
            a->key = 10;
        if ((a->key < 32 && a->key != 10) || a->key > 255 || a->size == a->capacity)
            return APP45_ERROR;
        for (i = a->size; i > a->pos; i--)
            a->data[i] = a->data[i - 1];
        a->data[a->pos++] = (unsigned char)a->key;
        a->size++;
        a->dirty = 1;
        break;
    }
    return APP45_OK;
}
