#include "editor159.h"
#include "../shell32/heap.h"
#include "../shell32/fsproxy.h"
#include "file_dialog364.h"
#ifdef REDE_WORDPAD367
#include "wordpad_doc.h"
#include "wordpad_rtf.h"
#include "wordpad_docx.h"
#include "wordpad_ttf371.h"
#include "../../common/docx_path369.h"
#define graph_editor_entry wordpad_entry
#endif
#include <stddef.h>
#include "../printing/rich215.h"
#ifdef REDE_RICH215
#include "../printing/editor_print207.h"
#endif
typedef struct
{
    u32 start, visual;
#ifdef REDE_WORDPAD367
    u32 pixel_width_plus_one;
#endif
} line160;
typedef struct
{
    char name[128];
    u32 selected;
} entry166;
typedef struct
{
    char dir[128];
    u32 drive;
} location166;
typedef struct history161_block
{
    u32 used, cap, refs, pad;
    char data[];
} history161_block;
typedef struct change161
{
    struct change161 *next;
    history161_block *block;
    u32 at, oldn, newn, before, after;
#ifdef REDE_WORDPAD367
    uint32_t tail_before,tail_after;
#endif
    char bytes[];
} change161;
typedef struct
{
    u32 len, cursor, dirty, mode, pending, closed, nd, nf, dp, fp;
    char path[128], dir[128], name[16], status[64];
    char dirs[ED158_ROWS][16], files[ED158_ROWS][16];
    char *data;
    u32 capacity, view, row, col, first, manual, cols, rows;
    line160 *index;
    u32 index_count, index_cap, index_cols, index_dirty;
    u32 nowrap, left, anchor, selecting, total_rows, total_cols, revision, saved, nextrev,
        width_revision;
    change161 *undo, *redo;
    history161_block *history;
    u32 base_cols, base_rows, small_cols, small_rows, bars;
    u32 *visual_offsets, visual_cap, visual_count;
    entry166 *lists[2];
    u32 counts[2], listcap[2], drive, drives, dialog_rows;
    location166 locations[32];
    u32 location_count, location_at;
    char longname[128];
    u32 name_cursor193, name_focus193, slot193, file_dialog_mode364, generation364;
    uint16_t *styles215; u32 stylecap215, typing215, job215;
#ifdef REDE_WORDPAD367
    int imported_doc;
    uint32_t *extra, typing_extra;
    unsigned extra_capacity, metric_revision, measured_px;
    wordpad_fonts fonts;
    wordpad_draw *draw;
    unsigned draw_capacity;
#endif
} document159;
static document159 document;
static fat32 volume;
#ifdef REDE_WORDPAD367
#include "editor_rtf368.h"
enum { EDIT_BYTES=7 };
#else
enum { EDIT_BYTES=3 };
#endif
static int reserve(document159 *e, u32 need)
{
    if (need <= e->capacity)
        return 1;
    u32 cap = e->capacity ? e->capacity : 4096;
    while (cap < need)
    {
        if (cap > 0xffffffffu / 2)
        {
            cap = need;
            break;
        }
        cap *= 2;
    }
    char *p = HeapReAlloc(GetProcessHeap(), 0, e->data, cap);
    if (!p && cap != need)
    {
        cap = need;
        p = HeapReAlloc(GetProcessHeap(), 0, e->data, cap);
    }
    if (!p)
        return 0;
    e->data = p;
    e->capacity = cap;
    return 1;
}
static int styles_reserve215(document159 *e,u32 need)
{
    if(need<=e->stylecap215)return 1;
    if(need>0x7fffffffu)return 0;
    u32 cap=e->capacity>need?e->capacity:need;if(cap<e->len)cap=e->len;if(cap>0x7fffffffu)return 0;
    uint16_t *p=HeapReAlloc(GetProcessHeap(),0,e->styles215,cap*2);
    if(!p)return 0;
    for(u32 i=e->stylecap215;i<cap;i++)p[i]=0;
    e->styles215=p;e->stylecap215=cap;return 1;
}
static unsigned style215(document159 *e,u32 i){return e->styles215&&i<e->len?e->styles215[i]:0;}
#ifndef REDE_WORDPAD367
static int formatted215(document159 *e){for(u32 i=0;i<e->len;i++)if(style215(e,i))return 1;return 0;}
static int rpt215(const char *p){unsigned n=0;while(p[n])n++;return n>=4&&p[n-4]=='.'&&(p[n-3]|32)=='r'&&(p[n-2]|32)=='p'&&(p[n-1]|32)=='t';}
#endif

static inline u32 next_cell(const document159 *e, u32 at, u32 end)
{
#ifdef REDE_WORDPAD367
    ++at;
    while (at<end && ((u8)e->data[at]&0xc0)==0x80) ++at;
    return at;
#else
    (void)e; (void)end;
    return at+1;
#endif
}

static inline u32 previous_cell(const document159 *e, u32 at)
{
#ifdef REDE_WORDPAD367
    --at;
    while (at && ((u8)e->data[at]&0xc0)==0x80) --at;
    return at;
#else
    (void)e;
    return at-1;
#endif
}

static inline u32 cell_count(const document159 *e, u32 start, u32 end)
{
#ifdef REDE_WORDPAD367
    u32 count=0;
    for (; start<end; start=next_cell(e,start,end)) ++count;
    return count;
#else
    (void)e;
    return end-start;
#endif
}

static inline u32 cell_offset(const document159 *e, u32 start, u32 end, u32 cells)
{
#ifdef REDE_WORDPAD367
    while (start<end && cells--) start=next_cell(e,start,end);
    return start;
#else
    (void)e;
    return start+(cells<end-start ? cells : end-start);
#endif
}

/* Logical line starts and prefix sums of visual rows. On allocation failure
 * use the original scanning path, never reject a document edit. */
static void index_reset160(document159 *e)
{
    e->index_count = 0;
    e->index_cols = 0;
    e->index_dirty = 0;
    e->visual_count = 0;
}
static int index_reserve160(document159 *e, u32 need)
{
    if (need <= e->index_cap)
        return 1;
    if (need > 0xffffffffu / sizeof(line160))
        return 0;
    u32 cap = e->index_cap ? e->index_cap : 256;
    while (cap < need)
    {
        if (cap > 0xffffffffu / (2 * sizeof(line160)))
        {
            cap = need;
            break;
        }
        cap *= 2;
    }
    line160 *p = HeapReAlloc(GetProcessHeap(), 0, e->index, cap * sizeof *p);
    if (!p)
        return 0;
    e->index = p;
    e->index_cap = cap;
    return 1;
}
static u32 index_find160(document159 *e, u32 value, int visual)
{
    u32 lo = 0, hi = e->index_count;
    while (lo + 1 < hi)
    {
        u32 mid = lo + (hi - lo) / 2;
        if ((visual ? e->index[mid].visual : e->index[mid].start) <= value)
            lo = mid;
        else
            hi = mid;
    }
    return lo;
}
static int index_build160(document159 *e)
{
    if (e->index_count)
        return 1;
    if (!index_reserve160(e, 1))
        return 0;
    e->index[0] = (line160){0};
    e->index_count = 1;
    for (u32 i = 0; i < e->len; i++)
        if (e->data[i] == '\n')
        {
            if (!index_reserve160(e, e->index_count + 1))
            {
                index_reset160(e);
                return 0;
            }
            e->index[e->index_count++] = (line160){.start=i+1};
        }
    e->index_cols = 0;
    e->index_dirty = 0;
    return 1;
}
/* Called after the actual edit, with the original byte offset and char. */
static void index_edit160(document159 *e, u32 at, char ch, int insert)
{
    if (!e->index_count)
        return;
    u32 line = index_find160(e, at, 0), n = e->index_count;
#ifdef REDE_WORDPAD367
    e->index[line].pixel_width_plus_one=0;
#endif
    if (line < e->index_dirty)
        e->index_dirty = line;
    if (insert)
    {
        if (ch == '\n')
        {
            if (!index_reserve160(e, n + 1))
            {
                index_reset160(e);
                return;
            }
            for (u32 i = n; i > line + 1; i--)
            {
                e->index[i] = e->index[i - 1];
                e->index[i].start++;
            }
            e->index[line + 1] = (line160){.start=at+1};
            e->index_count++;
        }
        else
            for (u32 i = line + 1; i < n; i++)
                e->index[i].start++;
    }
    else if (ch == '\n')
    {
        for (u32 i = line + 1; i + 1 < n; i++)
        {
            e->index[i] = e->index[i + 1];
            e->index[i].start--;
        }
        e->index_count--;
    }
    else
        for (u32 i = line + 1; i < n; i++)
            e->index[i].start--;
}
static u32 line_length160(document159 *e, u32 line)
{
    return (line + 1 < e->index_count ? e->index[line + 1].start - 1 : e->len) -
           e->index[line].start;
}
static int visual_reserve161(document159 *e, u32 need)
{
    if (need <= e->visual_cap)
        return 1;
    if (need > 0xffffffffu / sizeof(u32))
        return 0;
    u32 cap = e->visual_cap ? e->visual_cap : 256;
    while (cap < need)
    {
        if (cap > 0xffffffffu / (2 * sizeof(u32)))
        {
            cap = need;
            break;
        }
        cap *= 2;
    }
    u32 *p = HeapReAlloc(GetProcessHeap(), 0, e->visual_offsets, cap * sizeof *p);
    if (!p)
        return 0;
    e->visual_offsets = p;
    e->visual_cap = cap;
    return 1;
}
/* Wrap at a whitespace when possible; long tokens split at the margin.
 * Store visual starts as well as logical starts, so scrolling a long
 * physical line never rescans it from its beginning. */
