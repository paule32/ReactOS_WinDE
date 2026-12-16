#include "preproc218.h"
#include <stdint.h>
#ifdef REDE_DBASEW262
#include "alloc262.h"
#endif
#ifdef REDE_BC267
#include "bytecode267.h"
#define PP_CLOCK267() db_volatile267()
#endif
typedef pp218 eval266;
#ifdef REDE_DBASEW262
#define PP_TARGET266 PP218_GUI
#else
#define PP_TARGET266 PP218_TEXT
#endif
#include "directives266.h"
#undef PP_TARGET266
static unsigned file_id(pp218 *p, const char *s)
{
    for (unsigned i = 0; i < p->files; i++)
        if (pp266_eq(p->names[i], s))
            return i;
    if (p->files == PP218_FILES)
        return PP218_FILES;
    unsigned i = p->files++;
    pp266_cp(p->names[i], s, 256);
    return i;
}
static int push_file(pp218 *p, const char *path, const unsigned char *src, unsigned size, int owned)
{
    if (p->depth == PP218_DEPTH)
        return pp266_fail(p, "Include depth exceeded (missing include guard?)");
#ifdef REDE_DBASEW262
    /* Bound repeated expansion of the same include as well as deep recursion. */
    if (size > PP218_CAP - p->input_bytes)
        return pp266_fail(p, "Aggregate include size exceeded");
    p->input_bytes += size;
#endif
    unsigned f = file_id(p, path);
    if (f == PP218_FILES)
        return pp266_fail(p, "Too many source files");
#ifdef REDE_BC267
    db_track267(path,src,size);
#endif
    pp218_frame *v = &p->frame[p->depth++];
    *v = (pp218_frame){
        .src = src, .file = f, .size = size, .physical = 1, .active = 1, .owned = owned};
    if (size >= 3 && src[0] == 0xef && src[1] == 0xbb && src[2] == 0xbf)
        v->at = 3;
    return 1;
}
static void pop_file(pp218 *p)
{
    pp218_frame *v = &p->frame[--p->depth];
    if (v->owned && p->release)
        p->release(p->ctx, (unsigned char *)v->src);
}
void pp218_abort(pp218 *p)
{
    while (p->depth)
        pop_file(p);
}
#ifdef REDE_DBASEW262
#include "lines262.inc"
#endif
static int process(pp218 *p)
{
    char line[PP218_LINE], expanded[PP218_LINE];
    while (p->depth)
    {
        pp218_frame *v = &p->frame[p->depth - 1];
        const unsigned char *src = v->src;
        unsigned size = v->size;
        if (v->at >= size)
        {
            p->where = (pp218_pos){v->file, v->physical};
            if (v->level)
                return pp266_fail(p, "Missing #endif");
            if (v->block)
                return pp266_fail(p, "Unterminated block comment");
            pop_file(p);
            continue;
        }
#ifdef REDE_DBASEW262
        if (++p->steps > PP218_CAP)
            return pp266_fail(p, "Preprocessor step limit exceeded");
        if (!(p->steps & 127u) && db_break263())
            return pp266_fail(p, "Interrupted");
        int skipped = skip_plain262(p, v);
        if (skipped < 0)
            return 0;
        if (skipped)
            continue;
#else
        if (++p->steps > 500000u)
            return pp266_fail(p, "Preprocessor step limit exceeded");
#endif
        unsigned n = 0, start = v->physical;
        p->where = (pp218_pos){v->file, start};
        expanded[0] = 0;
        for (;;)
        {
            while (v->at < size && src[v->at] != '\r' && src[v->at] != '\n')
            {
                if (!src[v->at])
                    return pp266_fail(p, "NUL in source");
                if (n + 1 >= sizeof line)
                    return pp266_fail(p, "Source line too long");
                line[n++] = (char)src[v->at++];
            }
            if (v->at < size)
            {
                unsigned c = src[v->at++];
                if (c == '\r' && v->at < size && src[v->at] == '\n')
                    v->at++;
                v->physical++;
            }
            unsigned end = n;
            while (end && pp266_sp(line[end - 1]))
                end--;
            if (end && line[end - 1] == '\\' && v->at < size)
            {
                n = end - 1;
                continue;
            }
            break;
        }
        line[n] = 0;
        char *s = line;
        while (pp266_sp(*s))
            s++;
        if (*s == '#' && !v->block)
        {
            s++;
            while (pp266_sp(*s))
                s++;
            char cmd[64];
            unsigned k = pp266_word(s, cmd, sizeof cmd);
            if (!k)
                return pp266_fail(p, "Invalid directive");
            s = pp266_trim(s + k);
            pp266_comment_tail(s);
            s = pp266_trim(s);
            if (pp266_eq(cmd, "if") || pp266_eq(cmd, "ifdef") || pp266_eq(cmd, "ifndef"))
            {
                if (v->level == PP218_DEPTH)
                    return pp266_fail(p, "Conditional nesting limit");
                int yes = 0;
                if (v->active)
                {
                    if (pp266_eq(cmd, "if"))
                    {
                        if (!pp266_condition(p, s, &yes))
                            return 0;
                    }
                    else
                    {
                        char name[64];
                        k = pp266_word(s, name, sizeof name);
                        if (!k || !pp266_alpha(*s) || *pp266_trim(s + k))
                            return pp266_fail(p, "Expected macro identifier");
                        yes = pp266_lookup(p, name) >= 0 || pp266_builtin(name);
                        if (pp266_eq(cmd, "ifndef"))
                            yes = !yes;
                    }
                }
                pp_enter265(v, yes);
                continue;
            }
            if (pp266_eq(cmd, "else"))
            {
                if (!v->level || v->cond[v->level - 1].seen_else || *s)
                    return pp266_fail(p, "Unexpected #else");
                pp_else265(v);
                continue;
            }
            if (pp266_eq(cmd, "endif"))
            {
                if (!v->level || *s)
                    return pp266_fail(p, "Unexpected #endif");
                pp_end265(v);
                continue;
            }
            if (!v->active)
                continue;
            if (pp266_eq(cmd, "define") || pp266_eq(cmd, "undef"))
            {
                if (!pp266_set_macro(p, cmd, s))
                    return 0;
                continue;
            }
            if (pp266_eq(cmd, "include"))
            {
                char *q = pp266_include_name(p, s, expanded);
                if (!q)
                    return 0;
                char resolved[256];
                unsigned char *data = 0;
                unsigned bytes = 0;
                if (!p->read || !p->read(p->ctx, p->names[v->file], q, resolved, &data, &bytes))
                {
                    unsigned k = 0;
                    p->error[0] = 0;
                    pp266_push(p->error, &k, sizeof p->error, "Cannot read include: ", 21);
                    unsigned count = pp266_len(q);
                    if (count >= sizeof p->error - k)
                        count = sizeof p->error - k - 1;
                    pp266_push(p->error, &k, sizeof p->error, q, count);
                    return 0;
                }
                if (!push_file(p, resolved, data, bytes, 1))
                {
                    if (p->release)
                        p->release(p->ctx, data);
                    return 0;
                }
                continue;
            }
            if (pp266_eq(cmd, "break"))
            {
                if (*s)
                    return pp266_fail(p, "Unexpected #break operand");
                if (++p->breaks > p->skip_breaks)
                    return PP218_PAUSED;
                continue;
            }
            if (pp266_eq(cmd, "info") || pp266_eq(cmd, "warn") || pp266_eq(cmd, "error"))
            {
                unsigned z = 0;
                int b = 0;
                if (!pp266_expand(p, s, expanded, &z, 0, 0, &b))
                    return 0;
                if (p->messages == PP218_MESSAGES)
                    return pp266_fail(p, "Diagnostic limit exceeded");
                pp218_message *m = &p->message[p->messages++];
                m->pos = p->where;
                m->level = pp266_eq(cmd, "info") ? 0 : pp266_eq(cmd, "warn") ? 1 : 2;
                pp266_cp(m->text, expanded, 256);
                if (m->level == 2)
                    return pp266_fail(p, expanded);
                continue;
            }
            return pp266_fail(p, "Unknown preprocessor directive");
        }
        if (!v->active)
        {
            pp266_skipped_comment(line, &v->block);
            continue;
        }
        unsigned z = 0;
        int began = v->block;
        if (!pp266_expand(p, line, expanded, &z, 0, 0, &v->block))
            return 0;
        if (!pp266_paste(p, expanded, 0, began))
            return 0;
        z = pp266_len(expanded);
#ifdef REDE_DBASEW262
        if (!record_line262(p))
            return 0;
        p->used = 0;
        pp266_push(p->out, &p->used, sizeof p->out, expanded, z);
        pp266_push(p->out, &p->used, sizeof p->out, "\n", 1);
        return PP218_OK;
#else
        if (p->lines == PP218_LINES || z + 1 >= PP218_CAP - p->used)
            return pp266_fail(p, "Preprocessed source capacity exceeded");
        p->map[p->lines++] = p->where;
        pp266_push(p->out, &p->used, PP218_CAP, expanded, z);
        pp266_push(p->out, &p->used, PP218_CAP, "\n", 1);
#endif
    }
    return PP218_OK;
}
#ifdef REDE_DBASEW262
/* The lexer pulls a fresh line only after consuming the previous newline.
   Include frames remain owned until EOF or explicit abort on parse errors. */
