#include "app.h"
static int parse(app45 *a)
{
    unsigned char *b = a->data;
    tv_u32 h, r, n, i, j, sum = 1;
    if (a->size < 33 || a->size > APP45_MAX_DBF || (b[0] != 3 && b[0] != 0x8b))
        return 0;
    h = a45_16(b + 8);
    r = a45_16(b + 10);
    n = a45_32(b + 4);
    if (h < 65 || h > a->size || (h - 33) % 32 || b[h - 1] != 13 || !r || n > (a->size - h) / r ||
        (h - 33) / 32 > APP45_MAX_FIELDS)
        return 0;
    a->field_count = (h - 33) / 32;
    for (i = 0; i < a->field_count; i++)
    {
        const unsigned char *d = b + 32 + i * 32;
        app45_field *f = &a->fields[i];
        for (j = 0; j < 11; j++)
            f->name[j] = (char)d[j];
        f->name[11] = 0;
        f->type = d[11];
        f->len = d[16];
        f->dec = d[17];
        f->index = d[31];
        if (!a45_field_valid(f))
            return 0;
        sum += f->len;
    }
    return sum == r;
}
static unsigned char *record(app45 *a, tv_u32 row)
{
    tv_u32 n = a45_32(a->data + 4), h = a45_16(a->data + 8), r = a45_16(a->data + 10);
    return row < n ? a->data + h + row * r : 0;
}
static unsigned char *field(app45 *a, unsigned char *r, tv_u32 col)
{
    if (!r || col >= a->field_count)
        return 0;
    r++;
    for (tv_u32 i = 0; i < col; i++)
        r += a->fields[i].len;
    return r;
}
static void render(app45 *a)
{
    tv_surface *s = &a->screen;
    tv_u32 n = a45_32(a->data + 4);
    int h = s->rows - 2;
    tv_frame(s, (tv_rect){0, 1, s->cols, h}, "DBFEDIT.EXE", 0x1f);
    tv_text(s, 1, 2, "Nr.", 0x1f, 3);
    for (tv_u32 i = a->left, x = 10; i < a->field_count && x < (tv_u32)(s->cols - 1); i++)
    {
        tv_text(s, (int)x, 2, a->fields[i].name, 0x1f, a->fields[i].len);
        x += a->fields[i].len + 1;
    }
    for (tv_u32 i = a->top; i < n && i - a->top < (tv_u32)(h - 5); i++)
    {
        unsigned char *r = record(a, i);
        int y = 3 + (int)(i - a->top);
        a45_num(s, 1, y, i + 1, 0x1f);
        if (*r == '*')
            tv_put(s, 8, y, '*', 0x1f);
        for (tv_u32 j = a->left, x = 10; j < a->field_count && x < (tv_u32)(s->cols - 1); j++)
        {
            unsigned char *v = field(a, r, j);
            for (tv_u32 k = 0; k < a->fields[j].len && x + k < (tv_u32)(s->cols - 1); k++)
                tv_put(s, (int)(x + k), y, v[k] >= 32 ? v[k] : ' ',
                       i == a->row && j == a->col ? 0x70 : 0x1f);
            x += a->fields[j].len + 1;
        }
    }
    a45_num(s, 1, s->rows - 3, n ? a->row + 1 : 0, 0x1f);
    tv_text(s, 12, s->rows - 3, "/", 0x1f, 1);
    a45_num(s, 14, s->rows - 3, n, 0x1f);
    tv_scrollbar(s, s->cols - 1, 2, h - 3, 1, n > 1000000 ? 1000000 : (int)n, h - 5, (int)a->top,
                 0x1f);
    tv_scrollbar(s, 1, s->rows - 2, s->cols - 2, 0, (int)a->field_count, 1, (int)a->left, 0x1f);
}
int app_entry(app45 *a)
{
    tv_u32 n;
    unsigned char *r, *v;
    app45_field *f;
    if (!a45_valid(a) || !parse(a))
        return 0;
    n = a45_32(a->data + 4);
    if (a->event == APP45_OPEN)
    {
        a->row = a->col = a->pos = a->top = a->left = a->dirty = 0;
        return 1;
    }
    if (a->row >= n && n)
        return 0;
    if (a->col >= a->field_count || a->top > n || a->left >= a->field_count)
        return 0;
    if (a->event == APP45_RENDER)
    {
        render(a);
        return 1;
    }
    if (a->event == APP45_SAVE)
        return a->dirty ? APP45_DIRTY : APP45_OK;
    if (a->event != APP45_KEY || !n)
        return 0;
    switch (a->key)
    {
    case APP45_K_UP:
        if (a->row)
            a->row--;
        a->pos = 0;
        break;
    case APP45_K_DOWN:
        if (a->row + 1 < n)
            a->row++;
        a->pos = 0;
        break;
    case APP45_K_TAB:
        a->col = (a->col + 1) % a->field_count;
        a->pos = 0;
        break;
    case 256:
        if (a->pos)
            a->pos--;
        break;
    case 257:
        if (a->pos + 1 < a->fields[a->col].len)
            a->pos++;
        break;
    default:
        r = record(a, a->row);
        v = field(a, r, a->col);
        f = &a->fields[a->col];
        if (!v || *r != ' ' || f->type != 'C' || a->pos >= f->len || a->data[28])
            return 0;
        for (tv_u32 i = 0; i < a->field_count; i++)
            if (a->fields[i].index)
                return 0;
        if (a->key == 8)
        {
            if (a->pos)
                a->pos--;
            v[a->pos] = ' ';
        }
        else if (a->key == 258)
            v[a->pos] = ' ';
        else
        {
            if (a->key < 32 || a->key > 255)
                return 0;
            v[a->pos] = (unsigned char)a->key;
            if (a->pos + 1 < f->len)
                a->pos++;
        }
        a->dirty = 1;
        break;
    }
    if (a->row < a->top)
        a->top = a->row;
    if (a->row >= a->top + (tv_u32)(a->screen.rows - 7))
        a->top = a->row - (tv_u32)(a->screen.rows - 8);
    if (a->col < a->left)
        a->left = a->col;
    {
        tv_u32 width = 10;
        for (tv_u32 i = a->left; i <= a->col; i++)
            width += a->fields[i].len + 1;
        if (width > (tv_u32)a->screen.cols)
            a->left = a->col;
    }
    return 1;
}
