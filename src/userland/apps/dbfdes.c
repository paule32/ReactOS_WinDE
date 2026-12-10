#include "app.h"
static void defaults(app45_field *f, unsigned t)
{
    f->type = (unsigned char)t;
    f->dec = 0;
    f->len = (unsigned char)(t == 'D' ? 8 : t == 'M' ? 10 : t == 'L' ? 1 : t == 'C' ? 32 : 15);
}
static int save(app45 *a)
{
    tv_u32 hdr = 33 + a->field_count * 32, rec = 1, i, j;
    unsigned char *b = a->data;
    if (!a->field_count || a->field_count > APP45_MAX_FIELDS || hdr >= a->capacity ||
        a->year > 255 || a->month < 1 || a->month > 12 || a->day < 1 || a->day > 31)
        return 0;
    for (i = 0; i < a->field_count; i++)
    {
        app45_field *f = &a->fields[i];
        if (!a45_field_valid(f) || f->type == 'M' || f->index)
            return 0;
        for (j = 0; j < i; j++)
        {
            unsigned k = 0;
            while (f->name[k] && f->name[k] == a->fields[j].name[k])
                k++;
            if (f->name[k] == a->fields[j].name[k])
                return 0;
        }
        rec += f->len;
    }
    if (rec > 65535)
        return 0;
    for (i = 0; i <= hdr; i++)
        b[i] = 0;
    b[0] = 3;
    b[1] = (unsigned char)a->year;
    b[2] = (unsigned char)a->month;
    b[3] = (unsigned char)a->day;
    a45_p16(b + 8, hdr);
    a45_p16(b + 10, rec);
    for (i = 0; i < a->field_count; i++)
    {
        app45_field *f = &a->fields[i];
        unsigned char *d = b + 32 + 32 * i;
        for (j = 0; f->name[j]; j++)
            d[j] = (unsigned char)f->name[j];
        d[11] = f->type;
        d[16] = f->len;
        d[17] = f->dec;
    }
    b[hdr - 1] = 13;
    b[hdr] = 26;
    a->size = hdr + 1;
    a->dirty = 1;
    return 1;
}
static void render(app45 *a)
{
    tv_surface *s = &a->screen;
    int h = s->rows - 2;
    tv_frame(s, (tv_rect){0, 1, s->cols, h}, "DBFDES.EXE", 0x1f);
    tv_text(s, 1, 2, "Name        Type Len Dec Index", 0x1f, 30);
    for (tv_u32 i = a->top; i < a->field_count && i - a->top < (tv_u32)(h - 4); i++)
    {
        app45_field *f = &a->fields[i];
        int y = 3 + (int)(i - a->top);
        unsigned char attr = i == a->row ? 0x70 : 0x1f;
        tv_text(s, 1, y, f->name, attr, 11);
        tv_put(s, 13, y, f->type, attr);
        a45_num(s, 18, y, f->len, attr);
        a45_num(s, 22, y, f->dec, attr);
        tv_checkbox(s, 26, y, f->index, attr);
    }
    tv_scrollbar(s, s->cols - 1, 2, h - 2, 1, (int)a->field_count, h - 4, (int)a->top, 0x1f);
}
int app_entry(app45 *a)
{
    app45_field *f;
    tv_u32 i;
    static const char types[] = "CNFDLM";
    if (!a45_valid(a) || a->field_count > APP45_MAX_FIELDS)
        return 0;
    if (a->event == APP45_OPEN)
    {
        a->field_count = a->row = a->top = a->pos = a->dirty = 0;
        return 1;
    }
    if (a->event == APP45_RENDER)
    {
        render(a);
        return 1;
    }
    if (a->event == APP45_SAVE)
        return save(a) ? APP45_DIRTY : APP45_ERROR;
    if (a->event != APP45_KEY)
        return 0;
    if (a->key == APP45_K_ADD)
    {
        if (a->field_count == APP45_MAX_FIELDS)
            return 0;
        a->row = a->field_count++;
        f = &a->fields[a->row];
        for (i = 0; i < sizeof(*f); i++)
            ((unsigned char *)f)[i] = 0;
        defaults(f, 'C');
        a->pos = 0;
    }
    else
    {
        if (a->row >= a->field_count)
            return 0;
        f = &a->fields[a->row];
        switch (a->key)
        {
        case APP45_K_UP:
            if (a->row)
                a->row--;
            a->pos = 0;
            break;
        case APP45_K_DOWN:
            if (a->row + 1 < a->field_count)
                a->row++;
            a->pos = 0;
            break;
        case APP45_K_REMOVE:
            for (i = a->row; i + 1 < a->field_count; i++)
                a->fields[i] = a->fields[i + 1];
            a->field_count--;
            if (a->row && a->row == a->field_count)
                a->row--;
            a->pos = 0;
            break;
        case APP45_K_NEXTTYPE:
            for (i = 0; i < 6 && types[i] != f->type; i++)
            {
            }
            defaults(f, (unsigned)types[(i + 1) % 6]);
            break;
        case APP45_K_LENUP:
            if (f->type == 'C' && f->len < 254)
                f->len++;
            else if ((f->type == 'N' || f->type == 'F') && f->len < 15)
                f->len++;
            else
                return 0;
            break;
        case APP45_K_LENDOWN:
            if ((f->type == 'C' || f->type == 'N' || f->type == 'F') && f->len > 1 &&
                (!f->dec || f->len > f->dec + 2))
                f->len--;
            else
                return 0;
            break;
        case APP45_K_DECUP:
            if ((f->type == 'N' || f->type == 'F') && f->dec < 7 && f->len >= f->dec + 3)
                f->dec++;
            else
                return 0;
            break;
        case APP45_K_DECDOWN:
            if (!f->dec)
                return 0;
            f->dec--;
            break;
        case APP45_K_INDEX:
            f->index ^= 1;
            break;
        default:
            if (!tv_input(f->name, sizeof f->name, &a->pos, a->key, 1))
                return 0;
            break;
        }
    }
    if (a->row < a->top)
        a->top = a->row;
    if (a->row >= a->top + (tv_u32)(a->screen.rows - 6))
        a->top = a->row - (tv_u32)(a->screen.rows - 7);
    a->dirty = 1;
    return 1;
}
