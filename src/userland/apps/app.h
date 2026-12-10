#ifndef REDE_APP45_H
#define REDE_APP45_H
#include "tvision.h"
/* Experimental synchronous ABI: caller supplies private user buffers and
 * event. No callbacks into ring 0, no hardware I/O. Entry returns status.
 * Host must validate all buffers, marshal file data and persist on SAVE.
 * Not the Win32 CRT entry convention; a future user-mode launcher calls it. */
#define APP45_MAGIC 0x35345041u
#define APP45_OPEN 1u
#define APP45_KEY 2u
#define APP45_RENDER 3u
#define APP45_SAVE 4u
#define APP45_OK 1
#define APP45_ERROR 0
#define APP45_DIRTY 2
#define APP45_K_UP 261u
#define APP45_K_DOWN 262u
#define APP45_K_TAB 9u
#define APP45_K_ADD 263u
#define APP45_K_REMOVE 264u
#define APP45_K_NEXTTYPE 265u
#define APP45_K_LENUP 266u
#define APP45_K_LENDOWN 267u
#define APP45_K_DECUP 268u
#define APP45_K_DECDOWN 269u
#define APP45_K_INDEX 270u
#define APP45_MAX_FIELDS 128u
#define APP45_MAX_TEXT 65536u
#define APP45_MAX_DBF (32u*1024u*1024u)
typedef struct
{
    char name[12];
    unsigned char type, len, dec, index;
} app45_field;
typedef struct
{
    tv_u32 magic, event, key;
    tv_surface screen;
    unsigned char *data;
    tv_u32 size, capacity;
    tv_u32 pos, row, col, top, left, dirty, deleted;
    tv_u32 field_count, year, month, day;
    app45_field fields[APP45_MAX_FIELDS];
} app45;
static inline unsigned a45_16(const unsigned char *p)
{
    return p[0] | ((unsigned)p[1] << 8);
}
static inline tv_u32 a45_32(const unsigned char *p)
{
    return a45_16(p) | (a45_16(p + 2) << 16);
}
static inline void a45_p16(unsigned char *p, unsigned v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
}
static inline int a45_valid(app45 *a)
{
    return a && a->magic == APP45_MAGIC && a->data && a->size <= a->capacity && a->screen.cells &&
           a->screen.cols >= 20 && a->screen.cols <= 200 && a->screen.rows >= 8 &&
           a->screen.rows <= 100;
}
static inline void a45_num(tv_surface *s, int x, int y, tv_u32 v, unsigned char attr)
{
    char b[11];
    int i = 10;
    b[i] = 0;
    do
    {
        b[--i] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    tv_text(s, x, y, b + i, attr, 10);
}
static inline int a45_name(const char *n)
{
    unsigned i;
    for (i = 0; i < 11 && n[i]; i++)
    {
        unsigned c = (unsigned char)n[i];
        if (!((c >= 'A' && c <= 'Z') || c == '_' || (i && c >= '0' && c <= '9')))
            return 0;
    }
    return i > 0 && i <= 10 && !n[i];
}
static inline int a45_field_valid(const app45_field *f)
{
    if (!a45_name(f->name))
        return 0;
    switch (f->type)
    {
    case 'C':
        return f->len >= 1 && f->len <= 254 && !f->dec;
    case 'N':
    case 'F':
        return f->len >= 1 && f->len <= 15 && f->dec <= 7 && (!f->dec || f->len >= f->dec + 2);
    case 'D':
        return f->len == 8 && !f->dec;
    case 'L':
        return f->len == 1 && !f->dec;
    case 'M':
        return f->len == 10 && !f->dec;
    default:
        return 0;
    }
}
#endif