static u32 visual_end160(document159 *e, u32 cols)
{
    if (e->index_cols != cols || !e->visual_count)
    {
        e->index_cols = cols;
        e->index_dirty = 0;
    }
    if (e->index_dirty >= e->index_count && e->visual_count)
        return e->visual_count - 1;
    u32 count = e->index_dirty ? e->index[e->index_dirty].visual : 0;
    for (u32 i = e->index_dirty; i < e->index_count; i++)
    {
        e->index[i].visual = count;
        u32 at = e->index[i].start, end = at + line_length160(e, i);
        for (;;)
        {
            if (count == 0xffffffffu || !visual_reserve161(e, count + 1))
                goto fallback;
            e->visual_offsets[count++] = at;
            u32 next = cell_offset(e,at,end,cols);
            if (next==end && cell_count(e,at,end)<cols)
                break;
            if (next < end)
            {
                u32 k = next;
                while (k > at && e->data[k - 1] != ' ' && e->data[k - 1] != '\t')
                    k--;
                if (k > at)
                    next = k;
            }
            at = next;
        }
    }
    e->visual_count = count;
    e->index_dirty = e->index_count;
    return count - 1;
fallback:
    e->visual_count = 0;
    e->index_cols = 0;
    for (u32 i = 0; i < e->index_count; i++)
        e->index[i].visual = i ? e->index[i - 1].visual + cell_count(e,e->index[i-1].start,
                                        e->index[i-1].start+line_length160(e,i-1)) / cols + 1 : 0;
    u32 i = e->index_count - 1;
    u32 start=e->index[i].start;
    return e->index[i].visual + cell_count(e,start,start+line_length160(e,i)) / cols;
}
static u32 visual_start161(document159 *e, u32 row, u32 line, u32 cols)
{
    u32 start=e->index[line].start;
    return e->nowrap ? start : e->visual_count ? e->visual_offsets[row] :
        cell_offset(e,start,start+line_length160(e,line),(row-e->index[line].visual)*cols);
}
static u32 visual_find161(document159 *e, u32 cursor, u32 line, u32 cols)
{
    if (e->nowrap)
        return line;
    if (!e->visual_count)
        return e->index[line].visual + cell_count(e,e->index[line].start,cursor) / cols;
    u32 lo = e->index[line].visual,
        hi = line + 1 < e->index_count ? e->index[line + 1].visual : e->visual_count;
    while (lo + 1 < hi)
    {
        u32 mid = lo + (hi - lo) / 2;
        if (e->visual_offsets[mid] <= cursor)
            lo = mid;
        else
            hi = mid;
    }
    return lo;
}
/* Chunked history avoids a VirtualAlloc/page allocation for each key. */
static change161 *alloc_change161(document159 *e, u32 n)
{
    u32 align = (u32)sizeof(void *), over = (u32)sizeof(history161_block);
    if (n > 0xffffffffu - align - over)
        return 0;
    n = (n + align - 1) & ~(align - 1);
    history161_block *b = e->history;
    if (!b || n > b->cap - b->used)
    {
        u32 cap = n > 16384 ? n : 16384;
        history161_block *f = HeapAlloc(GetProcessHeap(), 0, over + cap);
        if (!f)
            return 0;
        f->used = f->refs = 0;
        f->cap = cap;
        if (b && !b->refs)
            HeapFree(GetProcessHeap(), 0, b);
        e->history = b = f;
    }
    change161 *c = (change161 *)(void *)(b->data + b->used);
    b->used += n;
    b->refs++;
    c->block = b;
    return c;
}
static void free_change161(document159 *e, change161 *c)
{
    history161_block *b = c->block;
    if (!--b->refs)
    {
        if (b == e->history)
            b->used = 0;
        else
            HeapFree(GetProcessHeap(), 0, b);
    }
}
static void free_changes161(document159 *e, change161 **head)
{
    while (*head)
    {
        change161 *c = *head;
        *head = c->next;
        free_change161(e, c);
    }
}
static void reset_history161(document159 *e)
{
    free_changes161(e, &e->undo);
    free_changes161(e, &e->redo);
    if (e->history)
        HeapFree(GetProcessHeap(), 0, e->history);
    e->history = 0;
    e->total_cols = e->width_revision = e->revision = e->saved = e->nextrev = e->selecting =
        e->anchor = e->left = 0;
}
static void span161(document159 *e, u32 *a, u32 *b)
{
    *a = *b = e->cursor;
    if (e->selecting)
    {
        if (e->anchor < *a)
            *a = e->anchor;
        else
            *b = e->anchor;
    }
}
static int raw_replace161(document159 *e, u32 at, u32 oldn, const char *text, u32 n)
{
    if (at > e->len || oldn > e->len - at || n > 0xfffffffeu - (e->len - oldn) ||
        !reserve(e, e->len - oldn + n + 1) || !styles_reserve215(e,e->len-oldn+n+1)
#ifdef REDE_WORDPAD367
        || !extra_reserve(e,e->len-oldn+n+1)
#endif
       )
        return 0;
#ifdef REDE_WORDPAD367
    uint32_t tail=extra_at(e,e->len);
    uint32_t typing=(e->typing_extra&~(WP_ALIGN_MASK|WP_SOFT_BREAK))|
        (extra_at(e,at)&WP_ALIGN_MASK);
#endif
    char removed = oldn ? e->data[at] : 0;
    if (n > oldn)
    {
        for (u32 i = e->len; i > at + oldn; i--)
                    {
            u32 dst=i-1+n-oldn;
            e->data[dst]=e->data[i-1]; e->styles215[dst]=e->styles215[i-1];
#ifdef REDE_WORDPAD367
            e->extra[dst]=e->extra[i-1];
#endif
        }
    }
    else if (n < oldn)
    {
        for (u32 i = at + oldn; i < e->len; i++)
                    {
            u32 dst=i-oldn+n;
            e->data[dst]=e->data[i]; e->styles215[dst]=e->styles215[i];
#ifdef REDE_WORDPAD367
            e->extra[dst]=e->extra[i];
#endif
        }
    }
    for (u32 i = 0; i < n; i++)
    {
        e->data[at+i]=text[i]; e->styles215[at+i]=(uint16_t)e->typing215;
#ifdef REDE_WORDPAD367
        e->extra[at+i]=typing;
#endif
    }
#ifdef REDE_WORDPAD367
    if (n && at+oldn==e->len) tail=typing;
    e->extra[e->len-oldn+n]=tail;
#endif
    e->len = e->len - oldn + n;
    e->data[e->len] = 0;
    e->cursor = at + n;
    e->selecting = 0;
    e->manual = 0;
    if (oldn == 0 && n == 1)
        index_edit160(e, at, text[0], 1);
    else if (oldn == 1 && !n)
        index_edit160(e, at, removed, 0);
    else
        index_reset160(e);
    return 1;
}
static int replace161(document159 *e, u32 at, u32 oldn, const char *text, u32 n)
{
    if (!oldn && !n) {
#ifdef REDE_WORDPAD367
        if (!extra_reserve(e,e->len+1)) return 0;
#else
        return 1;
#endif
    }
    if (oldn > 0xffffffffu - n || oldn + n > (0xffffffffu - sizeof(change161))/EDIT_BYTES)
        return 0;
    change161 *c = alloc_change161(e, (u32)sizeof *c + EDIT_BYTES*(oldn+n));
    if (!c)
        return 0;
    c->at = at;
    c->oldn = oldn;
    c->newn = n;
    c->before = e->revision;
    c->after = ++e->nextrev;
#ifdef REDE_WORDPAD367
    c->tail_before=extra_at(e,e->len);
    for (u32 i=0;i<oldn;++i) set_edit_extra(c,i,extra_at(e,at+i));
#endif
    for (u32 i = 0; i < oldn; i++)
        {c->bytes[i] = e->data[at + i];unsigned v=style215(e,at+i);c->bytes[oldn+n+i*2]=(char)v;c->bytes[oldn+n+i*2+1]=(char)(v>>8);}
    for (u32 i = 0; i < n; i++)
        {c->bytes[oldn + i] = text[i];c->bytes[oldn+n+2*(oldn+i)]=(char)e->typing215;c->bytes[oldn+n+2*(oldn+i)+1]=(char)(e->typing215>>8);}
    if (!raw_replace161(e, at, oldn, c->bytes + oldn, n))
    {
        free_change161(e, c);
        return 0;
    }
#ifdef REDE_WORDPAD367
    c->tail_after=extra_at(e,e->len);
    for (u32 i=0;i<n;++i) set_edit_extra(c,oldn+i,extra_at(e,at+i));
#endif
    free_changes161(e, &e->redo);
    c->next = e->undo;
    e->undo = c;
    e->revision = c->after;
    e->dirty = e->revision != e->saved;
    return 1;
}
static int history161(document159 *e, int redo)
{
    change161 **src = redo ? &e->redo : &e->undo, **dst = redo ? &e->undo : &e->redo;
    change161 *c = *src;
    if (!c)
        return 1;
    if (!raw_replace161(e, c->at, redo ? c->oldn : c->newn, c->bytes + (redo ? c->oldn : 0),
                        redo ? c->newn : c->oldn))
        return 0;
    for(u32 i=0;i<(redo?c->newn:c->oldn);i++){
        u32 k=c->oldn+c->newn+2*(i+(redo?c->oldn:0));
        e->styles215[c->at+i]=(uint16_t)((u8)c->bytes[k]|((u32)(u8)c->bytes[k+1]<<8));}
#ifdef REDE_WORDPAD367
    for (u32 i=0;i<(redo?c->newn:c->oldn);++i)
        e->extra[c->at+i]=edit_extra(c,i+(redo?c->oldn:0));
    e->extra[e->len]=redo?c->tail_after:c->tail_before;
    typing_at_cursor(e);
#endif
    *src = c->next;
    c->next = *dst;
    *dst = c;
    e->revision = redo ? c->after : c->before;
    e->dirty = e->revision != e->saved;
    return 1;
}
/* FAT service lists use an ordinal cursor, not a physical FAT cursor. */
static int enum159(fat32 *fs, const char *path, u32 *cursor, char name[12], u8 *attr)
{
    rede_request54 r = {0};
    rede_dirent54 ent;
    r.version = REDE54_ABI;
    r.op = R54_LIST;
    r.offset = *cursor;
    r.length = 1;
    r.buffer = (u32)(uintptr_t)&ent;
    for (u32 i = 0; i < sizeof r.path; i++)
    {
        r.path[i] = path[i];
        if (!path[i])
            break;
    }
    if (fs && fs->ctx)
    {
        u32 n = 0;
        while (n < 254 && r.path[n])
            n++;
        if (n >= 254)
            return -1;
        do
        {
            r.path[n + 2] = r.path[n];
        } while (n--);
        r.path[0] = (char)(uintptr_t)fs->ctx;
        r.path[1] = ':';
        r.flags = fs->fat << REDE69_GENERATION_SHIFT;
    }
    if (RedeFsCall(&r))
        return -1;
    if (!r.result)
        return 0;
    if (r.result != 1)
        return -1;
    for (u32 i = 0; i < 12; i++)
        name[i] = ent.name[i];
    name[11] = 0;
    *attr = ent.attr;
    (*cursor)++;
    return 1;
}
static void strcopy(char *d, const char *s, u32 cap)
{
    u32 i = 0;
    while (i + 1 < cap && s[i])
    {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
static u32 length(const char *s)
{
    u32 n = 0;
    while (s[n])
        n++;
    return n;
}
static int same(const char *a, const char *b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}
static void clear(void *p, u32 n)
{
    u8 *b = p;
    while (n--)
        *b++ = 0;
}
static void status(document159 *e, const char *s)
{
    strcopy(e->status, s, sizeof e->status);
}
/* FAT paths use bounded 8.3 components. No relative traversal or device names. */
static int shortpath(const char *in, char *out)
{
    u32 at = 0;
    if (!*in)
    {
        *out = 0;
        return 1;
    }
    while (*in)
    {
        u32 n = 0, x = 0;
        int ext = 0;
        if (at + 12 > 128)
            return 0;
        for (u32 k = 0; k < 11; k++)
            out[at + k] = ' ';
        while (*in && *in != '/')
        {
            char c = *in++;
            if (c == '.' && !ext && n)
            {
                ext = 1;
                continue;
            }
            if (c >= 'a' && c <= 'z')
                c -= 32;
            if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'))
                return 0;
            if (ext)
            {
                if (x == 3)
                    return 0;
                out[at + 8 + x++] = c;
            }
            else
            {
                if (n == 8)
                    return 0;
                out[at + n++] = c;
            }
        }
        if (!n || (ext && !x))
            return 0;
        at += 11;
        if (*in)
        {
            in++;
            if (!*in)
                return 0;
            out[at++] = '/';
        }
    }
    out[at] = 0;
    return 1;
}
static void pretty(char *out, const char *raw)
{
    u32 n = 0;
    for (u32 i = 0; i < 8 && raw[i] != ' '; i++)
        out[n++] = raw[i];
    if (raw[8] != ' ')
    {
        out[n++] = '.';
        for (u32 i = 8; i < 11 && raw[i] != ' '; i++)
            out[n++] = raw[i];
    }
    out[n] = 0;
}
static int join(char *out, const char *dir, const char *name)
{
    u32 n = length(dir), m = length(name);
    if (!m || n + m + 2 > 128)
        return 0;
    strcopy(out, dir, 128);
    if (n)
        out[n++] = '/';
    strcopy(out + n, name, 128 - n);
    return 1;
}
static u32 drive166(document159 *e)
{
    return e->drive ? e->drive : 'C';
}
static int cdstat166(const char *path, rede_cd56 *r)
{
    clear(r, sizeof *r);
    r->version = REDE54_ABI;
    r->op = R56_STAT;
    strcopy(r->path, path, sizeof r->path);
    return !RedeCdStat(r);
}
static int mount166(fat32 *fs, u32 drive)
{
    u32 cap = 0;
    return drive == 'C'                   ? !shell_mount54(fs, &cap)
           : drive >= 'E' && drive <= 'Z' ? !shell_mount_drive69(fs, &cap, (char)drive)
                                          : 0;
}
/* Read the diagnostic from the failed C: mount, not a second disk probe. */
static const char *mount_reason196(u32 drive)
{
    if (drive != 'C') return "Drive unavailable or media removed.";
    switch (shell_mount_error115())
    {
    case D115_PROBE:     return "C: unavailable: ATA IDENTIFY failed.";
    case D115_READ:      return "C: unavailable: boot sector read failed.";
    case D115_SIGNATURE: return "C: unavailable: unknown volume signature.";
    case D115_OFFSET:    return "C: unavailable: unsupported partition offset.";
    case D115_CAPACITY:  return "C: unavailable: volume capacity mismatch.";
    case D115_GEOMETRY:  return "C: unavailable: invalid FAT32 geometry.";
    case D115_MIRROR:    return "C: unavailable: FAT mirror mismatch.";
    case D115_FATIO:     return "C: unavailable: FAT metadata read failed.";
    case D115_ROOT:      return "C: unavailable: invalid root cluster.";
    case D115_SCAN:      return "C: unavailable: invalid FAT allocation entry.";
    case D115_PENDING:   return "C: unavailable: format confirmation pending.";
    case D115_ROOT_CHAIN:return "C: unavailable: invalid root directory chain.";
    case D115_BLANK:     return "C: unavailable: blank boot sector.";
    default:            return "C: unavailable: filesystem service failed.";
    }
}
static void free_lists166(document159 *e)
{
    for (u32 i = 0; i < 2; i++)
    {
        if (e->lists[i])
            HeapFree(GetProcessHeap(), 0, e->lists[i]);
        e->lists[i] = 0;
        e->counts[i] = e->listcap[i] = 0;
    }
}
static int append166(document159 *e, u32 axis, const char *name)
{
    if (same(name, ".") || same(name, ".."))
        return 1;
    if (length(name) >= sizeof e->lists[axis][0].name)
        return 1;
    if (e->counts[axis] == e->listcap[axis])
    {
        u32 cap = e->listcap[axis] ? e->listcap[axis] * 2 : 32;
        if (cap < e->listcap[axis] || cap > 0xffffffffu / sizeof(entry166))
            return 0;
        entry166 *p = HeapReAlloc(GetProcessHeap(), 0, e->lists[axis], cap * sizeof *p);
        if (!p)
            return 0;
        e->lists[axis] = p;
        e->listcap[axis] = cap;
    }
    e->lists[axis][e->counts[axis]].selected = 0;
    strcopy(e->lists[axis][e->counts[axis]++].name, name, 128);
    return 1;
}
static int absolute166(char *out, u32 drive, const char *dir)
{
    u32 n = length(dir);
    if (n > 124)
        return 0;
    out[0] = (char)drive;
    out[1] = ':';
    out[2] = '/';
    strcopy(out + 3, dir, 125);
    return 1;
}
static void page166(document159 *e)
{
    u32 rows = e->dialog_rows ? e->dialog_rows : ED158_ROWS;
    u32 a = e->counts[0] > rows ? e->counts[0] - rows : 0,
        b = e->counts[1] > rows ? e->counts[1] - rows : 0;
    if (e->dp > a)
        e->dp = a;
    if (e->fp > b)
        e->fp = b;
    e->nd = e->counts[0] - e->dp;
    if (e->nd > ED158_ROWS)
        e->nd = ED158_ROWS;
    e->nf = e->counts[1] - e->fp;
    if (e->nf > ED158_ROWS)
        e->nf = ED158_ROWS;
    clear(e->dirs, sizeof e->dirs);
    clear(e->files, sizeof e->files);
    for (u32 i = 0; i < e->nd; i++)
        strcopy(e->dirs[i], e->lists[0][e->dp + i].name, 16);
    for (u32 i = 0; i < e->nf; i++)
        strcopy(e->files[i], e->lists[1][e->fp + i].name, 16);
}
static void list(document159 *e, fat32 *fs)
{
    char path[128];
    e->counts[0] = e->counts[1] = 0;
    u32 drive = drive166(e);
    int ok = 1;
    if (drive == 'D')
    {
        rede_cd56 r = {0};
        r.version = REDE54_ABI;
        r.op = R56_NEXT;
        if (!absolute166(path, drive, e->dir))
            ok = 0;
        else
        {
            strcopy(r.path, path, sizeof r.path);
            for (;;)
            {
                u32 old = r.offset;
                if (RedeCdNext(&r))
                {
                    ok = 0;
                    break;
                }
                if (!r.result)
                    break;
                r.name[255] = 0;
                if (r.offset <= old || !append166(e, (r.attr & 16) ? 0 : 1, r.name))
                {
                    ok = 0;
                    break;
                }
            }
        }
    }
    else if (!fs || !mount166(fs, drive))
    {
        status(e, fs ? mount_reason196(drive) : "Drive unavailable: no filesystem context.");
        page166(e);
        return;
    }
    else if (!shortpath(e->dir, path))
        ok = 0;
    else
    {
        u32 offset = 0;
        for (;;)
        {
            rede_request54 r = {0};
            rede_dirent54 ent[REDE54_LIST];
            r.version = REDE54_ABI;
            r.op = R54_LIST;
            r.offset = offset;
            r.length = REDE54_LIST;
            r.buffer = (u32)(uintptr_t)ent;
            if (drive == 'C')
                strcopy(r.path, path, sizeof r.path);
            else
            {
                r.path[0] = (char)drive;
                r.path[1] = ':';
                strcopy(r.path + 2, path, sizeof r.path - 2);
                r.flags = fs->fat << REDE69_GENERATION_SHIFT;
            }
            if (RedeFsCall(&r) || r.result > REDE54_LIST)
            {
                ok = 0;
                break;
            }
            for (u32 i = 0; i < r.result; i++)
            {
                char name[16];
                pretty(name, ent[i].name);
                if (!append166(e, (ent[i].attr & 16) ? 0 : 1, name))
                {
                    ok = 0;
                    break;
                }
            }
            if (!ok || r.result < REDE54_LIST)
                break;
            if (offset > 0xffffffffu - r.result)
            {
                ok = 0;
                break;
            }
            offset += r.result;
        }
    }
    if (!ok)
        status(e, "Directory read failed or unavailable");
    page166(e);
}
static void remember166(document159 *e)
{
    if (e->location_at + 1 < e->location_count)
        e->location_count = e->location_at + 1;
    if (e->location_count == 32)
    {
        for (u32 i = 1; i < 32; i++)
            e->locations[i - 1] = e->locations[i];
        e->location_count = 31;
    }
    u32 i = e->location_count++;
    e->location_at = i;
    e->locations[i].drive = drive166(e);
    strcopy(e->locations[i].dir, e->dir, 128);
}
static void navigate166(document159 *e, fat32 *fs, u32 drive, const char *dir, int record)
{
    e->drive = drive;
    strcopy(e->dir, dir, 128);
    e->dp = e->fp = 0;
    e->name[0] = e->longname[0] = 0;
    e->name_cursor193 = 0;
    e->name_focus193 = 1;
    if (record)
        remember166(e);
    list(e, fs);
}
#ifndef REDE_LEGACY_FILE_PICKER_TEST
static void editor_begin364(document159 *e,u32 mode);
#endif
static void dialog(document159 *e, fat32 *fs, u32 mode)
{
#ifndef REDE_LEGACY_FILE_PICKER_TEST
    (void)fs;
    editor_begin364(e,mode);
#else
    e->mode = mode;
    e->dp = e->fp = 0;
    e->drive = 'C';
    e->dialog_rows = ED158_ROWS;
    e->dir[0] = e->name[0] = e->longname[0] = 0;
    const char *p = e->path;
    if (p[0] && p[1] == ':')
    {
        e->drive = (u8)p[0];
        p += 3;
    }
    if (*p)
    {
        u32 n = length(p);
        while (n && p[n - 1] != '/')
            n--;
        if (n)
        {
            for (u32 i = 0; i < n - 1; i++)
                e->dir[i] = p[i];
            e->dir[n - 1] = 0;
        }
        strcopy(e->name, p + n, 16);
        strcopy(e->longname, p + n, 128);
    }
    e->name_cursor193 = length(e->longname);
    e->name_focus193 = 1;
    /* C: is the fixed system drive, not a removable-media probe result.
     * Keep it selectable even if the current FAT mount fails. The actual
     * directory read/mutation must still mount and validate the volume. */
    e->drives = 1u << ('C' - 'A');
    rede_cd56 cd;
    if ((cdstat166("D:/", &cd) && (cd.attr & 16)) || drive166(e) == 'D')
        e->drives |= 1u << ('D' - 'A');
    if (fs)
    {
        fat32 probe = {0};
        for (u32 d = 'E'; d <= 'Z'; d++)
            if (mount166(&probe, d))
                e->drives |= 1u << (d - 'A');
    }
    if (drive166(e) < 'C' || drive166(e) > 'Z' ||
        !(e->drives & (1u << (drive166(e) - 'A'))))
        e->drive = 'C';
    e->location_count = e->location_at = 0;
    char initial[128];
    strcopy(initial, e->dir, 128);
    e->dir[0] = 0;
    remember166(e);
    for (u32 i = 0; initial[i]; i++)
        if (initial[i] == '/')
        {
            e->dir[i] = 0;
            remember166(e);
            e->dir[i] = '/';
        }
        else
            e->dir[i] = initial[i];
    strcopy(e->dir, initial, 128);
    if (initial[0])
        remember166(e);
    status(e, mode == 1 ? "Select a file or type a name" : "Enter a file name");
    list(e, fs);
#endif
}
static void after(document159 *e, fat32 *fs)
{
    u32 p = e->pending;
    e->pending = 0;
    e->mode = 0;
    if (p == 1)
    {
        index_reset160(e);
        reset_history161(e);
        e->len = e->cursor = e->dirty = 0; e->typing215=0;
        if (e->data)
            e->data[0] = 0;
        e->path[0] = 0;
        e->generation364=0;
#ifdef REDE_WORDPAD367
        e->imported_doc=0;
        if (e->extra) e->extra[0]=0;
        e->typing_extra=WP_DEFAULT_ATTR; e->measured_px=0;
        wordpad_fonts_init(&e->fonts);
#endif
        e->first = e->manual = 0;
        status(e, "New document");
    }
    else if (p == 2)
        dialog(e, fs, 1);
    else if (p == 5)
        e->closed = 1;
}
static int writable(fat32 *fs, const char *path)
{
    char dir[128], name[12];
    u32 n = length(path), at = n - 11, cursor = 0;
    u8 attr;
    for (u32 i = 0; i < at; i++)
        dir[i] = path[i];
    dir[at ? at - 1 : 0] = 0;
    int r;
    while ((r = enum159(fs, dir, &cursor, name, &attr)) > 0)
    {
        if (same(name, path + at))
            return !(attr & 23);
    }
    return r == 0;
}
#ifdef REDE_WORDPAD367
static const char *doc_error(wordpad_doc_result result)
{
    switch (result) {
    case DOC_VERSION: return "Unsupported DOC version. Use Word 97-2003.";
    case DOC_PASSWORD: return "This DOC is password protected.";
    case DOC_LIMIT: return "DOC exceeds the 8 MiB document limit.";
    case DOC_MEMORY: return "Insufficient memory for the DOC document.";
    default: return "Invalid DOC data or unsupported document format.";
    }
}

static int wordpad_extension(const char *path,const char *ext)
{
    unsigned n=length(path);
    return n>=4 && path[n-4]=='.' && (path[n-3]|32)==ext[0] &&
        (path[n-2]|32)==ext[1] && (path[n-1]|32)==ext[2];
}
static int is_doc(const char *p) { return wordpad_extension(p,"doc"); }
static int is_rtf(const char *p) { return wordpad_extension(p,"rtf"); }

/* Pack parent directories as before, but pass a DOCX leaf through to VFAT. */
static int wordpad_path369(const char *path,char out[128])
{
    const char *leaf=docx_path369(path);
    if (!leaf) return shortpath(path,out);
    char parent[128];
    unsigned n=(unsigned)(leaf-path);
    if (n>=sizeof parent) return 0;
    for (unsigned i=0;i<n;++i) parent[i]=path[i];
    parent[n?n-1:0]=0;
    if (!shortpath(parent,out)) return 0;
    unsigned at=length(out);
    if (at+!!at+length(leaf)>=128) return 0;
    if (at) out[at++]='/';
    strcopy(out+at,leaf,128-at);
    return 1;
}

static int wordpad_has_extra(const document159 *e)
{
    if (!e->extra) return 0;
    for (u32 i=0;i<=e->len;++i)
        if (extra_at(e,i)!=WP_DEFAULT_ATTR) return 1;
    return 0;
}

static const char *encode_wordpad(document159 *e,const char *path,void **data,unsigned *bytes)
{
    if (docx_ending369(path)) {
        wordpad_doc_result result=wordpad_docx_write(e->data,e->styles215,e->extra,e->len,
                                                    &e->fonts,data,bytes);
        if (result==DOC_OK) return 0;
        if (result==DOC_LIMIT) return "DOCX exceeds the 8 MiB save limit.";
        if (result==DOC_MEMORY) return "Insufficient memory for DOCX.";
        return "Invalid formatting or text in the DOCX document.";
    }
    if (is_rtf(path)) {
        wordpad_doc_result result=wordpad_rtf_write(e->data,e->styles215,e->extra,e->len,
                                                   &e->fonts,data,bytes);
        if (result==DOC_OK) return 0;
        if (result==DOC_LIMIT) return "RTF exceeds the 8 MiB save limit.";
        if (result==DOC_MEMORY) return "Insufficient memory for RTF.";
        return "Invalid formatting or text in the RTF document.";
    }
    if (!is_doc(path)) return "Choose a .DOC, .RTF or .DOCX file.";
    if (wordpad_has_extra(e)) return "Use RTF or DOCX to keep fonts, sizes and alignment.";
    wordpad_doc_result result=wordpad_doc_write(e->data,e->styles215,e->len,data,bytes);
    return result==DOC_OK?0:doc_error(result);
}

static int save_wordpad(document159 *e, fat32 *fs, const char *raw, const char *path,unsigned drive)
{
    fatfile file;
    if (fat_open(fs,raw,&file) || file.size>WORDPAD_DOC_LIMIT) {
        status(e,"Original document unavailable. Use Save As.");
        return 0;
    }
    void *data;
    unsigned bytes;
    const char *error=encode_wordpad(e,path,&data,&bytes);
    if (error) {
        status(e,error);
        return 0;
    }
    void *previous=HeapAlloc(GetProcessHeap(),0,file.size ? file.size : 1);
    u32 got=0;
    int ok=0;
    if (previous && !fat_read(&file,previous,file.size,&got) && got==file.size) {
        rede_store250 payload={(uint32_t)(uintptr_t)data,(uint32_t)(uintptr_t)previous,file.size+1};
        rede_request54 request={.version=REDE54_ABI,.op=R54_STORE250,
            .length=bytes,.buffer=(u32)(uintptr_t)&payload,.flags=e->generation364};
        unsigned prefix=0;
        if (drive>='E') {
            request.path[0]=(char)drive;
            request.path[1]=':';
            prefix=2;
        }
        strcopy(request.path+prefix,raw,sizeof request.path-prefix);
        ok=!RedeFsCall(&request) && request.result==bytes;
    }
    if (previous) HeapFree(GetProcessHeap(),0,previous);
    HeapFree(GetProcessHeap(),0,data);
    if (!ok) status(e,"Save failed. Original file and edits retained.");
    return ok;
}
#endif

static int save(document159 *e, fat32 *fs, const char *path)
{
    char raw[128];
#ifndef REDE_WORDPAD367
    fatfile file;
    u32 got = 0, total = 0;
    char chunk[4096];
    u32 n = 0;
#endif
    const char *local = path;
    u32 drive = 'C';
    if (path[0] && path[1] == ':')
    {
        drive = (u8)path[0];
        local = path + 3;
    }
    if (drive == 'D')
    {
        status(e, "WARNING: CD-ROM is read-only; use Save As");
        return 0;
    }
    if (!fs || !mount166(fs, drive) || !fs->write ||
        (drive>='E' && e->generation364 && (fs->fat<<REDE69_GENERATION_SHIFT)!=e->generation364) ||
#ifdef REDE_WORDPAD367
        !wordpad_path369(local,raw) || !raw[0] ||
#else
        !shortpath(local,raw) || !raw[0] ||
#endif
        same(raw, "HIVEA   DAT") || same(raw, "HIVEB   DAT") || same(raw, "PAGEFILESYS") || same(raw, "WIN32      /HIVESA  R32") || same(raw, "WIN32      /HIVESB  R32") ||
        same(raw, "WIN32      /HIVES   R32") ||
#ifdef REDE_WORDPAD367
        !(docx_path369(raw) || writable(fs,raw)))
#else
        !writable(fs,raw))
#endif
        goto fail;
#ifdef REDE_WORDPAD367
    if (!save_wordpad(e,fs,raw,path,drive)) return 0;
#else
    if(!rpt215(path)&&formatted215(e)){status(e,"Use Save As with .RPT to preserve formatting");return 0;}
    if(rpt215(path)){
        char *markup=HeapAlloc(GetProcessHeap(),0,1048576u);if(!markup)goto fail;
        unsigned z=r215_encode((const u8*)e->data,e->styles215,e->len,markup,1048576u);
        int ok=z&&(!fat_open(fs,raw,&file)||!fat_create(fs,raw,&file));
        while(ok&&total<z){unsigned k=z-total>4096?4096:z-total;ok=!fat_write_extend(&file,markup+total,k,&got)&&got==k;total+=k;}
        if(ok)ok=!fat_truncate(&file,z);HeapFree(GetProcessHeap(),0,markup);if(!ok)goto fail;
        goto saved215;
    }
    if (fat_open(fs, raw, &file) && fat_create(fs, raw, &file))
        goto fail;
    for (u32 i = 0; i < e->len; i++)
    {
        if (n > sizeof chunk - 2)
        {
            if (fat_write_extend(&file, chunk, n, &got) || got != n || total > 0xffffffffu - n)
                goto fail;
            total += n;
            n = 0;
        }
        if (e->data[i] == '\n')
            chunk[n++] = '\r';
        chunk[n++] = e->data[i];
    }
    if (n && (fat_write_extend(&file, chunk, n, &got) || got != n || total > 0xffffffffu - n))
        goto fail;
    total += n;
    if (fat_truncate(&file, total))
        goto fail;
saved215:
#endif
    strcopy(e->path, path, sizeof e->path);
    e->generation364=drive>='E'?fs->fat<<REDE69_GENERATION_SHIFT:0;
    e->dirty = 0;
    e->saved = e->revision;
    status(e, "Saved");
    after(e, fs);
    return 1;
fail:
    status(e, "WARNING: Save failed; document retained");
    return 0;
}
static int load_selected364(document159 *e,fat32 *fs,const char *path,
                            const REDE_OPENFILE_RESULTA *selection)
{
    char raw[128];
    fatfile file;
    fat32 selected_volume={0};
    u32 got = 0, n = 0, capacity;
    char *fresh = 0; uint16_t *freshstyles=0;
    const char *error="WARNING: Open failed or insufficient memory";
#ifdef REDE_WORDPAD367
    int docx=docx_ending369(path),rich=docx||is_rtf(path);
    if (!rich && !is_doc(path)) {
        status(e,"Choose a .DOC, .RTF or .DOCX file.");
        return 0;
    }
#endif
    const char *local = path;
    u32 drive = 'C', size = 0;
    if (path[0] && path[1] == ':')
    {
        drive = (u8)path[0];
        local = path + 3;
    }
    if (drive == 'D')
    {
        rede_cd56 r;
        if (!cdstat166(path, &r) || (r.attr & 16))
            goto fail;
        size = r.size;
    }
    else
    {
        if (selection) {
            if (drive>='E') {
                selected_volume.ctx=(void *)(uintptr_t)drive;
                selected_volume.fat=selection->generation>>REDE69_GENERATION_SHIFT;
            }
            if (fat_open(&selected_volume,selection->path,&file)) goto fail;
        } else {
#ifdef REDE_WORDPAD367
            int packed=wordpad_path369(local,raw);
#else
            int packed=shortpath(local,raw);
#endif
            if (!fs || !mount166(fs,drive) || !packed || !raw[0] || fat_open(fs,raw,&file))
                goto fail;
        }
        size = file.size;
    }
    if (size == 0xffffffffu)
        goto fail;
#ifdef REDE_WORDPAD367
    if (size>WORDPAD_DOC_LIMIT) {
        error=doc_error(DOC_LIMIT);
        goto fail;
    }
#endif
    capacity=size+1;
    fresh = HeapAlloc(GetProcessHeap(), 0, capacity);
    if (!fresh)
        goto fail;
    if (drive == 'D')
    {
        while (got < size)
        {
            rede_cd56 r = {0};
            r.version = REDE54_ABI;
            r.op = R56_READ;
            r.offset = got;
            r.length = size - got;
            if (r.length > 4096)
                r.length = 4096;
            r.buffer = (u32)(uintptr_t)(fresh + got);
            strcopy(r.path, path, sizeof r.path);
            if (RedeCdRead(&r) || r.result != r.length)
                goto fail;
            got += r.result;
        }
    }
    else if (fat_read(&file, fresh, size, &got) || got != size)
        goto fail;
#ifdef REDE_WORDPAD367
    wordpad_document doc;
    wordpad_rich_document formatted;
    wordpad_doc_result result=docx ? wordpad_docx_read(fresh,got,&formatted) :
        rich ? wordpad_rtf_read(fresh,got,&formatted) : wordpad_doc_read(fresh,got,&doc);
    if (result!=DOC_OK) {
        error=docx ? (result==DOC_LIMIT ? "DOCX exceeds the import limit." :
                     result==DOC_VERSION ? "Unsupported DOCX package." :
                     result==DOC_PASSWORD ? "Encrypted DOCX documents are unsupported." :
                     result==DOC_MEMORY ? "Insufficient memory for DOCX." :
                     "Invalid or incomplete DOCX document.") : rich ? (result==DOC_LIMIT ? "RTF document exceeds the import limit." :
                     result==DOC_VERSION ? "Unsupported RTF code page." :
                     result==DOC_MEMORY ? "Insufficient memory for RTF." :
                     "Invalid or incomplete RTF document.") : doc_error(result);
        goto fail;
    }
    if (e->extra) HeapFree(GetProcessHeap(),0,e->extra);
    e->extra=0; e->extra_capacity=0;
    if (rich) {
        doc=formatted.doc; e->fonts=formatted.fonts;
        e->extra=formatted.attrs; e->extra_capacity=doc.capacity;
    } else wordpad_fonts_init(&e->fonts);
    HeapFree(GetProcessHeap(),0,fresh);
    fresh=doc.text; freshstyles=doc.styles; n=doc.length; capacity=doc.capacity;
    /* Confirm replacement the first time an imported file is changed.
       WordPad only reads the supported main-document formatting. */
    e->imported_doc=1;
    e->measured_px=0;
#else
    for (u32 i = 0; i < got; i++)
    {
        if (!fresh[i])
            goto fail;
        if (fresh[i] == '\r' && i + 1 < got && fresh[i + 1] == '\n')
            continue;
        fresh[n++] = fresh[i];
    }
    if(n>0x7ffffffeu)goto fail;
    freshstyles=HeapAlloc(GetProcessHeap(),0,(n+1)*2);if(!freshstyles)goto fail;
    if(rpt215(path)){if(!r215_decode(fresh,n,freshstyles,&n)){error="Unsupported or invalid RPT format";goto fail;}}
    else for(u32 i=0;i<n;i++)freshstyles[i]=0;
    fresh[n] = 0;
#endif
    if(e->styles215)HeapFree(GetProcessHeap(),0,e->styles215);
    e->styles215=freshstyles;e->stylecap215=n+1;e->typing215=0;
    if (e->data)
        HeapFree(GetProcessHeap(), 0, e->data);
    e->data = fresh;
    e->capacity = capacity;
    index_reset160(e);
    reset_history161(e);
    e->len = n;
    e->cursor = e->first = e->manual = 0;
    e->dirty = 0;
    strcopy(e->path, path, sizeof e->path);
    e->generation364=drive>='E'?(selection?selection->generation:fs->fat<<REDE69_GENERATION_SHIFT):0;
    e->mode = e->pending = 0;
#ifdef REDE_WORDPAD367
    e->anchor=e->selecting=e->left=e->total_cols=0;
    typing_at_cursor(e);
    status(e,docx?"DOCX document loaded.":rich?"RTF document loaded.":
             "DOC imported with basic character formatting.");
#else
    status(e, "File loaded");
#endif
    return 1;
fail:
    if (fresh)
        HeapFree(GetProcessHeap(), 0, fresh);
    if(freshstyles)HeapFree(GetProcessHeap(),0,freshstyles);
    status(e,error);
    return 0;
}
static int load(document159 *e,fat32 *fs,const char *path)
{
    return load_selected364(e,fs,path,0);
}
#ifndef REDE_LEGACY_FILE_PICKER_TEST
#ifdef REDE_WORDPAD367
static void format_rtf(document159 *e,unsigned cmd,unsigned font);
#endif
#include "editor_dialog364.h"
#endif
static void request(document159 *e, fat32 *fs, u32 cmd)
{
    if (e->mode)
    {
        if (cmd == 5 && (e->mode == 1 || e->mode == 2))
        {
            e->mode = e->pending = 0;
            status(e, "Canceled");
        }
        return;
    }
    switch (cmd)
    {
    case 1:
    case 2:
    case 5:
        e->pending = cmd;
        if (e->dirty)
        {
            e->mode = 3;
            status(e, "Save changes? Yes / No / Cancel");
        }
        else
            after(e, fs);
        break;
    case 3:
        if (!e->dirty && e->path[0])
        {
            status(e, "Unchanged - save skipped");
            break;
        }
        if (e->path[0] && !(e->path[0] == 'D' && e->path[1] == ':')
#ifdef REDE_WORDPAD367
            && !e->imported_doc && !(is_doc(e->path) && wordpad_has_extra(e))
#endif
            )
            save(e, fs, e->path);
        else
            dialog(e, fs, 2);
        break;
    case 4:
        dialog(e, fs, 2);
        break;
    default:
        break;
    }
}
static int selected_path166(document159 *e, char *out)
{
    char rel[128];
    const char *name = e->longname[0] ? e->longname : e->name;
    if (!join(rel, e->dir, name))
        return 0;
    return drive166(e) == 'C' ? (strcopy(out, rel, 128), 1) : absolute166(out, drive166(e), rel);
}
static void scroll166(document159 *e, u32 axis, u32 pos)
{
    if (axis > 1)
        return;
    u32 *offset = axis ? &e->fp : &e->dp;
    *offset = pos;
    page166(e);
}
#include "folders193.inc"
static void click(document159 *e, fat32 *fs, u32 id)
{
    if (e->mode == 4)
    {
        if (id == 1)
        {
            char path[128];
            if (selected_path166(e, path) && !save(e, fs, path))
                e->mode = 2;
        }
        else if (id == 2)
        {
            e->mode = 2;
            status(e, "Choose another file name");
        }
        else if (id == 3)
        {
            e->mode = e->pending = 0;
            status(e, "Canceled");
        }
        return;
    }
    if (e->mode == 3)
    {
        if (id == 1)
        {
            if (e->path[0] && !(e->path[0] == 'D' && e->path[1] == ':')
#ifdef REDE_WORDPAD367
            && !e->imported_doc && !(is_doc(e->path) && wordpad_has_extra(e))
#endif
            )
            {
                if (!save(e, fs, e->path))
                    e->mode = 3;
            }
            else
                dialog(e, fs, 2);
        }
        else if (id == 2)
            after(e, fs);
        else if (id == 3)
        {
            e->mode = e->pending = 0;
            status(e, "Canceled");
        }
        return;
    }
    if (e->mode != 1 && e->mode != 2)
        return;
    if (id >= F193_NEW && id <= F193_DELETE) { folder_action193(e,fs,id); return; }
    if (id == F193_NAMEFOCUS) { e->name_focus193=1; return; }
    if (id == 407) { e->name_focus193=0; return; }
    if (id >= F193_SELECT && id < F193_SELECT+24) { folder_select193(e,id-F193_SELECT,0); return; }
    if (id >= 330 && id < 354) { folder_select193(e,id-330,1); return; }
    if (id == 3)
    {
        e->mode = e->pending = 0;
        status(e, "Canceled");
        return;
    }
    if (id == 1)
    {
        char path[128];
        if (!selected_path166(e, path))
        {
            status(e, "Enter a valid file name");
            return;
        }
        if (e->mode == 1)
            load(e, fs, path);
        else
        {
            u32 d = drive166(e);
            const char *local = d == 'C' ? path : path + 3;
            char raw[128];
            fatfile file;
            if (d == 'D')
            {
                status(e, "WARNING: CD-ROM is read-only");
                return;
            }
            if (fs && mount166(fs, d) && shortpath(local, raw) && !fat_open(fs, raw, &file))
            {
                e->mode = 4;
                status(e, "Overwrite existing file?");
            }
            else
                save(e, fs, path);
        }
        return;
    }
    if (id == 4 || id == 5)
    {
        if (id == 4 && e->location_at)
            e->location_at--;
        else if (id == 5 && e->location_at + 1 < e->location_count)
            e->location_at++;
        else
            return;
        location166 *l = &e->locations[e->location_at];
        navigate166(e, fs, l->drive, l->dir, 0);
        return;
    }
    if (id >= 200 && id < 226)
    {
        u32 d = id - 200 + 'A';
        if (e->drives & (1u << (d - 'A')))
            navigate166(e, fs, d, "", 1);
        return;
    }
    u32 row, axis;
    if (id >= 100 && id < 124)
    {
        row = id - 100;
        axis = 0;
    }
    else if (id >= 130 && id < 154)
    {
        row = id - 130;
        axis = 1;
    }
    else if (id >= 10 && id < 15)
    {
        row = id - 10;
        axis = 0;
    }
    else if (id >= 20 && id < 25)
    {
        row = id - 20;
        axis = 1;
    }
    else
        return;
    u32 at = (axis ? e->fp : e->dp) + row;
    if (at >= e->counts[axis])
        return;
    const char *n = e->lists[axis][at].name;
    if (!axis)
    {
        char path[128];
        if (join(path, e->dir, n))
            navigate166(e, fs, drive166(e), path, 1);
    }
    else
    {
        strcopy(e->name, n, 16);
        strcopy(e->longname, n, 128);
        e->name_cursor193=length(e->longname);
        e->name_focus193=1;
    }
}
static unsigned format_value215(unsigned s,unsigned cmd){
    if(cmd>=20&&cmd<=27)return (s&~R215_COLOR)|((cmd-20)<<6);
    if(cmd==19)return 0;
    unsigned b=1u<<(cmd-13);return (s^b)&~(cmd==17?R215_SUP:cmd==18?R215_SUB:0u);
}
static void format215(document159 *e,u32 cmd){
    u32 a,b;span161(e,&a,&b);unsigned v=format_value215(a<b?style215(e,a):e->typing215,cmd);
    if(a==b){
        e->typing215=v;
#ifdef REDE_WORDPAD367
        if (cmd==19) e->typing_extra=WP_DEFAULT_ATTR;
#endif
        status(e,"Typing format changed");return;
    }
    while(a&&((u8)e->data[a]&0xc0)==0x80)a--;
    while(b<e->len&&((u8)e->data[b]&0xc0)==0x80)b++;
    unsigned oldtyping=e->typing215;unsigned n=b-a;
    if(replace161(e,a,n,e->data+a,n)){
        change161 *c=e->undo;
        for(u32 i=0;i<n;i++){
            unsigned k=2*n+2*i,old=(u8)c->bytes[k]|((unsigned)(u8)c->bytes[k+1]<<8),next;
            if(cmd>=20||cmd==19)next=format_value215(old,cmd);
            else {unsigned mask=1u<<(cmd-13);next=(old&~mask)|(v&mask);if(cmd==17)next&=~R215_SUP;if(cmd==18)next&=~R215_SUB;}
            e->styles215[a+i]=(uint16_t)next;c->bytes[k+2*n]=(char)next;c->bytes[k+2*n+1]=(char)(next>>8);
#ifdef REDE_WORDPAD367
            uint32_t attrs=edit_extra(c,i);
            if (cmd==19) attrs=(attrs&(WP_ALIGN_MASK|WP_SOFT_BREAK))|WP_DEFAULT_ATTR;
            e->extra[a+i]=attrs;
            set_edit_extra(c,n+i,e->extra[a+i]);
#endif
        }
#ifdef REDE_WORDPAD367
        e->extra[e->len]=c->tail_after=c->tail_before;
        if (cmd==19) e->typing_extra=WP_DEFAULT_ATTR;
#endif
        e->anchor=a;e->cursor=b;e->selecting=1;e->typing215=v;status(e,"Formatting applied");
    }else {e->typing215=oldtyping;status(e,"WARNING: Formatting failed");}
}
#ifdef REDE_WORDPAD367
static void format_rtf(document159 *e,unsigned cmd,unsigned font)
{
    u32 a,b;
    span161(e,&a,&b);
    int align=cmd>=WP_ALIGN_COMMAND;
    uint32_t value, mask;
    if (align) {
        value=(cmd-WP_ALIGN_COMMAND)<<24; mask=WP_ALIGN_MASK;
    } else if (cmd>=WP_SIZE_COMMAND) {
        value=(uint32_t)wp_sizes[cmd-WP_SIZE_COMMAND]<<8; mask=65535u<<8;
    } else {
        value=font; mask=127;
    }
    if (!align && a==b) {
        if (a==e->len && (!a || hard_break(e,a-1))) {
            if (!replace161(e,a,0,0,0)) {
                status(e,"WARNING: Formatting failed.");
                return;
            }
            e->extra[a]=e->undo->tail_after=(e->undo->tail_before&~mask)|value;
        }
        e->typing_extra=(e->typing_extra&~mask)|value;
        status(e,cmd>=WP_SIZE_COMMAND?"Typing size changed.":"Typing font changed.");
        return;
    }
    u32 cursor=e->cursor, anchor=e->anchor, selecting=e->selecting;
    if (align) {
        a=paragraph_start(e,a);
        if (b==a || !b || !hard_break(e,b-1) || cursor==anchor || !selecting) {
            while (b<e->len && !hard_break(e,b)) ++b;
            if (b<e->len) ++b;
        }
    }
    int tail=align && b==e->len && (a==b || !b || !hard_break(e,b-1));
    if (align && cursor==e->len && !selecting) tail=1;
    u32 n=b-a;
    if (!replace161(e,a,n,n?e->data+a:0,n)) {
        status(e,"WARNING: Formatting failed.");
        return;
    }
    change161 *c=e->undo;
    for (u32 i=0;i<n;++i) {
        u32 k=2*n+2*i;
        uint16_t old=(uint16_t)((u8)c->bytes[k]|((u8)c->bytes[k+1]<<8));
        e->styles215[a+i]=old;
        c->bytes[k+2*n]=(char)old; c->bytes[k+2*n+1]=(char)(old>>8);
        uint32_t next=(edit_extra(c,i)&~mask)|value;
        e->extra[a+i]=next;
        set_edit_extra(c,n+i,next);
    }
    c->tail_after=tail?(c->tail_before&~mask)|value:c->tail_before;
    e->extra[e->len]=c->tail_after;
    e->cursor=cursor; e->anchor=anchor; e->selecting=selecting;
    if (!align) e->typing_extra=(e->typing_extra&~mask)|value;
    status(e,align?"Paragraph alignment applied.":"Character formatting applied.");
}
#endif

static void print215(document159 *e){
    e->job215=0;
#ifdef REDE_RICH215
    if(!e->len){status(e,"Nothing to print");return;}
    char *p=HeapAlloc(GetProcessHeap(),0,PRINT207_MAX);if(p){
        unsigned n=r215_encode((const u8*)e->data,e->styles215,e->len,p,PRINT207_MAX);
        if(n)e->job215=editor_print214((const u8*)p,n,1);
        HeapFree(GetProcessHeap(),0,p);
    }
#endif
    status(e,e->job215?"Print job saved; sending to host":"WARNING: Print staging failed");
}
static void edit_command161(document159 *e, u32 cmd)
{
    u32 a, b;
    span161(e, &a, &b);
    int ok = 1;
    if(cmd>=13&&cmd<=27){format215(e,cmd);return;}
    if(cmd==28){print215(e);return;}
#ifdef REDE_WORDPAD367
    if (cmd>=WP_FONT_COMMAND && cmd<WP_ALIGN_COMMAND+4) {
        format_rtf(e,cmd,cmd-WP_FONT_COMMAND);
        return;
    }
    if (cmd==WP_TTF_COMMAND) {
        editor_begin364(e,3);
        return;
    }
#endif
    switch (cmd)
    {
    case 6:
        ok = history161(e, 0);
        break;
    case 7:
        ok = history161(e, 1);
        break;
    case 8:
    case 9:
        if (a == b)
            return;
        ok = RedeClipboardSet(e->data + a, b - a);
        if (ok && cmd == 8)
            ok = replace161(e, a, b - a, 0, 0);
        break;
    case 10:
    {
        u32 n = RedeClipboardSize();
        if (!n)
            return;
        char *p = HeapAlloc(GetProcessHeap(), 0, n);
        if (!p)
        {
            ok = 0;
            break;
        }
        ok = RedeClipboardGet(p, n);
        u32 k = 0;
        if (ok)
        {
            for (u32 i = 0; i < n; i++)
            {
                if (!p[i]
#ifdef REDE_WORDPAD367
                    || ((u8)p[i]<32 && p[i]!='\r' && p[i]!='\n' && p[i]!='\t')
#endif
                   )
                {
                    ok = 0;
                    break;
                }
                if (p[i] == '\r' && i + 1 < n && p[i + 1] == '\n')
                    continue;
#ifdef REDE_WORDPAD367
                p[k++]=p[i]=='\r' ? '\n' : p[i];
#else
                p[k++]=p[i];
#endif
            }
#ifdef REDE_WORDPAD367
            if (ok) {
                unsigned i=0;
                while (i<k) {
                    unsigned c, bytes=wordpad_utf8_read(p+i,k-i,&c);
                    if (!bytes) break;
                    i+=bytes;
                }
                if (i<k) {
                    char *utf8=k<=WORDPAD_DOC_LIMIT/3 ? HeapAlloc(GetProcessHeap(),0,k*3) : 0;
                    ok=0;
                    if (utf8) {
                        unsigned bytes=0;
                        for (i=0; i<k; ++i)
                            bytes+=wordpad_utf8_write(utf8+bytes,wordpad_keyboard_char((u8)p[i]));
                        ok=replace161(e,a,b-a,utf8,bytes);
                        HeapFree(GetProcessHeap(),0,utf8);
                    }
                } else ok=replace161(e,a,b-a,p,k);
            }
#else
            if (ok) ok=replace161(e,a,b-a,p,k);
#endif
        }
        HeapFree(GetProcessHeap(), 0, p);
        break;
    }
    case 11:
        e->anchor = 0;
        e->cursor = e->len;
        e->selecting = 1;
        e->manual = 0;
        return;
#ifndef REDE_WORDPAD367
    case 12:
        e->total_cols = 0;
        e->nowrap ^= 1;
        e->left = e->first = 0;
        e->manual = 0;
        e->index_cols = 0;
        return;
#endif
    default:
        return;
    }
    status(e,
           ok ? (e->dirty ? "Modified" : "Ready") : "WARNING: Edit or clipboard operation failed");
}
static u32 point161(document159 *, u32, u32);
#ifdef REDE_WORDPAD367
static unsigned wordpad_px(uint32_t attrs)
{
    unsigned h=(wp_size(attrs)*2+1)/3; /* Half-points at 96 DPI. */
    return h<6 ? 6 : h>48 ? 48 : h;
}
static unsigned wordpad_code(const document159 *e,u32 offset)
{
    unsigned code=0xfffd;
    (void)wordpad_utf8_read(e->data+offset,e->len-offset,&code);
    return code;
}
static u32 wordpad_advance(document159 *e,u32 offset)
{
    uint32_t attrs=extra_at(e,offset);
    unsigned code=wordpad_code(e,offset), slot=wp_font(attrs);
    unsigned px=wordpad_px(attrs), style=style215(e,offset);
    unsigned width=wp_ttf_advance(&e->fonts,code,slot,px,style);
    u32 next=next_cell(e,offset,e->len);
    if (code<32 || next==e->len || (u8)e->data[next]<32)
        return width;
    uint32_t following=extra_at(e,next);
    /* Bold, italic, subscript and superscript change the face or its scale.
       Colour and decorations leave the glyph pair intact. */
    const unsigned face_style=R215_B|R215_I|R215_SUB|R215_SUP;
    if (wp_size(attrs)!=wp_size(following) || ((style^style215(e,next))&face_style))
        return width;
    int adjust=wp_ttf_pair_adjust(&e->fonts,code,wordpad_code(e,next),
                                  slot,wp_font(following),px,style);
    return (u32)((int)width+adjust);
}
static u32 wordpad_width(document159 *e,u32 start,u32 end)
{
    u32 width=0;
    for (u32 i=start;i<end;i=next_cell(e,i,end))
        width+=wordpad_advance(e,i);
    return width;
}
static u32 wordpad_line_width(document159 *e,u32 line)
{
    line160 *index=&e->index[line];
    if (!index->pixel_width_plus_one)
        index->pixel_width_plus_one=1+wordpad_width(e,index->start,index->start+line_length160(e,line));
    return index->pixel_width_plus_one-1;
}
static u32 wordpad_indent(document159 *e,u32 line)
{
    u32 first=line;
    while (first && !hard_break(e,e->index[first].start-1)) --first;
    unsigned align=wp_align(extra_at(e,e->index[first].start));
    if (align!=WP_CENTER && align!=WP_RIGHT)
        return 0;
    unsigned width=wordpad_line_width(e,line);
    if (width>=e->cols)
        return 0;
    unsigned spare=e->cols-width;
    return align==WP_CENTER ? spare/2 : spare-1;
}
static u32 wordpad_column(document159 *e,u32 line,u32 offset)
{
    return wordpad_indent(e,line)+wordpad_width(e,e->index[line].start,offset);
}
static u32 wordpad_point(document159 *e,u32 line,u32 target)
{
    u32 x=wordpad_indent(e,line), start=e->index[line].start, end=start+line_length160(e,line);
    for (u32 i=start;i<end;i=next_cell(e,i,end))
    {
        u32 width=wordpad_advance(e,i);
        if (target<x+(width+1)/2)
            return i;
        x+=width;
    }
    return end;
}
#endif
static void key(document159 *e, fat32 *fs, u32 ch, u32 scan)
{
    if (e->mode)
    {
        if (ch == 27)
        {
            click(e, fs, 3);
            return;
        }
        if (e->mode == 3 || e->mode == 4)
        {
            if (ch == 'y' || ch == 'Y')
                click(e, fs, 1);
            else if (ch == 'n' || ch == 'N')
                click(e, fs, 2);
            return;
        }
        if (ch == 13)
        {
            click(e, fs, 1);
            return;
        }
        scan &= 255u;
        if (ch==14 || ch==24 || ch==3 || ch==22 || ch==1 || (!ch && scan==0x53 && !e->name_focus193)) {
            folder_action193(e,fs,ch==14?F193_NEW:ch==24?F193_CUT:ch==3?F193_COPY:ch==22?F193_PASTE:ch==1?F193_ALL:F193_DELETE); return;
        }
        if (ch==9) { e->name_focus193 ^= 1; return; }
        if (!e->name_focus193 && !ch) return;
        e->name_focus193=1;
        if (!e->longname[0] && e->name[0]) { strcopy(e->longname,e->name,128); e->name_cursor193=length(e->longname); }
        u32 n=length(e->longname), at=e->name_cursor193;
        if(at>n) at=n;
        if (!ch && scan==0x4b) { if(at) --at; }
        else if (!ch && scan==0x4d) { if(at<n) ++at; }
        else if (!ch && scan==0x47) at=0;
        else if (!ch && scan==0x4f) at=n;
        else if (ch==8 && at) { --at; for(u32 i=at;i<n;i++) e->longname[i]=e->longname[i+1]; }
        else if (!ch && scan==0x53 && at<n) { for(u32 i=at;i<n;i++) e->longname[i]=e->longname[i+1]; }
        else if(ch>=32 && ch<=126 && n+1<sizeof e->longname) { for(u32 i=n+1;i>at;i--) e->longname[i]=e->longname[i-1]; e->longname[at++]=(char)ch; }
        e->name_cursor193=at;
        strcopy(e->name,e->longname,16);
        return;
    }
    e->manual = 0;
    u32 shift = scan & 0x100u;
    scan &= 255;
    if(ch==2||ch==21||ch==16){edit_command161(e,ch==2?13:ch==21?15:28);return;}
    if (ch == 15)
    {
        request(e, fs, 2);
        return;
    }
    if (ch == 19)
    {
        request(e, fs, 3);
        return;
    }
    if (ch == 14)
    {
        request(e, fs, 1);
        return;
    }
    if (ch == 26 || ch == 25 || ch == 24 || ch == 3 || ch == 22 || ch == 1)
    {
        edit_command161(e, ch == 26   ? 6
                           : ch == 25 ? 7
                           : ch == 24 ? 8
                           : ch == 3  ? 9
                           : ch == 22 ? 10
                                      : 11);
        return;
    }
    u32 a, b;
    span161(e, &a, &b);
    if (!ch && (scan == 0x4b || scan == 0x4d || scan == 0x48 || scan == 0x50 || scan == 0x47 ||
                scan == 0x4f))
    {
        if (shift)
        {
            if (!e->selecting)
                e->anchor = e->cursor;
            e->selecting = 1;
        }
        else
        {
            e->selecting = 0;
            if (a != b && (scan == 0x4b || scan == 0x4d))
            {
                e->cursor = scan == 0x4b ? a : b;
#ifdef REDE_WORDPAD367
                typing_at_cursor(e);
#endif
                return;
            }
        }
        if (scan == 0x4b && e->cursor)
            e->cursor=previous_cell(e,e->cursor);
        else if (scan == 0x4d && e->cursor < e->len)
            e->cursor=next_cell(e,e->cursor,e->len);
        else if (index_build160(e))
        {
#ifdef REDE_WORDPAD367
            u32 line=index_find160(e,e->cursor,0);
            if (scan==0x47)
                e->cursor=e->index[line].start;
            else if (scan==0x4f)
                e->cursor=e->index[line].start+line_length160(e,line);
            else if ((scan==0x48 && line) || (scan==0x50 && line+1<e->index_count))
            {
                u32 x=wordpad_column(e,line,e->cursor);
                e->cursor=wordpad_point(e,scan==0x48 ? line-1 : line+1,x);
            }
#else
            u32 line = index_find160(e, e->cursor, 0), col = cell_count(e,e->index[line].start,e->cursor);
            if (!e->nowrap && e->cols && (scan == 0x48 || scan == 0x50) && e->visual_count)
            {
                u32 vr = visual_find161(e, e->cursor, line, e->cols),
                    vc = cell_count(e,e->visual_offsets[vr],e->cursor);
                if ((scan == 0x48 && vr) || (scan == 0x50 && vr + 1 < e->visual_count))
                {
                    vr = scan == 0x48 ? vr - 1 : vr + 1;
                    u32 start = e->visual_offsets[vr], l = index_find160(e, start, 0),
                        end = e->index[l].start + line_length160(e, l);
                    if (vr + 1 < e->visual_count && e->visual_offsets[vr + 1] < end)
                        end = previous_cell(e,e->visual_offsets[vr+1]);
                    e->cursor = cell_offset(e,start,end,vc);
                }
                return;
            }
            if (scan == 0x47)
                e->cursor = e->index[line].start;
            else if (scan == 0x4f)
                e->cursor = e->index[line].start + line_length160(e, line);
            else if ((scan == 0x48 && line) || (scan == 0x50 && line + 1 < e->index_count))
            {
                line = scan == 0x48 ? line - 1 : line + 1;
                u32 n = line_length160(e, line);
                e->cursor = cell_offset(e,e->index[line].start,e->index[line].start+n,col);
            }
#endif
        }
#ifdef REDE_WORDPAD367
        typing_at_cursor(e);
#endif
        return;
    }
    if (ch == 8 || (!ch && scan == 0x53))
    {
        if (a == b)
        {
            if (ch == 8 && a)
                a=previous_cell(e,a);
            else if (!ch && b < e->len)
                b=next_cell(e,b,e->len);
        }
        if (a == b)
            return;
        if (!replace161(e, a, b - a, 0, 0))
            status(e, "Insufficient document memory");
        else
            status(e, e->dirty ? "Modified" : "Ready");
        return;
    }
    if (ch == 13)
        ch = 10;
    if (ch != 10 && ch != 9 && (ch < 32 || ch > 255))
        return;
#ifdef REDE_WORDPAD367
    char utf8[4];
    unsigned bytes=wordpad_utf8_write(utf8,wordpad_keyboard_char(ch));
    if (!replace161(e,a,b-a,utf8,bytes))
#else
    char c = (char)ch;
    if (!replace161(e, a, b - a, &c, 1))
#endif
        status(e, "Insufficient document memory");
    else
        status(e, e->dirty ? "Modified" : "Ready");
}
/* Visual row and physical line are separate; scrolling does not move caret. */
static void layout(document159 *e, u32 cols, u32 rows, int wheel)
{
#ifdef REDE_WORDPAD367
    unsigned max_cols=WP_VIEW_WIDTH;
#else
    unsigned max_cols=100;
#endif
    if (!cols || !rows || cols > max_cols || rows > 34)
        return;
    e->cols = cols;
    e->rows = rows;
    u32 wrap = cols, cr = 0, cc = 0, row = 0;
    if (!index_build160(e))
    {
        status(e, "Insufficient line index memory");
        return;
    }
    row = e->nowrap ? e->index_count - 1 : visual_end160(e, wrap);
    u32 line = index_find160(e, e->cursor, 0);
    cr = visual_find161(e, e->cursor, line, wrap);
    u32 start=visual_start161(e,cr,line,wrap);
#ifdef REDE_WORDPAD367
    (void)start;
    cc=wordpad_column(e,line,e->cursor);
#else
    cc=cell_count(e,start,e->cursor);
#endif
    if (e->nowrap)
    {
        u32 max = cc + 1;
        if (e->total_cols > max)
            max = e->total_cols; /* recompute max only after edits */
        if (e->width_revision != e->revision || !e->total_cols)
        {
            max = 0;
            for (u32 i = 0; i < e->index_count; i++)
            {
#ifdef REDE_WORDPAD367
                u32 n=wordpad_line_width(e,i)+1;
#else
                u32 start=e->index[i].start, n=cell_count(e,start,start+line_length160(e,i))+1;
#endif
                if (n > max)
                    max = n;
            }
            e->width_revision = e->revision;
        }
        e->total_cols = max;
    }
    else
    {
        e->left = 0;
        e->total_cols = cols;
    }
    e->total_rows = row + 1;
    u32 last = row >= rows ? row - rows + 1 : 0;
    if (wheel)
    {
        e->manual = 1;
        if (wheel > 0)
        {
            u32 n = (u32)wheel;
            e->first = n > e->first ? 0 : e->first - n;
        }
        else
        {
            u32 n = (u32)(-(wheel + 1)) + 1;
            e->first = n > last || e->first > last - n ? last : e->first + n;
        }
    }
    if (!e->manual)
    {
        if (cr < e->first)
            e->first = cr;
        else if (cr - e->first >= rows)
            e->first = cr - rows + 1;
        if (cc < e->left)
            e->left = cc;
        else if (cc - e->left >= cols)
            e->left = cc - cols + 1;
    }
    if (e->first > last)
        e->first = last;
    u32 h = e->total_cols > cols ? e->total_cols - cols : 0;
    if (e->left > h)
        e->left = h;
    line = e->nowrap ? e->first : index_find160(e, e->first, 1);
    e->view = visual_start161(e, e->first, line, wrap);
    e->row = cr >= e->first && cr - e->first < rows && cc >= e->left && cc - e->left < cols
                 ? cr - e->first
                 : 0xffffffffu;
    e->col = cc >= e->left && cc - e->left < cols ? cc - e->left : 0;
}
#ifndef REDE_WORDPAD367
static u32 row_end161(document159 *e, u32 row, u32 line, u32 start)
{
    u32 end = e->index[line].start + line_length160(e, line);
    if (!e->nowrap)
    {
        u32 next = e->visual_count && row + 1 < e->visual_count ? e->visual_offsets[row + 1]
                                                                : cell_offset(e,start,end,e->cols);
        if (next < end)
            end = next;
    }
    return end;
}
#else
static unsigned wordpad_height(document159 *e)
{
    if (!e->measured_px || e->metric_revision!=e->revision) {
        unsigned px=12;
        if (e->extra) for (u32 i=0;i<e->len;i=next_cell(e,i,e->len)) {
            unsigned h=wordpad_px(extra_at(e,i));
            if (h>px) px=h;
            if (px==48) break;
        }
        else px=wordpad_px(WP_DEFAULT_ATTR);
        e->measured_px=px;
        e->metric_revision=e->revision;
    }
    unsigned typed=wordpad_px(e->typing_extra);
    return typed>e->measured_px ? typed : e->measured_px;
}

#endif

static u32 point161(document159 *e, u32 row, u32 col)
{
    if (!index_build160(e) || !e->cols)
        return e->cursor;
    u32 v = e->first + row;
    if (v >= e->total_rows)
        return e->len;
#ifdef REDE_WORDPAD367
    return wordpad_point(e,v,e->left+col);
#else
    u32 line = e->nowrap ? v : index_find160(e, v, 1), start = visual_start161(e, v, line, e->cols),
        end = row_end161(e, v, line, start);
    if (!e->nowrap && end < e->index[line].start + line_length160(e,line) && end>start)
        end=previous_cell(e,end);
    return cell_offset(e,start,end,e->left+col);
#endif
}
/* Compute bars in the application, not via multiple ring transitions. */
static void relayout161(document159 *e, int wheel)
{
    if (!e->base_cols)
    {
        layout(e, e->cols, e->rows, wheel);
        return;
    }
    if (!index_build160(e))
        return;
    u32 c = e->base_cols, r = e->base_rows, bars = 0;
    if (e->nowrap)
    {
        layout(e, c, r, 0);
        if (e->total_cols > c)
        {
            bars |= 2;
            r = e->small_rows;
        }
        if (e->index_count > r)
        {
            bars |= 1;
            c = e->small_cols;
        }
        if (e->total_cols > c)
        {
            bars |= 2;
            r = e->small_rows;
        }
        if (e->index_count > r)
        {
            bars |= 1;
            c = e->small_cols;
        }
    }
    else
    {
        if (e->index_count > r || visual_end160(e, c) + 1 > r)
        {
            bars |= 1;
            c = e->small_cols;
        }
    }
    e->bars = bars;
    layout(e, c, r, wheel);
}
static char *number(char *p, u32 n)
{
    char tmp[10];
    u32 i = 0;
    do
    {
        tmp[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i)
        *p++ = tmp[--i];
    return p;
}
#ifdef REDE_WORDPAD367
static wordpad_draw *wordpad_push(document159 *e,editor159_wire *w)
{
    if (w->wordpad_draw_count==e->draw_capacity)
    {
        unsigned capacity=e->draw_capacity ? e->draw_capacity*2 : 256;
        const unsigned limit=(WP_VIEW_WIDTH+2*WP_MASK_WIDTH+4)*34;
        if (capacity>limit) capacity=limit;
        if (capacity<=w->wordpad_draw_count)
            return 0;
        wordpad_draw *draw=HeapReAlloc(GetProcessHeap(),0,e->draw,capacity*sizeof *draw);
        if (!draw)
            return 0;
        e->draw=draw;
        e->draw_capacity=capacity;
    }
    return &e->draw[w->wordpad_draw_count++];
}
static void wordpad_snapshot(document159 *e,editor159_wire *w,u32 a,u32 b)
{
    unsigned px=wordpad_height(e);
    /* Each tile has room for a left overhang and up to two ems of ink. */
    w->wordpad_cell=2*px+WP_MASK_PAD;
    w->wordpad_line=px+4;
    w->wordpad_draw_va=w->wordpad_draw_count=0;
    clear(w->wordpad_rows,sizeof w->wordpad_rows);
    wp_ttf_begin(w);
    if (e->cols && index_build160(e))
        for (u32 r=0;r<e->rows && e->first+r<e->total_rows;r++)
        {
            u32 line=e->first+r, start=e->index[line].start, end=start+line_length160(e,line);
            u32 x=wordpad_indent(e,line), limit=e->left+e->cols;
            wordpad_draw_row *row=&w->wordpad_rows[r];
            row->start=w->wordpad_draw_count;
            for (u32 i=start;i<end && x<limit+WP_MASK_PAD;i=next_cell(e,i,end))
            {
                u32 width=wordpad_advance(e,i), right=x+width;
                int selected=a<b && i>=a && i<b;
                // Include ink overhang from the glyph just outside the viewport.
                if (right+WP_MASK_PAD>e->left)
                {
                    if (selected && x<limit && right>e->left)
                    {
                        if (!row->select_hi)
                            row->select_lo=x>e->left ? (uint16_t)(x-e->left) : 0;
                        row->select_hi=(uint16_t)((right<limit ? right : limit)-e->left);
                    }
                    unsigned code=wordpad_code(e,i), style=style215(e,i);
                    if ((code!=' ' && code!='\t') || (style&12))
                    {
                        wordpad_draw *draw=wordpad_push(e,w);
                        if (!draw)
                            break;
                        uint32_t attrs=extra_at(e,i);
                        unsigned slot=wp_font(attrs), glyph_px=wordpad_px(attrs);
                        unsigned face=slot<e->fonts.count?e->fonts.entries[slot].family:WP_SERIF;
                        int relative=x>=e->left ? (int)(x-e->left) : -(int)(e->left-x);
                        *draw=(wordpad_draw){.x=(int16_t)relative,
                            .style=(uint16_t)(style|(selected?512u:0)),
                            .fallback=(u8)wordpad_rtf_display(code), .px=(u8)((face<<6)|glyph_px)};
                        wp_ttf_cell(w,draw,&e->fonts,code,slot,glyph_px,style);
                    }
                }
                x=right;
            }
            if (a<b && end<e->len && a<=end && b>end && x>=e->left && x<limit)
            {
                if (!row->select_hi)
                    row->select_lo=(uint16_t)(x-e->left);
                row->select_hi=(uint16_t)(x-e->left+1);
            }
            row->count=w->wordpad_draw_count-row->start;
        }
    if (w->wordpad_draw_count)
        w->wordpad_draw_va=(u32)(uintptr_t)e->draw;
    wp_ttf_end(w);
}
#endif
static void snapshot(document159 *e, editor159_wire *w)
{
    clear(&w->view, sizeof w->view);
    clear(w->position, sizeof w->position);
    /* The metadata prefix has the exact pointer-free Stage158 layout. */
    _Static_assert(offsetof(document159, data) == offsetof(editor158, data), "wire prefix");
    for (u32 i = 0; i < offsetof(editor158, data); i++)
        ((u8 *)&w->view)[i] = ((const u8 *)e)[i];
    w->drives = e->drives;
    w->drive = drive166(e);
    w->dialog_rows = e->dialog_rows ? e->dialog_rows : ED158_ROWS;
    w->dir_total = e->counts[0];
    w->file_total = e->counts[1];
    w->name_cursor193=e->name_cursor193;
    w->name_focus193=e->name_focus193;
    w->dir_selected193=0;
    clear(w->dialog_dirs, sizeof w->dialog_dirs);
    clear(w->dialog_files, sizeof w->dialog_files);
    strcopy(w->dialog_name, e->longname[0] ? e->longname : e->name, sizeof w->dialog_name);
    if (e->mode == 1 || e->mode == 2)
    {
        for (u32 i = 0; i < w->dialog_rows; i++)
        {
            if (e->dp + i < e->counts[0]) {
                strcopy(w->dialog_dirs[i], e->lists[0][e->dp + i].name, ED166_LABEL);
                if(e->lists[0][e->dp+i].selected) w->dir_selected193 |= 1u<<i;
            }
            if (e->fp + i < e->counts[1])
                strcopy(w->dialog_files[i], e->lists[1][e->fp + i].name, ED166_LABEL);
        }
    }
    w->flags = (e->nowrap ? 0 : 1) | (e->undo ? 2 : 0) | (e->redo ? 4 : 0) | (e->bars << 4);
    w->cols = e->cols;
    w->rows = e->rows;
    u32 a, b;
    span161(e, &a, &b);
    if (a != b)
        w->flags |= 8;
    w->first = e->first;
    w->left = e->left;
    w->total_rows = e->total_rows;
    w->total_cols = e->total_cols;
    for (u32 r = 0; r < 34; r++)
    {
        w->sel_lo[r] = w->sel_hi[r] = 0;
    }
    w->job215=e->job215;e->job215=0;
#ifdef REDE_WORDPAD367
    wordpad_snapshot(e,w,a,b);
#else
    u32 n=0;
    clear(w->styles215,sizeof w->styles215);
    w->wordpad_cell=w->wordpad_line=w->wordpad_mask_va=w->wordpad_masks=0;
    w->wordpad_draw_va=w->wordpad_draw_count=0;
    if (e->cols && index_build160(e))
    {
        u32 wrap = e->cols;
        for (u32 r = 0; r < e->rows && e->first + r < e->total_rows; r++)
        {
            u32 v = e->first + r, l = e->nowrap ? v : index_find160(e, v, 1),
                origin = visual_start161(e, v, l, wrap);
            u32 end=row_end161(e,v,l,origin),
                start=cell_offset(e,origin,end,e->left),stop=cell_offset(e,start,end,e->cols);
            u32 mark=stop;
            if (end==e->index[l].start+line_length160(e,l) && end<e->len &&
                stop==end && cell_count(e,start,stop)<e->cols)
                ++mark;
            if (a<b && a<mark && b>start) {
                w->sel_lo[r]=a>start ? cell_count(e,start,a) : 0;
                w->sel_hi[r]=cell_count(e,start,b<mark ? b : mark);
            }
            for (u32 i=start; i<stop && n<ED158_CAP-2; i=next_cell(e,i,stop)) {
                w->styles215[n]=(uint16_t)style215(e,i);
                w->view.data[n++]=e->data[i];
            }
            w->view.data[n++] = '\n';
        }
    }
#endif
    w->view.view = 0;
    w->view.row = e->row;
    w->view.col = e->col;
    u32 line = 1, col = 1;
    if (index_build160(e))
    {
        line = index_find160(e, e->cursor, 0) + 1;
        col = cell_count(e,e->index[line-1].start,e->cursor)+1;
    }
    else
        for (u32 i = 0; i < e->cursor; i++)
        {
            if (e->data[i] == '\n')
            {
                line++;
                col = 1;
            }
            else
                col++;
        }
    char *p = number(w->position, line);
    *p++ = ' ';
    *p++ = ':';
    *p++ = ' ';
    p = number(p, col);
    *p = 0;
}
#if defined(REDE_WORDPAD367) && !defined(REDE_LEGACY_FILE_PICKER_TEST)
static unsigned wp_question379;

static void wp_ask379(document159 *e,unsigned mode)
{
    static rede_app_dialog379 dialog;
    dialog=(rede_app_dialog379){.buttons=mode==45?1u:mode==3?3u:2u,.title="WordPad"};
    strcopy(dialog.label,mode==45?"WordPad for ReactOS DE":
            mode==3?"Save changes to the document?":"Replace the existing file?",sizeof dialog.label);
    if (mode==45) strcopy(dialog.detail,"Ersteller: Jens Kallup",sizeof dialog.detail);
    strcopy(dialog.caption[0],mode==45?"OK":"Yes",sizeof dialog.caption[0]);
    strcopy(dialog.caption[1],"No",sizeof dialog.caption[1]);
    strcopy(dialog.caption[2],"Cancel",sizeof dialog.caption[2]);
    if (file_dialog364(APP379_START,&dialog,sizeof dialog)<0) {
        if (mode!=45) { e->mode=0; e->pending=0; }
        status(e,"Could not open the WordPad dialog.");
    } else wp_question379=mode;
}

static int wp_answer379(document159 *e)
{
    if (!wp_question379) return 0;
    static rede_dialog_answer379 answer;
    int result=file_dialog364(APP379_RESULT,&answer,sizeof answer);
    if (result==REDE_SAVE_WAITING) return 1;
    unsigned mode=wp_question379;
    wp_question379=0;
    if (mode!=45) click(e,&volume,result==REDE_SAVE_WRITTEN?answer.choice:3);
    return 1;
}
#endif

/* Serialized PE entry; only a snapshot, never the document pointer, leaves Ring 3. */
u32 graph_editor_entry(editor159_wire *w)
{
    if (!w || w->version != ED159_ABI || w->op > ED_FILE_EVENT364)
        return 1;
    document159 *e = &document;
#ifdef REDE_WORDPAD367
    wp_ttf_event();
#endif
    e->slot193=w->slot;
    u32 op=w->op;
    if (e->file_dialog_mode364 && op!=0 && op!=5 && op!=ED_FILE_EVENT364) op=1;
    switch (op)
    {
    case 0:
        free_lists166(e);
        reset_history161(e);
        if (e->visual_offsets)
            HeapFree(GetProcessHeap(), 0, e->visual_offsets);
        if (e->index)
            HeapFree(GetProcessHeap(), 0, e->index);
        if (e->data)
            HeapFree(GetProcessHeap(), 0, e->data);
        if(e->styles215)HeapFree(GetProcessHeap(),0,e->styles215);
#ifdef REDE_WORDPAD367
        if (e->extra) HeapFree(GetProcessHeap(),0,e->extra);
        wp_ttf_reset();
        if (e->draw) HeapFree(GetProcessHeap(),0,e->draw);
#endif
        clear(e, sizeof *e);
#ifdef REDE_WORDPAD367
        e->typing_extra=WP_DEFAULT_ATTR;
        e->nowrap=1;
        wordpad_fonts_init(&e->fonts);
#ifndef REDE_LEGACY_FILE_PICKER_TEST
        wp_question379=0;
#endif
#endif
        status(e, "New document");
        break;
    case 2:
        /* The actual list/load/save/folder action mounts its own target. */
        key(e, &volume, w->a, w->b);
        break;
    case 3:
#if defined(REDE_WORDPAD367) && !defined(REDE_LEGACY_FILE_PICKER_TEST)
        if (w->a==45 && !e->mode && !wp_question379) { wp_ask379(e,45); break; }
#endif
        if (w->a >= 6 && !e->mode)
            edit_command161(e, w->a);
        else
            request(e, &volume, w->a);
        break;
    case 4:
        click(e, &volume, w->a);
        break;
    case 5: {
#ifdef REDE_WORDPAD367
        const unsigned max_cols=WP_VIEW_WIDTH;
#else
        const unsigned max_cols=100;
#endif
        if ((w->a & 65535) && (w->a & 65535) <= max_cols && (w->b & 65535) && (w->b & 65535) <= 34)
        {
            e->base_cols = w->a & 65535;
            e->base_rows = w->b & 65535;
            e->small_cols = w->a >> 16;
            e->small_rows = w->b >> 16;
            if (!e->small_cols || e->small_cols > e->base_cols)
                e->small_cols = e->base_cols;
            if (!e->small_rows || e->small_rows > e->base_rows)
                e->small_rows = e->base_rows;
            relayout161(e, 0);
        }
        break;
    }
    case 6:
        layout(e, e->cols, e->rows, (int)w->a);
        break;
    case 8:
        if (!e->mode)
        {
            u32 target = point161(e, w->a & 0xffffu, w->b);
            if (!(w->a >> 16))
            {
                e->anchor = target;
                e->selecting = 1;
            }
            e->cursor = target;
#ifdef REDE_WORDPAD367
            typing_at_cursor(e);
#endif
            e->manual = 1;
            layout(e, e->cols, e->rows, 0);
        }
        break;
    case 9:
        if (!e->mode)
        {
            e->manual = 1;
            if (w->b)
                e->left = w->a;
            else
                e->first = w->a;
            layout(e, e->cols, e->rows, 0);
        }
        break;
    case 10:
        if (e->mode == 1 || e->mode == 2)
            scroll166(e, w->b, w->a);
        break;
    case 11:
        if ((e->mode == 1 || e->mode == 2) && w->a && w->a <= ED166_LIST_ROWS)
        {
            e->dialog_rows = w->a;
            page166(e);
        }
        break;
#ifndef REDE_LEGACY_FILE_PICKER_TEST
    case ED_FILE_EVENT364:
#ifdef REDE_WORDPAD367
        if (!w->a && wp_answer379(e)) break;
#endif
        editor_dialog_event364(e,&volume,w->a);
        break;
#endif
    default:
        break;
    }
    if (!e->mode && (w->op == 2 || w->op == 3 || w->op == 4 || w->op==ED_FILE_EVENT364))
        relayout161(e, 0);
    e->slot193=w->slot;
#if defined(REDE_WORDPAD367) && !defined(REDE_LEGACY_FILE_PICKER_TEST)
    if (!wp_question379 && (e->mode==3 || e->mode==4)) wp_ask379(e,e->mode);
#endif
    snapshot(e, w);
#if defined(REDE_WORDPAD367) && !defined(REDE_LEGACY_FILE_PICKER_TEST)
    if (wp_question379) w->view.mode=0;
#endif
    return 0;
}