int pp_next262(pp218 *p)
{
    p->used = 0;
    int state = process(p);
    if (state == PP218_PAUSED)
        pp266_fail(p, "#break requires an interactive F2 session");
    if (state != PP218_OK)
        pp218_abort(p);
    return state;
}
int pp218_resume(pp218 *p)
{
    return pp_next262(p);
}
int pp218_run(pp218 *p, const char *path, const unsigned char *src, unsigned n, unsigned skip)
{
    pp218_abort(p);
    p->used = p->lines = p->files = p->macros = p->messages = p->breaks = 0;
    p->skip_breaks = skip;
    p->steps = p->run_count = p->input_bytes = 0;
    p->error[0] = p->out[0] = 0;
    p->where = (pp218_pos){0, 1};
    if (!push_file(p, path, src, n, 0))
        return PP218_ERROR;
    return pp_next262(p);
}
#else
int pp218_resume(pp218 *p)
{
    int rc = process(p);
    if (rc != PP218_PAUSED)
        pp218_abort(p);
    return rc;
}
int pp218_run(pp218 *p, const char *path, const unsigned char *src, unsigned n, unsigned skip)
{
    pp218_abort(p);
    p->used = p->lines = p->files = p->macros = p->messages = p->breaks = 0;
    p->skip_breaks = skip;
    p->steps = 0;
    p->error[0] = p->out[0] = 0;
    p->where = (pp218_pos){0, 1};
    if (!push_file(p, path, src, n, 0))
        return PP218_ERROR;
    return pp218_resume(p);
}
pp218_pos pp218_location(const pp218 *p, unsigned line)
{
    if (line && line <= p->lines)
        return p->map[line - 1];
    return p->where;
}

#endif
