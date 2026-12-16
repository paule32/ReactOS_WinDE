#ifndef REDE_BRANCHES265_H
#define REDE_BRANCHES265_H
#include "preproc218.h"

/* In an editor process only one document is indexed at a time. Reuse the
   scratch storage, never the macro count, between passes and MDI children. */
typedef struct
{
    pp218_macro *macro;
    unsigned macros;
    pp218_pos where;
    char date[16], time[16], error[256];
} eval266;
#if defined(APP160_ROLE)
#define PP_TARGET266 PP218_GUI
#else
#define PP_TARGET266 PP218_TEXT
#endif
#include "directives266.h"
#undef PP_TARGET266
static pp218_macro scratch_macros266[PP218_MACROS];
static char line266[PP218_LINE];

typedef struct include266 include266;
typedef struct
{
    char root[256];
    unsigned media, count, generation;
    include266 *files;
} includes266;
typedef struct
{
    const unsigned char *data;
    int gap, skip;
    pp218_frame frame;
    unsigned overflow, physical, visits;
    int continued, previous;
    unsigned pending;
    eval266 vars;
    includes266 *includes;
} branches265;

#if defined(REDE_DYNAMIC_EDITOR) || (defined(APP160_ROLE) && APP160_ROLE == 17)
#include "include266.h"
static char expanded266[PP218_LINE];
#else
static inline void clear_includes266(includes266 *cache)
{
    (void)cache;
}
#endif

static inline unsigned char view266(const unsigned char *data, int gap, int skip, int i)
{
    return data[i < gap ? i : i + skip];
}
static inline unsigned char byte265(const branches265 *s, int i)
{
    return view266(s->data, s->gap, s->skip, i);
}

/* In #if expressions && is logical AND. Elsewhere it starts a dBASE comment.
   Read only the prefix before the operator, including across the text gap. */
static inline int condition_line266(const unsigned char *data, int gap, int skip, int at)
{
    int i = at;
    while (i > 0 && (unsigned)(at - i) < PP218_LINE)
    {
        unsigned char c = view266(data, gap, skip, i - 1);
        if (c == 10 || c == 13)
            break;
        --i;
    }
    if ((unsigned)(at - i) == PP218_LINE)
        return 0;
    if (!i && at >= 3 && view266(data, gap, skip, 0) == 0xef &&
        view266(data, gap, skip, 1) == 0xbb && view266(data, gap, skip, 2) == 0xbf)
        i = 3;
    while (i < at && pp266_sp(view266(data, gap, skip, i)))
        ++i;
    if (i == at || view266(data, gap, skip, i++) != '#')
        return 0;
    while (i < at && pp266_sp(view266(data, gap, skip, i)))
        ++i;
    return at - i >= 2 && pp266_upper(view266(data, gap, skip, i)) == 'I' &&
           pp266_upper(view266(data, gap, skip, i + 1)) == 'F' &&
           (i + 2 == at || !pp266_ident(view266(data, gap, skip, i + 2)));
}

/* Each file owns its conditional stack, but all active includes modify
   the same macro namespace, in source order. No user code is executed. */
