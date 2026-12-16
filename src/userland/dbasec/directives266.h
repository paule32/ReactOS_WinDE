#ifndef REDE_DIRECTIVES266_H
#define REDE_DIRECTIVES266_H
/* Macro expansion, #if expressions and include names use the same rules in
   both editors and interpreters. The caller supplies eval266 and PP_TARGET266. */
#include <stdint.h>
static inline unsigned pp266_len(const char *s)
{
    unsigned n = 0;
    while (s[n])
        n++;
    return n;
}
static inline int pp266_sp(char c)
{
    return c == ' ' || c == '\t';
}
static inline int pp266_alpha(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
static inline int pp266_digit(char c)
{
    return c >= '0' && c <= '9';
}
static inline int pp266_ident(char c)
{
    return pp266_alpha(c) || pp266_digit(c);
}
static inline char pp266_upper(char c)
{
    return c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
}
static inline int pp266_eq(const char *a, const char *b)
{
    while (*a && pp266_upper(*a) == pp266_upper(*b))
    {
        a++;
        b++;
    }
    return !*a && !*b;
}
static inline void pp266_cp(char *d, const char *s, unsigned cap)
{
    unsigned i = 0;
    while (i + 1 < cap && s[i])
    {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
static inline char *pp266_trim(char *s)
{
    while (pp266_sp(*s))
        s++;
    unsigned n = pp266_len(s);
    while (n && pp266_sp(s[n - 1]))
        s[--n] = 0;
    return s;
}
static inline int pp266_fail(eval266 *p, const char *s)
{
    pp266_cp(p->error, s, sizeof p->error);
    return 0;
}
static inline int pp266_push(char *out, unsigned *n, unsigned cap, const char *s, unsigned k)
{
    if (k >= cap - *n)
        return 0;
    for (unsigned i = 0; i < k; i++)
        out[(*n)++] = s[i];
    out[*n] = 0;
    return 1;
}
static inline unsigned pp266_numstr(char *s, unsigned v)
{
    char tmp[12];
    unsigned n = 0, k = 0;
    do
    {
        tmp[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        s[k++] = tmp[--n];
    s[k] = 0;
    return k;
}
static inline int pp266_lookup(eval266 *p, const char *s)
{
    for (unsigned i = 0; i < p->macros; i++)
        if (pp266_eq(s, p->macro[i].name))
            return (int)i;
    return -1;
}
static inline int pp266_builtin(const char *s)
{
    return pp266_eq(s, "__LINE__") || pp266_eq(s, "__DATE__") || pp266_eq(s, "__TIME__") ||
           pp266_eq(s, PP_TARGET266);
}
static inline unsigned pp266_word(const char *s, char *name, unsigned cap)
{
    unsigned n = 0;
    while (pp266_ident(s[n]))
        n++;
    if (n >= cap)
        return 0;
    for (unsigned i = 0; i < n; i++)
        name[i] = s[i];
    name[n] = 0;
    return n;
}
/* Object-like macros; protect strings and comments; bounded recursion. */
static inline int pp266_expand(eval266 *p, const char *s, char *out, unsigned *n, unsigned depth,
                               int condition, int *block)
{
    if (depth > PP218_DEPTH)
        return pp266_fail(p, "Recursive macro expansion or depth limit");
    while (*s)
    {
        if (*block)
        {
            const char *a = s;
            while (*s && !(s[0] == '*' && s[1] == '/'))
                s++;
            if (*s)
            {
                s += 2;
                *block = 0;
            }
            if (!pp266_push(out, n, PP218_LINE, a, (unsigned)(s - a)))
                goto large;
            continue;
        }
        if (s[0] == '/' && s[1] == '*')
        {
            *block = 1;
            if (!pp266_push(out, n, PP218_LINE, s, 2))
                goto large;
            s += 2;
            continue;
        }
        if ((s[0] == '/' && s[1] == '/') ||
            (!condition && ((s[0] == '&' && s[1] == '&') || (s[0] == '*' && s[1] == '*'))))
        {
            if (!condition && !pp266_push(out, n, PP218_LINE, s, pp266_len(s)))
                goto large;
            break;
        }
        if (*s == '\'' || *s == '"')
        {
            const char *a = s;
            char quote = *s++;
            while (*s)
            {
                if (*s++ == quote)
                {
                    if (*s == quote)
                    {
                        s++;
                        continue;
                    }
                    break;
                }
            }
            if (!pp266_push(out, n, PP218_LINE, a, (unsigned)(s - a)))
                goto large;
            continue;
        }
        if (pp266_alpha(*s))
        {
            char name[64];
            unsigned k = pp266_word(s, name, sizeof name);
            if (!k)
            {
                while (pp266_ident(*s))
                {
                    if (!pp266_push(out, n, PP218_LINE, s++, 1))
                        goto large;
                }
                continue;
            }
            /* defined(NAME) in #if must examine the name before expansion. */
            if (condition && pp266_eq(name, "defined"))
            {
                s += k;
                while (pp266_sp(*s))
                    s++;
                int par = *s == '(';
                if (par)
                {
                    s++;
                    while (pp266_sp(*s))
                        s++;
                }
                k = pp266_word(s, name, sizeof name);
                if (!k || !pp266_alpha(*s))
                    return pp266_fail(p, "Expected identifier after defined");
                s += k;
                while (pp266_sp(*s))
                    s++;
                if (par && *s++ != ')')
                    return pp266_fail(p, "Expected ) after defined");
                if (!pp266_push(out, n, PP218_LINE,
                                (pp266_lookup(p, name) >= 0 || pp266_builtin(name)) ? "1" : "0", 1))
                    goto large;
                continue;
            }
            int m = pp266_lookup(p, name);
            char buf[32];
            const char *rep = 0;
            if (pp266_eq(name, PP_TARGET266))
                rep = "1";
            else if (pp266_eq(name, "__LINE__"))
            {
                pp266_numstr(buf, p->where.line);
                rep = buf;
            }
            else if (pp266_eq(name, "__DATE__") || pp266_eq(name, "__TIME__"))
            {
                unsigned j = 0;
                buf[j++] = '"';
#ifdef PP_CLOCK267
                PP_CLOCK267();
#endif
                const char *v = pp266_eq(name, "__DATE__") ? p->date : p->time;
                while (*v && j < sizeof buf - 2)
                    buf[j++] = *v++;
                buf[j++] = '"';
                buf[j] = 0;
                rep = buf;
            }
            else if (m >= 0)
                rep = p->macro[m].value;
            if (rep)
            {
                int b = 0;
                if (!pp266_expand(p, rep, out, n, depth + 1, condition, &b))
                    return 0;
            }
            else if (!pp266_push(out, n, PP218_LINE, s, k))
                goto large;
            s += k;
            continue;
        }
        if (!pp266_push(out, n, PP218_LINE, s++, 1))
            goto large;
    }
    return 1;
large:
    return pp266_fail(p, "Expanded line exceeds 32767 bytes");
}
/* ## concatenates simple identifier/number tokens or two quoted strings.
 * Do not interpret ## inside strings or comments. */
static inline int pp266_paste(eval266 *p, char *s, int condition, int began)
{
    unsigned joins = 0;
    for (unsigned i = 0, block = (unsigned)began; s[i];)
    {
        if (block)
        {
            if (s[i] == '*' && s[i + 1] == '/')
            {
                block = 0;
                i += 2;
            }
            else
                i++;
            continue;
        }
        if (s[i] == '/' && s[i + 1] == '*')
        {
            block = 1;
            i += 2;
            continue;
        }
        if (s[i] == '\'' || s[i] == '"')
        {
            char q = s[i++];
            while (s[i])
            {
                if (s[i++] == q)
                {
                    if (s[i] == q)
                    {
                        i++;
                        continue;
                    }
                    break;
                }
            }
            continue;
        }
        if ((s[i] == '/' && s[i + 1] == '/') ||
            (!condition && ((s[i] == '&' && s[i + 1] == '&') || (s[i] == '*' && s[i + 1] == '*'))))
            break;
        if (s[i] != '#')
        {
            i++;
            continue;
        }
        if (s[i + 1] != '#')
            return pp266_fail(p, "Single # is not token concatenation; use ##");
        unsigned l = i, r = i + 2;
        while (l && pp266_sp(s[l - 1]))
            l--;
        while (pp266_sp(s[r]))
            r++;
        if (!l || !s[r])
            return pp266_fail(p, "Missing ## operand");
        if ((s[l - 1] == '"' || s[l - 1] == '\'') && s[r] == s[l - 1])
        {
            l--;
            r++;
        }
        else if (!pp266_ident(s[l - 1]) || !pp266_ident(s[r]))
            return pp266_fail(p, "Incompatible ## operands");
        if (++joins > 1024)
            return pp266_fail(p, "Token concatenation limit");
        unsigned k = l;
        while ((s[k++] = s[r++]))
        {
        }
        i = 0;
        block = (unsigned)began;
    }
    return 1;
}
typedef struct
{
    const char *s;
    int bad;
    unsigned depth;
} expr266;
typedef struct
{
    int32_t n;
    int string;
    char text[256];
} value266;
static inline void pp266_ws(expr266 *e)
{
    while (pp266_sp(*e->s))
        e->s++;
}
static inline int pp266_eat(expr266 *e, const char *op)
{
    pp266_ws(e);
    unsigned i = 0;
    while (op[i] && e->s[i] == op[i])
        i++;
    if (op[i])
        return 0;
    e->s += i;
    return 1;
}
static value266 pp266_expression(expr266 *, int, int);
static value266 pp266_atom(expr266 *e, int eval)
{
    value266 v = {0};
    pp266_ws(e);
    if (pp266_eat(e, "("))
    {
        if (++e->depth > 64)
        {
            e->bad = 1;
            return v;
        }
        v = pp266_expression(e, 1, eval);
        e->depth--;
        if (!pp266_eat(e, ")"))
            e->bad = 1;
        return v;
    }
    if (pp266_eat(e, "!") || pp266_eat(e, "-"))
    {
        char op = e->s[-1];
        if (++e->depth > 64)
        {
            e->bad = 1;
            return v;
        }
        v = pp266_atom(e, eval);
        e->depth--;
        if (eval && (v.string || (op == '-' && v.n == INT32_MIN)))
            e->bad = 1;
        else if (eval)
            v.n = op == '!' ? !v.n : -v.n;
        return v;
    }
    if (pp266_eat(e, "+"))
    {
        if (++e->depth > 64)
        {
            e->bad = 1;
            return v;
        }
        v = pp266_atom(e, eval);
        e->depth--;
        return v;
    }
    if (*e->s == '"' || *e->s == '\'')
    {
        char q = *e->s++;
        unsigned n = 0;
        v.string = 1;
        while (*e->s && *e->s != q)
        {
            if (n == 255)
            {
                e->bad = 1;
                return v;
            }
            v.text[n++] = *e->s++;
        }
        if (*e->s != q)
            e->bad = 1;
        else
            e->s++;
        return v;
    }
    if (pp266_digit(*e->s))
    {
        uint32_t n = 0;
        while (pp266_digit(*e->s))
        {
            unsigned d = (unsigned)(*e->s++ - '0');
            if (n > (2147483647u - d) / 10)
            {
                e->bad = 1;
                return v;
            }
            n = n * 10 + d;
        }
        v.n = (int32_t)n;
        return v;
    }
    if (pp266_alpha(*e->s))
    {
        while (pp266_ident(*e->s))
            e->s++;
        return v;
    }
    e->bad = 1;
    return v;
}
static inline int pp266_cmp(const char *a, const char *b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}
static value266 pp266_expression(expr266 *e, int min, int eval)
{
    static const char *ops[] = {"||", "&&", "==", "!=", "<>", "<=", ">=", "<",
                                ">",  "+",  "-",  "*",  "/",  "%",  "="};
    static const unsigned prec[] = {1, 2, 3, 3, 3, 4, 4, 4, 4, 5, 5, 6, 6, 6, 3};
    value266 a = pp266_atom(e, eval);
    while (!e->bad)
    {
        pp266_ws(e);
        int op = -1;
        for (unsigned k = 0; k < sizeof prec / sizeof prec[0]; k++)
        {
            const char *s = e->s;
            if (pp266_eat(e, ops[k]))
            {
                e->s = s;
                op = (int)k;
                break;
            }
        }
        if (op < 0 || (int)prec[op] < min)
            break;
        e->s += pp266_len(ops[op]);
        int rhs = eval && !(op == 0 && a.n) && !(op == 1 && !a.n);
        value266 b = pp266_expression(e, (int)prec[op] + 1, rhs);
        if (!eval)
            continue;
        if (op <= 1)
        {
            if (a.string || (rhs && b.string))
                e->bad = 1;
            a.n = op == 0 ? (a.n || b.n) : (a.n && b.n);
            a.string = 0;
            continue;
        }
        if (op <= 8 || op == 14)
        {
            if (a.string != b.string)
            {
                e->bad = 1;
                continue;
            }
            int c = a.string ? pp266_cmp(a.text, b.text) : a.n > b.n ? 1 : a.n < b.n ? -1 : 0;
            a.n = op == 2 || op == 14  ? c == 0
                  : op == 3 || op == 4 ? c != 0
                  : op == 5            ? c <= 0
                  : op == 6            ? c >= 0
                  : op == 7            ? c < 0
                                       : c > 0;
            a.string = 0;
            continue;
        }
        if (a.string || b.string)
        {
            e->bad = 1;
            continue;
        }
        int64_t n = 0;
        if (op == 9)
            n = (int64_t)a.n + b.n;
        else if (op == 10)
            n = (int64_t)a.n - b.n;
        else if (op == 11)
            n = (int64_t)a.n * b.n;
        else if (!b.n || (a.n == INT32_MIN && b.n == -1))
        {
            e->bad = 1;
            continue;
        }
        else
            n = op == 12 ? a.n / b.n : a.n % b.n;
        if (n < INT32_MIN || n > INT32_MAX)
            e->bad = 1;
        else
            a.n = (int32_t)n;
    }
    return a;
}
static inline int pp266_condition(eval266 *p, const char *s, int *result)
{
    char out[PP218_LINE] = {0};
    unsigned n = 0;
    int b = 0;
    if (!pp266_expand(p, s, out, &n, 0, 1, &b) || !pp266_paste(p, out, 1, 0))
        return 0;
    expr266 e = {out, 0, 0};
    value266 v = pp266_expression(&e, 1, 1);
    pp266_ws(&e);
    if (e.bad || *e.s || v.string)
        return pp266_fail(p, "Invalid #if expression");
    *result = v.n != 0;
    return 1;
}
static inline void pp266_comment_tail(char *s)
{
    for (unsigned i = 0; s[i]; i++)
    {
        if (s[i] == '\'' || s[i] == '"')
        {
            char q = s[i++];
            while (s[i] && s[i] != q)
                i++;
            if (!s[i])
                break;
        }
        else if (s[i] == '/' && s[i + 1] == '/')
        {
            s[i] = 0;
            break;
        }
    }
}
static inline void pp266_skipped_comment(const char *s, int *block)
{
    while (*s)
    {
        if (*block)
        {
            if (s[0] == '*' && s[1] == '/')
            {
                *block = 0;
                s += 2;
            }
            else
                s++;
            continue;
        }
        if (s[0] == '/' && s[1] == '*')
        {
            *block = 1;
            s += 2;
            continue;
        }
        if ((s[0] == '/' && s[1] == '/') || (s[0] == '&' && s[1] == '&') ||
            (s[0] == '*' && s[1] == '*'))
            break;
        if (*s == '\'' || *s == '"')
        {
            char q = *s++;
            while (*s)
            {
                if (*s++ == q)
                {
                    if (*s == q)
                    {
                        s++;
                        continue;
                    }
                    break;
                }
            }
        }
        else
            s++;
    }
}

static inline int pp266_set_macro(eval266 *p, const char *cmd, char *s)
{
    char name[64];
    unsigned k = pp266_word(s, name, sizeof name);
    if (!k || !pp266_alpha(*s) || pp266_builtin(name))
        return pp266_fail(p, "Invalid or reserved macro name");
    int m = pp266_lookup(p, name);
    char *rep = pp266_trim(s + k);
    if (pp266_eq(cmd, "undef"))
    {
        if (*rep)
            return pp266_fail(p, "Unexpected #undef operand");
        if (m >= 0)
            p->macro[m] = p->macro[--p->macros];
        return 1;
    }
    if (s[k] == '(')
        return pp266_fail(p, "Function-like macros not supported");
    if (pp266_len(rep) >= sizeof p->macro[0].value)
        return pp266_fail(p, "Macro replacement too long");
    if (m < 0)
    {
        if (p->macros == PP218_MACROS)
            return pp266_fail(p, "Macro table full");
        m = (int)p->macros++;
    }
    pp266_cp(p->macro[m].name, name, 64);
    pp266_cp(p->macro[m].value, rep, 1024);
    return 1;
}
static inline char *pp266_include_name(eval266 *p, const char *s, char *expanded)
{
    unsigned z = 0;
    int b = 0;
    expanded[0] = 0;
    if (!pp266_expand(p, s, expanded, &z, 0, 0, &b) || !pp266_paste(p, expanded, 0, 0))
        return 0;
    char *q = pp266_trim(expanded);
    z = pp266_len(q);
    if (z < 3 || q[0] != '"' || q[z - 1] != '"')
    {
        pp266_fail(p, "Expected quoted include filename");
        return 0;
    }
    q[z - 1] = 0;
    return q + 1;
}
#endif