static int directive266(branches265 *s, pp218_frame *v, unsigned *overflow, const char *path,
                        unsigned depth, unsigned row)
{
    eval266 *p = &s->vars;
    p->macro = scratch_macros266;
    p->where.line = row;
    char cmd[64], name[64];
    char *arg = line266;
    while (pp266_sp(*arg))
        ++arg;
    unsigned k = pp266_word(arg, cmd, sizeof cmd);
    if (!k)
        return !v->active;
    arg = pp266_trim(arg + k);
    pp266_comment_tail(arg);
    arg = pp266_trim(arg);
    int before = !v->active;
    int open = pp266_eq(cmd, "if") || pp266_eq(cmd, "ifdef") || pp266_eq(cmd, "ifndef");
    if (*overflow || (open && v->level == PP218_DEPTH))
    {
        if (open)
            ++*overflow;
        else if (pp266_eq(cmd, "endif"))
            --*overflow;
    }
    else if (open)
    {
        int yes = 0;
        if (v->active)
        {
            if (pp266_eq(cmd, "if"))
            {
                if (!pp266_condition(p, arg, &yes))
                    yes = -1;
            }
            else
            {
                k = pp266_word(arg, name, sizeof name);
                if (!k || !pp266_alpha(*arg) || *pp266_trim(arg + k))
                    yes = -1;
                else
                {
                    int defined = pp266_builtin(name) || pp266_lookup(p, name) >= 0;
                    yes = defined != pp266_eq(cmd, "ifndef");
                }
            }
        }
        pp_enter265(v, yes);
    }
    else if (v->level && pp266_eq(cmd, "else"))
    {
        pp218_cond *c = &v->cond[v->level - 1];
        before = !c->parent;
        if (!c->seen_else)
        {
            pp_else265(v);
            if (c->active < 0)
                v->active = c->parent;
        }
    }
    else if (v->level && pp266_eq(cmd, "endif"))
    {
        pp_end265(v);
        before = !v->active;
    }
    else if (v->active && (pp266_eq(cmd, "define") || pp266_eq(cmd, "undef")))
        (void)pp266_set_macro(p, cmd, arg);
#if defined(REDE_DYNAMIC_EDITOR) || (defined(APP160_ROLE) && APP160_ROLE == 17)
    else if (v->active && path && pp266_eq(cmd, "include") && depth < PP218_DEPTH &&
             s->visits < PP218_FILES * PP218_DEPTH)
    {
        char *file = pp266_include_name(p, arg, expanded266);
        include266 *inc = file ? fetch266(s->includes, path, file) : 0;
        if (inc && !inc->busy)
        {
            ++s->visits;
            inc->busy = 1;
            pp218_frame child = {.active = 1};
            unsigned excess = 0;
            for (unsigned off = 0; off < inc->used;)
            {
                unsigned physical = 0;
                for (int j = 0; j < 4; ++j)
                    physical |= (unsigned)inc->directives[off++] << (8 * j);
                unsigned n = 0;
                do
                {
                    line266[n] = (char)inc->directives[off++];
                } while (line266[n++]);
                directive266(s, &child, &excess, inc->path, depth + 1, physical);
            }
            inc->busy = 0;
        }
    }
#else
    (void)path;
    (void)depth;
#endif
    return before;
}

/* Index only directives. Byte offsets also work with the text editor's gap.
   Backslash continuations are joined before looking up an include path. */
static int inactive265(branches265 *s, int first, int end, int block)
{
    int i = first, joined = s->continued;
    if (!first && end >= 3 && byte265(s, 0) == 0xef && byte265(s, 1) == 0xbb &&
        byte265(s, 2) == 0xbf)
        i += 3;
    ++s->physical;
    while (end > i && pp266_sp(byte265(s, end - 1)))
        --end;
    s->continued = end > i && byte265(s, end - 1) == '\\';
    if (!joined)
    {
        s->pending = 0;
        s->previous = !s->frame.active;
        while (i < end && pp266_sp(byte265(s, i)))
            ++i;
        if (block || i == end || byte265(s, i++) != '#')
            return s->previous;
        s->frame.physical = s->physical;
        s->pending = 1;
    }
    if (!s->pending)
        return s->previous;
    if (s->continued)
        --end;
    if (end - i > (int)(PP218_LINE - s->pending))
    {
        s->pending = 0;
        return s->previous;
    }
    while (i < end)
        line266[s->pending++ - 1] = (char)byte265(s, i++);
    if (s->continued)
        return s->previous;
    line266[s->pending - 1] = 0;
    s->pending = 0;
    const char *path = s->includes && s->includes->root[0] ? s->includes->root : 0;
    s->previous = directive266(s, &s->frame, &s->overflow, path, 1, s->frame.physical);
    return s->previous;
}
#endif
