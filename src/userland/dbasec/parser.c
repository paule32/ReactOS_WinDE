#include "parser.h"
typedef struct
{
    const unsigned char *p;
    unsigned n, i, line;
    const char *error;
} lexer;
typedef struct
{
    char name[DB_TEXT_CAP];
    unsigned line;
    int kind;
} token;
enum
{
    IDENT = 256,
    STRING,
    NUMBER
};
enum
{
    OP_NEW = 1,
    OP_CALL,
    OP_PRINT,
    OP_LITERAL,
    OP_MESSAGE,
    OP_TRY,
    OP_THROW,
    OP_CATCH,
    OP_ASSIGN,
    OP_NUMBER,
    OP_VAR,
    OP_TYPE,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_NEG,
    OP_CLASS,
    OP_METHOD,
    OP_SET,
    OP_BUTTON,
    OP_BIND,
    OP_DECLARE,
    OP_PROPERTY
};
typedef struct
{
    db_program *p;
    lexer l;
    token t;
    int scope;
    unsigned with_depth;
    token targets[8];
} parser;
static int alpha(unsigned c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
static int alnum(unsigned c)
{
    return alpha(c) || (c >= '0' && c <= '9');
}
static unsigned upper(unsigned c)
{
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}
static int equal(const char *a, const char *b)
{
    while (*a && upper((unsigned char)*a) == upper((unsigned char)*b))
    {
        a++;
        b++;
    }
    return !*a && !*b;
}
static void copy(char *d, const char *s)
{
    while ((*d++ = *s++))
    {
    }
}
static unsigned length(const char *s)
{
    unsigned n = 0;
    while (s[n])
        n++;
    return n;
}
static unsigned peek(lexer *l, unsigned ahead)
{
    return ahead < l->n - l->i ? l->p[l->i + ahead] : 0;
}
static void advance(lexer *l)
{
    if (l->i < l->n)
    {
        unsigned c = l->p[l->i++];
        if (c == '\n' || (c == '\r' && peek(l, 0) != '\n'))
            l->line++;
    }
}
static token next(lexer *l)
{
    token t = {{0}, l->line, 0};
    for (;;)
    {
        unsigned c = peek(l, 0), d = peek(l, 1);
        if (l->i == l->n)
            break;
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == ';')
        {
            advance(l);
            continue;
        }
        if ((c == '/' && d == '/') || (c == '&' && d == '&') || (c == '*' && d == '*'))
        {
            while (l->i < l->n && peek(l, 0) != '\n' && peek(l, 0) != '\r')
                advance(l);
            continue;
        }
        if (c == '/' && d == '*')
        {
            unsigned line = l->line;
            advance(l);
            advance(l);
            while (l->i < l->n && !(peek(l, 0) == '*' && peek(l, 1) == '/'))
                advance(l);
            if (l->i == l->n)
            {
                t.line = line;
                l->error = "Unterminated block comment";
                t.kind = -1;
                return t;
            }
            advance(l);
            advance(l);
            continue;
        }
        break;
    }
    t.line = l->line;
    if (l->i == l->n)
        return t;
    unsigned c = peek(l, 0), n = 0;
    if (alpha(c))
    {
        while (alnum(peek(l, 0)))
        {
            if (n == DB_NAME_CAP - 1)
            {
                l->error = "Identifier too long";
                t.kind = -1;
                return t;
            }
            t.name[n++] = (char)peek(l, 0);
            advance(l);
        }
        t.kind = IDENT;
        return t;
    }
    if (c >= '0' && c <= '9')
    {
        while (peek(l, 0) >= '0' && peek(l, 0) <= '9')
        {
            if (n == DB_NAME_CAP - 1)
            {
                l->error = "Numeric literal too long";
                t.kind = -1;
                return t;
            }
            t.name[n++] = (char)peek(l, 0);
            advance(l);
        }
        t.kind = NUMBER;
        return t;
    }
    if (c == '"' || c == '\'')
    {
        unsigned quote = c;
        advance(l);
        while (l->i < l->n)
        {
            c = peek(l, 0);
            if (c == quote)
            {
                advance(l);
                if (peek(l, 0) != quote)
                {
                    t.kind = STRING;
                    return t;
                }
            }
            else if (c == '\n' || c == '\r' || !c)
                break;
            if (n == DB_TEXT_CAP - 1)
            {
                l->error = "String literal too long";
                t.kind = -1;
                return t;
            }
            t.name[n++] = (char)c;
            advance(l);
        }
        l->error = "Unterminated string";
        t.kind = -1;
        return t;
    }
    if (c == '=' || c == '.' || c == '(' || c == ')' || c == '?' || c == '+' || c == '-' ||
        c == '*' || c == '/' || c == ',' || c == ':')
    {
        advance(l);
        t.kind = (int)c;
        return t;
    }
    l->error = "Unexpected character";
    t.kind = -1;
    return t;
}
static int keyword(token t, const char *s)
{
    return t.kind == IDENT && equal(t.name, s);
}
static int fail(parser *q, unsigned line, const char *e)
{
    q->p->error_line = line;
    q->p->error = q->l.error ? q->l.error : e;
    return 0;
}
static void step(parser *q)
{
    q->t = next(&q->l);
}
static int need(parser *q, int kind, const char *e)
{
    if (q->t.kind != kind)
        return fail(q, q->t.line, e);
    step(q);
    return 1;
}
static int word(parser *q, const char *s, const char *e)
{
    if (!keyword(q->t, s))
        return fail(q, q->t.line, e);
    step(q);
    return 1;
}
static int reserved(token t)
{
    return keyword(t, "CLASS") || keyword(t, "OF") || keyword(t, "ENDCLASS") || keyword(t, "TRY") ||
           keyword(t, "CATCH") || keyword(t, "FINALLY") || keyword(t, "ENDTRY") ||
           keyword(t, "END") || keyword(t, "NEW") || keyword(t, "THROW") || keyword(t, "RAISE") ||
           keyword(t, "WITH") || keyword(t, "ENDWITH") || keyword(t, "PROCEDURE") ||
           keyword(t, "RETURN") || keyword(t, "PUBLIC") || keyword(t, "PRIVATE") ||
           keyword(t, "PROTECTED");
}
static int identifier(parser *q, token *out, const char *e)
{
    if (q->t.kind != IDENT || reserved(q->t))
        return fail(q, q->t.line, e);
    *out = q->t;
    step(q);
    return 1;
}
static int find_class(const db_program *p, const char *s)
{
    if (equal(s, "FORM") || equal(s, "TWINDOW"))
        return DB_BASE_FORM;
    if (equal(s, "PUSHBUTTON") || equal(s, "TBUTTON"))
        return DB_BASE_BUTTON;
    if (equal(s, "TOBJECT"))
        return DB_BASE_OBJECT;
    if (equal(s, "EXCEPTION"))
        return DB_BASE_EXCEPTION;
    if (equal(s, "DIVIDEBYZEROEXCEPTION"))
        return DB_DIV_ZERO;
    if (equal(s, "OVERFLOWEXCEPTION"))
        return DB_OVERFLOW;
    if (equal(s, "TYPEEXCEPTION"))
        return DB_TYPE_ERROR;
    for (unsigned i = 0; i < p->count; i++)
        if (equal(s, p->classes[i].name))
            return (int)i;
    return -1;
}
static int save(parser *q, token t, unsigned *out)
{
    unsigned n = length(t.name) + 1;
    if (n > DB_POOL_CAP - q->p->pool_used)
        return fail(q, t.line, "String pool limit reached");
    *out = q->p->pool_used;
    copy(q->p->pool + *out, t.name);
    q->p->pool_used += n;
    return 1;
}
static db_instruction *emit(parser *q, unsigned op, unsigned line)
{
    db_program *p = q->p;
    if (p->code_count == DB_CODE_LIMIT)
    {
        fail(q, line, "Instruction limit reached");
        return 0;
    }
    db_instruction *i = &p->code[p->code_count++];
    *i = (db_instruction){op, line, 0, 0, 0, 0};
    return i;
}
static int path_part(parser *q, token *t, token part)
{
    unsigned n = length(t->name), m = length(part.name);
    if (n + m + 2 > DB_TEXT_CAP)
        return fail(q, part.line, "Member path too long");
    t->name[n] = '.';
    copy(t->name + n + 1, part.name);
    return 1;
}
static int path_tail(parser *q, token *t)
{
    while (q->t.kind == '.')
    {
        token part;
        step(q);
        if (!identifier(q, &part, "Expected member name") || !path_part(q, t, part))
            return 0;
    }
    return 1;
}
static int qualified(const char *s)
{
    while (*s)
        if (*s++ == '.')
            return 1;
    return 0;
}
static int with_target(parser *q, token *t)
{
    if (q->with_depth && !qualified(t->name) && !equal(t->name, "THIS"))
    {
        token base = q->targets[q->with_depth - 1];
        if (!path_part(q, &base, *t))
            return 0;
        *t = base;
    }
    return 1;
}
/* Expressions compile to bounded postfix instructions. Recursive syntax is
 * limited separately from TRY nesting; no guest recursion during execution. */
static int expr_add(parser *q, unsigned depth);
static int expr_atom(parser *q, unsigned depth)
{
    token t = q->t;
    db_instruction *j;
    if (depth >= DB_EXPR_LIMIT)
        return fail(q, t.line, "Expression nesting limit reached");
    if (t.kind == '(')
    {
        step(q);
        return expr_add(q, depth + 1) && need(q, ')', "Expected )");
    }
    if (t.kind == '-' || t.kind == '+')
    {
        step(q);
        if (!expr_atom(q, depth + 1))
            return 0;
        return t.kind == '+' || emit(q, OP_NEG, t.line) != 0;
    }
    if (t.kind == NUMBER)
    {
        unsigned n = 0;
        for (unsigned k = 0; t.name[k]; k++)
        {
            unsigned digit = (unsigned)(t.name[k] - '0');
            if (n > (2147483647u - digit) / 10u)
                return fail(q, t.line, "Integer literal out of range");
            n = n * 10u + digit;
        }
        step(q);
        j = emit(q, OP_NUMBER, t.line);
        if (!j)
            return 0;
        j->a = n;
        return 1;
    }
    if (t.kind == STRING)
    {
        step(q);
        j = emit(q, OP_LITERAL, t.line);
        return j && save(q, t, &j->a);
    }
    if (!identifier(q, &t, "Expected expression"))
        return 0;
    if (!path_tail(q, &t) || !with_target(q, &t))
        return 0;
    j = emit(q, qualified(t.name) ? OP_PROPERTY : OP_VAR, t.line);
    return j && save(q, t, &j->a);
}
static int expr_mul(parser *q, unsigned depth)
{
    if (!expr_atom(q, depth))
        return 0;
    while (q->t.kind == '*' || q->t.kind == '/')
    {
        token t = q->t;
        step(q);
        if (!expr_atom(q, depth) || !emit(q, t.kind == '*' ? OP_MUL : OP_DIV, t.line))
            return 0;
    }
    return 1;
}
static int expr_add(parser *q, unsigned depth)
{
    if (!expr_mul(q, depth))
        return 0;
    while (q->t.kind == '+' || q->t.kind == '-')
    {
        token t = q->t;
        step(q);
        if (!expr_mul(q, depth) || !emit(q, t.kind == '+' ? OP_ADD : OP_SUB, t.line))
            return 0;
    }
    return 1;
}
static int expression(parser *q, db_instruction *i)
{
    if (!expr_add(q, 0))
        return 0;
    i->b = q->p->code_count;
    return 1;
}
static int block(parser *q, unsigned depth);
static int try_block(parser *q, unsigned depth)
{
    unsigned line = q->t.line;
    step(q);
    if (depth == DB_TRY_LIMIT)
        return fail(q, line, "TRY nesting limit reached");
    db_instruction *i = emit(q, OP_TRY, line);
    if (!i || !block(q, depth + 1))
        return 0;
    i->a = q->p->code_count; /* end TRY / first CATCH marker */
    while (keyword(q->t, "CATCH"))
    {
        token type, var;
        unsigned cl = q->t.line;
        step(q);
        if (!need(q, '(', "Expected ( after CATCH") ||
            !identifier(q, &type, "Expected Exception type") ||
            !identifier(q, &var, "Expected exception variable") ||
            !need(q, ')', "Expected ) after CATCH"))
            return 0;
        db_instruction *h = emit(q, OP_CATCH, cl);
        if (!h || !save(q, var, &h->a) || !save(q, type, &h->c) || !block(q, depth + 1))
            return 0;
        h->b = q->p->code_count; /* next sibling handler or FINALLY */
    }
    i->b = q->p->code_count;
    if (keyword(q->t, "FINALLY"))
    {
        step(q);
        if (!block(q, depth + 1))
            return 0;
    }
    else if (i->a == i->b)
        return fail(q, q->t.line, "Expected CATCH or FINALLY");
    i->c = q->p->code_count;
    return word(q, "ENDTRY", "Expected ENDTRY");
}
static int class_body(parser *q);
static int statement(parser *q, unsigned depth)
{
    token t = q->t, other;
    db_instruction *i;
    if (keyword(t, "TRY"))
        return try_block(q, depth);
    if (keyword(t, "WITH"))
    {
        step(q);
        if (q->with_depth == 8)
            return fail(q, t.line, "WITH nesting limit reached");
        if (!need(q, '(', "Expected ( after WITH") ||
            !identifier(q, &other, "Expected WITH object") || !path_tail(q, &other) ||
            !need(q, ')', "Expected )"))
            return 0;
        q->targets[q->with_depth++] = other;
        while (q->t.kind && !keyword(q->t, "ENDWITH"))
        {
            if (!statement(q, depth))
                return 0;
        }
        q->with_depth--;
        return word(q, "ENDWITH", "Expected ENDWITH");
    }
    if (t.kind == '?' || keyword(t, "THROW") || keyword(t, "RAISE"))
    {
        step(q);
        i = emit(q, t.kind == '?' ? OP_PRINT : OP_THROW, t.line);
        if (!i)
            return 0;
        if (i->op == OP_THROW && keyword(q->t, "NEW"))
        {
            step(q);
            if (!identifier(q, &other, "Expected exception class") || !save(q, other, &i->a) ||
                !need(q, '(', "Expected ("))
                return 0;
            if (q->t.kind != ')' && !expression(q, i))
                return 0;
            i->b = q->p->code_count;
            return need(q, ')', "Expected )");
        }
        return expression(q, i);
    }
    if (!identifier(q, &t, "Expected executable statement") || !path_tail(q, &t) ||
        !with_target(q, &t))
        return 0;
    if (q->t.kind == '=')
    {
        step(q);
        if (keyword(q->t, "CLASS"))
        {
            step(q);
            if (!need(q, ':', "Expected ::") || !need(q, ':', "Expected ::") ||
                !identifier(q, &other, "Expected handler method"))
                return 0;
            i = emit(q, OP_BIND, t.line);
            return i && save(q, t, &i->a) && save(q, other, &i->b);
        }
        if (!keyword(q->t, "NEW"))
        {
            i = emit(q, qualified(t.name) ? OP_SET : OP_ASSIGN, t.line);
            return i && save(q, t, &i->a) && expression(q, i);
        }
        step(q);
        if (!identifier(q, &other, "Expected class name") || !need(q, '(', "Expected ("))
            return 0;
        if (equal(other.name, "PUSHBUTTON") || equal(other.name, "TBUTTON"))
        {
            token owner;
            if (!identifier(q, &owner, "Expected button owner") || !path_tail(q, &owner))
                return 0;
            i = emit(q, OP_BUTTON, t.line);
            if (!i || !save(q, t, &i->a) || !save(q, owner, &i->c))
                return 0;
            if (q->t.kind == ',')
            {
                step(q);
                if (!expression(q, i))
                    return 0;
            }
            i->b = q->p->code_count;
            return need(q, ')', "Expected )");
        }
        if (!need(q, ')', "Expected )"))
            return 0;
        i = emit(q, OP_NEW, t.line);
        return i && save(q, t, &i->a) && save(q, other, &i->b);
    }
    unsigned cut = 0;
    for (unsigned k = 0; t.name[k]; k++)
        if (t.name[k] == '.')
            cut = k;
    if (!cut || !need(q, '(', "Expected = or method call") || !need(q, ')', "Expected )"))
        return fail(q, t.line, "Expected = or method call");
    other = t;
    copy(other.name, t.name + cut + 1);
    t.name[cut] = 0;
    i = emit(q, OP_CALL, t.line);
    return i && save(q, t, &i->a) && save(q, other, &i->b);
}
static int block(parser *q, unsigned depth)
{
    while (q->t.kind)
    {
        if (q->t.kind < 0)
            return fail(q, q->t.line, "Invalid token");
        if (keyword(q->t, "CATCH") || keyword(q->t, "FINALLY") || keyword(q->t, "ENDTRY") ||
            keyword(q->t, "END"))
        {
            if (depth)
                return 1;
            return fail(q, q->t.line, "Unexpected exception block terminator");
        }
        if (keyword(q->t, "CLASS"))
        {
            if (depth || q->scope >= 0)
                return fail(q, q->t.line, "CLASS must be declared at program level");
            if (!class_body(q))
                return 0;
        }
        else if (!statement(q, depth))
            return 0;
    }
    return 1;
}
static int class_body(parser *q)
{
    unsigned line = q->t.line;
    token name, parent;
    step(q);
    if (!identifier(q, &name, "Expected new class name"))
        return 0;
    if (find_class(q->p, name.name) != -1)
        return fail(q, name.line, "Duplicate class name");
    if (q->p->count == DB_CLASS_LIMIT)
        return fail(q, name.line, "Class limit reached");
    if (!word(q, "OF", "Expected OF") || !identifier(q, &parent, "Expected parent class"))
        return 0;
    db_program *p = q->p;
    int cid = (int)p->count++;
    db_class *c = &p->classes[cid];
    copy(c->name, name.name);
    copy(c->base_name, parent.name);
    c->line = line;
    c->base_line = parent.line;
    c->parent = -1;
    c->form = 0;
    db_instruction *skip = emit(q, OP_CLASS, line);
    if (!skip)
        return 0;
    c->start = p->code_count;
    q->scope = cid;
    while (q->t.kind && !keyword(q->t, "ENDCLASS"))
    {
        int vis = DB_PUBLIC, decl = 0;
        if (keyword(q->t, "PUBLIC") || keyword(q->t, "PRIVATE") || keyword(q->t, "PROTECTED"))
        {
            vis = keyword(q->t, "PRIVATE")     ? DB_PRIVATE
                  : keyword(q->t, "PROTECTED") ? DB_PROTECTED
                                               : DB_PUBLIC;
            decl = 1;
            step(q);
        }
        if (keyword(q->t, "PROCEDURE"))
        {
            token method, param = {{0}, 0, 0};
            step(q);
            if (!identifier(q, &method, "Expected method name") || !need(q, '(', "Expected ("))
                return 0;
            if (q->t.kind != ')' && !identifier(q, &param, "Expected parameter name"))
                return 0;
            if (!need(q, ')', "Expected )"))
                return 0;
            if (p->method_count == DB_METHOD_LIMIT)
                return fail(q, method.line, "Method limit reached");
            for (unsigned k = 0; k < p->method_count; k++)
                if (p->methods[k].declaring == cid &&
                    equal(p->pool + p->methods[k].name, method.name))
                    return fail(q, method.line, "Duplicate method");
            db_method *m = &p->methods[p->method_count++];
            m->declaring = cid;
            m->visibility = vis;
            m->param = 0;
            if (!save(q, method, &m->name) || (param.kind && !save(q, param, &m->param)))
                return 0;
            db_instruction *jump = emit(q, OP_METHOD, method.line);
            if (!jump)
                return 0;
            m->start = p->code_count;
            while (q->t.kind && !keyword(q->t, "RETURN") && !keyword(q->t, "ENDCLASS"))
            {
                if (!statement(q, 0))
                    return 0;
            }
            if (!word(q, "RETURN", "Expected RETURN"))
                return 0;
            m->end = jump->a = p->code_count;
        }
        else if (decl)
        {
            token v;
            if (!identifier(q, &v, "Expected member name"))
                return 0;
            db_instruction *j = emit(q, OP_DECLARE, v.line);
            if (!j || !save(q, v, &j->a))
                return 0;
            j->c = (unsigned)vis;
            if (q->t.kind == '=')
            {
                step(q);
                if (!expression(q, j))
                    return 0;
            }
            j->b = p->code_count;
        }
        else if (!statement(q, 0))
            return 0;
    }
    if (!word(q, "ENDCLASS", "Expected ENDCLASS"))
        return 0;
    c->end = skip->a = p->code_count;
    q->scope = -1;
    return 1;
}
static int parent_type(const db_program *p, int c)
{
    if (c >= 0)
        return p->classes[c].parent;
    if (c == DB_DIV_ZERO || c == DB_OVERFLOW || c == DB_TYPE_ERROR)
        return DB_BASE_EXCEPTION;
    if (c == DB_BASE_EXCEPTION || c == DB_BASE_FORM || c == DB_BASE_BUTTON)
        return DB_BASE_OBJECT;
    return -1;
}
static int is_a(const db_program *p, int c, int base)
{
    while (c != -1)
    {
        if (c == base)
            return 1;
        c = parent_type(p, c);
    }
    return 0;
}
const char *db_exception_name(const db_program *p, int type)
{
    if (type >= 0 && (unsigned)type < p->count)
        return p->classes[type].name;
    switch (type)
    {
    case DB_DIV_ZERO:
        return "DivideByZeroException";
    case DB_OVERFLOW:
        return "OverflowException";
    case DB_TYPE_ERROR:
        return "TypeException";
    default:
        return "Exception";
    }
}
static int resolve(parser *q)
{
    db_program *p = q->p;
    for (unsigned i = 0; i < p->count; i++)
    {
        db_class *c = &p->classes[i];
        c->parent = find_class(p, c->base_name);
        if (c->parent == -1)
            return fail(q, c->base_line, "Unknown parent class");
    }
    for (unsigned i = 0; i < p->count; i++)
    {
        int at = (int)i;
        unsigned hops = 0;
        while (at >= 0)
        {
            if (hops++ == p->count)
                return fail(q, p->classes[i].line, "Cyclic class inheritance");
            at = p->classes[at].parent;
        }
        p->classes[i].form = at == DB_BASE_FORM;
    }
    /* Declarations are known in pass one even when an initializer precedes them. */
    for (unsigned c = 0; c < p->count; c++)
    {
        db_class *cls = &p->classes[c];
        for (unsigned i = cls->start; i < cls->end; i++)
        {
            db_instruction *j = &p->code[i];
            if (j->op == OP_METHOD)
            {
                i = j->a - 1;
                continue;
            }
            if (j->op != OP_DECLARE)
                continue;
            for (unsigned k = cls->start; k < i; k++)
            {
                db_instruction *d = &p->code[k];
                if (d->op == OP_METHOD)
                {
                    k = d->a - 1;
                    continue;
                }
                if (d->op == OP_DECLARE && equal(p->pool + d->a, p->pool + j->a))
                    return fail(q, j->line, "Duplicate member declaration");
            }
        }
    }
    for (unsigned i = 0; i < p->code_count; i++)
    {
        db_instruction *j = &p->code[i];
        if (j->op == OP_NEW)
        {
            int c = find_class(p, p->pool + j->b);
            if (c == -1)
                return fail(q, j->line, "Unknown class in NEW");
            j->c = (unsigned)(c + DB_CLASS_BIAS);
        }
        else if (j->op == OP_CATCH || (j->op == OP_THROW && j->a))
        {
            int c = find_class(p, p->pool + (j->op == OP_CATCH ? j->c : j->a));
            if (c == -1)
                return fail(q, j->line, "Unknown exception class");
            if (!is_a(p, c, DB_BASE_EXCEPTION))
                return fail(q, j->line, "Class must derive from Exception");
            j->d = (unsigned)(c + DB_CLASS_BIAS);
        }
    }
    return 1;
}
int db_parse(db_program *p, const unsigned char *src, unsigned n)
{
    parser q = {0};
    q.p = p;
    q.l = (lexer){src, n, 0, 1, 0};
    q.scope = -1;
    p->method_count = p->member_count = 0;
    p->count = p->code_count = p->object_count = p->output_count = 0;
    p->pool_used = 1;
    p->pool[0] = 0;
    p->line = 1;
    p->error = 0;
    p->error_line = 0;
    p->runtime_error = 0;
    p->runtime_line = 0;
    p->runtime_type = DB_BASE_EXCEPTION;
    p->runtime_message[0] = 0;
    db_cancel(p);
    if (n >= 3 && src[0] == 0xef && src[1] == 0xbb && src[2] == 0xbf)
        q.l.i = 3;
    step(&q);
    if (!block(&q, 0) || !resolve(&q))
        return 0;
    p->line = q.l.line;
    return 1;
}
/* Pass 2: explicit continuation, so GUI events can run between modal calls.
 * Each TRY frame records its current phase and pending exception. */
enum
{
    PH_TRY,
    PH_CATCH,
    PH_FINALLY
};
static int raise_type(db_exception *e, unsigned line, int type, const char *message)
{
    e->line = line;
    e->type = type;
    copy(e->message, message);
    return 0;
}
static int raise_at(db_exception *e, unsigned line, const char *message)
{
    return raise_type(e, line, DB_BASE_EXCEPTION, message);
}
enum
{
    VAL_NONE,
    VAL_INT,
    VAL_STRING,
    VAL_OBJECT
};
typedef struct
{
    int kind, number;
    char text[DB_TEXT_CAP];
} db_value;
static db_variable *var(db_program *p, unsigned name, int create)
{
    db_runtime *r = &p->exec;
    for (unsigned i = 0; i < r->var_count; i++)
        if (equal(p->pool + r->vars[i].name, p->pool + name))
            return &r->vars[i];
    if (!create || r->var_count == DB_VAR_LIMIT)
        return 0;
    db_variable *v = &r->vars[r->var_count++];
    v->name = name;
    v->object = -1;
    v->kind = VAL_NONE;
    return v;
}
static int form_class(db_program *p, int c)
{
    return c == DB_BASE_FORM || (c >= 0 && p->classes[c].form);
}
static int accessible(db_program *p, int owner, int visibility)
{
    int scope = p->exec.scope;
    return visibility == DB_PUBLIC || scope == owner ||
           (visibility == DB_PROTECTED && scope >= 0 && is_a(p, scope, owner));
}
static int method_find(db_program *p, int cls, const char *name, int lexical)
{
    if (lexical >= 0 && is_a(p, cls, lexical))
        for (unsigned k = 0; k < p->method_count; k++)
        {
            db_method *m = &p->methods[k];
            if (m->declaring == lexical && m->visibility == DB_PRIVATE &&
                equal(name, p->pool + m->name))
                return (int)k;
        }
    for (int c = cls; c >= 0; c = p->classes[c].parent)
        for (unsigned k = 0; k < p->method_count; k++)
        {
            db_method *m = &p->methods[k];
            if (m->declaring == c && equal(name, p->pool + m->name))
            {
                if (m->visibility == DB_PRIVATE && c != cls && c != lexical)
                    continue;
                return accessible(p, c, m->visibility) ? (int)k : -2;
            }
        }
    return -1;
}
static db_member *member_find(db_program *p, int object, const char *name, int *denied)
{
    int scope = p->exec.scope, cls = p->objects[object].class_id;
    *denied = 0;
    if (scope >= 0 && is_a(p, cls, scope))
        for (unsigned k = 0; k < p->member_count; k++)
        {
            db_member *m = &p->members[k];
            if (m->owner == object && m->declaring == scope && m->visibility == DB_PRIVATE &&
                equal(name, p->pool + m->name))
                return m;
        }
    for (int c = cls; c >= 0; c = p->classes[c].parent)
        for (unsigned k = 0; k < p->member_count; k++)
        {
            db_member *m = &p->members[k];
            if (m->owner == object && m->declaring == c && equal(name, p->pool + m->name))
            {
                if (m->visibility == DB_PRIVATE && c != cls && c != scope)
                {
                    *denied = 1;
                    continue;
                }
                if (!accessible(p, c, m->visibility))
                {
                    *denied = 1;
                    return 0;
                }
                return m;
            }
        }
    return 0;
}
static int part(const char **path, char *name)
{
    unsigned n = 0;
    while (**path && **path != '.')
    {
        if (n >= DB_NAME_CAP - 1)
            return 0;
        name[n++] = *(*path)++;
    }
    name[n] = 0;
    if (**path == '.')
        (*path)++;
    return n != 0;
}
static int valid_object(db_program *p, int object)
{
    return object >= 0 && (unsigned)object < p->object_count && p->objects[object].active;
}
static int base_object(db_program *p, const char *name)
{
    db_runtime *r = &p->exec;
    if (equal(name, "THIS"))
        return r->self;
    if (r->param && equal(name, p->pool + r->param))
        return r->sender;
    for (unsigned i = 0; i < r->var_count; i++)
        if (equal(name, p->pool + r->vars[i].name))
            return r->vars[i].object;
    if (valid_object(p, r->self))
    {
        int denied;
        db_member *m = member_find(p, r->self, name, &denied);
        if (m && m->kind == VAL_OBJECT)
            return m->number;
    }
    return -1;
}
static int object_path(db_program *p, const char *path)
{
    char name[DB_NAME_CAP];
    if (!part(&path, name))
        return -1;
    int object = base_object(p, name);
    while (*path)
    {
        if (!valid_object(p, object) || !part(&path, name))
            return -1;
        int denied;
        db_member *m = member_find(p, object, name, &denied);
        if (!m || m->kind != VAL_OBJECT)
            return -1;
        object = m->number;
    }
    return valid_object(p, object) ? object : -1;
}
static int split_member(db_program *p, const char *path, char *name)
{
    char prefix[DB_TEXT_CAP];
    unsigned n = length(path), cut = 0;
    for (unsigned i = 0; i < n; i++)
        if (path[i] == '.')
            cut = i;
    if (!cut || n - cut >= DB_NAME_CAP)
        return -1;
    for (unsigned i = 0; i < cut; i++)
        prefix[i] = path[i];
    prefix[cut] = 0;
    copy(name, path + cut + 1);
    return object_path(p, prefix);
}
static int *geometry_property(db_object *o, const char *name)
{
    if (equal(name, "LEFT"))
        return &o->x;
    if (equal(name, "TOP"))
        return &o->y;
    if (equal(name, "WIDTH"))
        return &o->w;
    if (equal(name, "HEIGHT"))
        return &o->h;
    return 0;
}
static int member_value(db_program *p, int object, const char *name, db_value *v)
{
    db_object *o = &p->objects[object];
    int *geo = geometry_property(o, name);
    if (geo)
    {
        v->kind = VAL_INT;
        v->number = *geo;
        return 1;
    }
    if (equal(name, "TEXT"))
    {
        v->kind = VAL_STRING;
        copy(v->text, o->text);
        return 1;
    }
    int denied;
    db_member *m = member_find(p, object, name, &denied);
    if (!m || m->kind == VAL_NONE)
        return 0;
    v->kind = m->kind;
    v->number = m->number;
    if (v->kind == VAL_STRING)
        copy(v->text, m->text);
    return 1;
}
static db_member *member_create(db_program *p, int object, unsigned name, int vis)
{
    if (p->member_count == DB_MEMBER_LIMIT)
        return 0;
    db_member *m = &p->members[p->member_count++];
    m->owner = object;
    m->declaring = p->exec.scope;
    m->visibility = vis;
    m->name = name;
    m->kind = VAL_NONE;
    m->number = 0;
    return m;
}
static db_member *member_local(db_program *p, int object, int declaring, unsigned name)
{
    for (unsigned k = 0; k < p->member_count; k++)
    {
        db_member *m = &p->members[k];
        if (m->owner == object && m->declaring == declaring &&
            equal(p->pool + m->name, p->pool + name))
            return m;
    }
    return 0;
}
static void assign_member(db_member *m, const db_value *v)
{
    m->kind = v->kind;
    m->number = v->kind == VAL_INT || v->kind == VAL_OBJECT ? v->number : 0;
    if (v->kind == VAL_STRING)
        copy(m->text, v->text);
}
static int store_member(db_program *p, unsigned offset, const db_value *v, db_exception *e,
                        unsigned line)
{
    const char *path = p->pool + offset;
    char name[DB_NAME_CAP];
    int object = split_member(p, path, name);
    if (object < 0)
        return raise_at(e, line, "Unknown member object");
    db_object *o = &p->objects[object];
    int *geo = geometry_property(o, name);
    if (geo)
    {
        if (v->kind != VAL_INT)
            return raise_type(e, line, DB_TYPE_ERROR, "Integer geometry required");
        if (v->number < -80 || v->number > 80 ||
            ((geo == &o->w || geo == &o->h) && v->number < 1) ||
            (o->class_id == DB_BASE_BUTTON && ((geo == &o->h && v->number != 1) ||
                                               ((geo == &o->x || geo == &o->y) && v->number < 0))))
            return raise_at(e, line, "Geometry out of range");
        *geo = v->number;
        return 1;
    }
    if (equal(name, "TEXT"))
    {
        if (v->kind != VAL_STRING)
            return raise_type(e, line, DB_TYPE_ERROR, "String Text required");
        copy(o->text, v->text);
        return 1;
    }
    int denied;
    db_member *m = member_find(p, object, name, &denied);
    if (!m)
    {
        if (denied || p->exec.scope < 0 || object != p->exec.self)
            return raise_at(e, line, "Member is not accessible");
        unsigned cut = 0;
        for (unsigned i = 0; path[i]; i++)
            if (path[i] == '.')
                cut = i;
        m = member_create(p, object, offset + cut + 1, DB_PUBLIC);
        if (!m)
            return raise_at(e, line, "Member limit reached");
    }
    assign_member(m, v);
    return 1;
}
static void release_object(db_program *p, int object)
{
    if (!valid_object(p, object))
        return;
    for (unsigned i = 0; i < p->object_count; i++)
        if (p->objects[i].active && p->objects[i].owner == object)
            release_object(p, (int)i);
    p->objects[object].active = p->objects[object].open = 0;
    for (unsigned i = 0; i < p->member_count;)
    {
        if (p->members[i].owner == object)
        {
            p->members[i] = p->members[--p->member_count];
        }
        else
        {
            if (p->members[i].kind == VAL_OBJECT && p->members[i].number == object)
                p->members[i].kind = VAL_NONE;
            i++;
        }
    }
    for (unsigned i = 0; i < p->exec.var_count; i++)
        if (p->exec.vars[i].object == object)
            p->exec.vars[i].object = -1;
}
static int alloc_object(db_program *p, int cls, int owner)
{
    unsigned j = 0;
    while (j < p->object_count && p->objects[j].active)
        j++;
    if (j == DB_CLASS_LIMIT)
        return -1;
    if (j == p->object_count)
        p->object_count++;
    db_object *o = &p->objects[j];
    *o = (db_object){.class_id = cls,
                     .active = 1,
                     .generation = ++p->exec.generation,
                     .owner = owner,
                     .x = cls == DB_BASE_BUTTON ? 0 : 4 + (int)(j % 6) * 3,
                     .y = cls == DB_BASE_BUTTON ? 0 : 2 + (int)(j % 6),
                     .w = cls == DB_BASE_BUTTON ? 8 : 40,
                     .h = cls == DB_BASE_BUTTON ? 1 : 10,
                     .handler = -1};
    copy(o->text, cls == DB_BASE_BUTTON ? "Button" : cls < 0 ? "FORM" : p->classes[cls].name);
    return (int)j;
}
static void value_text(const db_value *v, char *out)
{
    if (v->kind == VAL_STRING)
    {
        copy(out, v->text);
        return;
    }
    if (v->kind == VAL_OBJECT)
    {
        copy(out, "Object");
        return;
    }
    unsigned n = (unsigned)v->number;
    char buf[10];
    unsigned i = 0;
    if (v->number < 0)
    {
        *out++ = '-';
        n = 0u - n;
    }
    do
    {
        buf[i++] = (char)('0' + n % 10u);
        n /= 10u;
    } while (n);
    while (i)
        *out++ = buf[--i];
    *out = 0;
}
static int eval(db_program *p, unsigned start, unsigned end, db_value *out, db_exception *e)
{
    db_value stack[DB_EXPR_LIMIT];
    unsigned n = 0;
    db_runtime *r = &p->exec;
    for (unsigned at = start; at < end; at++)
    {
        db_instruction *i = &p->code[at];
        if (i->op == OP_NEG)
        {
            if (!n || stack[n - 1].kind != VAL_INT)
                return raise_type(e, i->line, DB_TYPE_ERROR, "Numeric operand required");
            if (stack[n - 1].number == (-2147483647 - 1))
                return raise_type(e, i->line, DB_OVERFLOW, "Integer overflow");
            stack[n - 1].number = -stack[n - 1].number;
            continue;
        }
        if (i->op >= OP_ADD && i->op <= OP_DIV)
        {
            if (n < 2)
                return raise_at(e, i->line, "Invalid expression");
            db_value *b = &stack[--n], *a = &stack[n - 1];
            if (i->op == OP_ADD && a->kind == VAL_STRING && b->kind == VAL_STRING)
            {
                unsigned len = length(a->text);
                if (length(b->text) >= DB_TEXT_CAP - len)
                    return raise_at(e, i->line, "String result too long");
                copy(a->text + len, b->text);
                continue;
            }
            if (a->kind != VAL_INT || b->kind != VAL_INT)
                return raise_type(e, i->line, DB_TYPE_ERROR, "Numeric operands required");
            int x = a->number, y = b->number;
            long long z;
            if (i->op == OP_DIV)
            {
                if (!y)
                    return raise_type(e, i->line, DB_DIV_ZERO, "Division by zero");
                if (x == (-2147483647 - 1) && y == -1)
                    return raise_type(e, i->line, DB_OVERFLOW, "Integer overflow");
                z = x / y;
            }
            else if (i->op == OP_ADD)
                z = (long long)x + y;
            else if (i->op == OP_SUB)
                z = (long long)x - y;
            else
                z = (long long)x * y;
            if (z > 2147483647LL || z < -2147483648LL)
                return raise_type(e, i->line, DB_OVERFLOW, "Integer overflow");
            a->number = (int)z;
            continue;
        }
        if (n == DB_EXPR_LIMIT)
            return raise_at(e, i->line, "Expression stack limit reached");
        db_value *v = &stack[n++];
        v->kind = VAL_STRING;
        if (i->op == OP_NUMBER)
        {
            v->kind = VAL_INT;
            v->number = (int)i->a;
        }
        else if (i->op == OP_LITERAL)
            copy(v->text, p->pool + i->a);
        else if (i->op == OP_VAR)
        {
            const char *name = p->pool + i->a;
            int object = base_object(p, name);
            if (valid_object(p, object))
            {
                v->kind = VAL_OBJECT;
                v->number = object;
            }
            else
            {
                db_variable *src = var(p, i->a, 0);
                if (src && src->kind != VAL_NONE)
                {
                    v->kind = src->kind;
                    if (v->kind == VAL_INT)
                        v->number = src->number;
                    else
                        copy(v->text, src->text);
                }
                else if (!valid_object(p, r->self) || !member_value(p, r->self, name, v))
                    return raise_at(e, i->line, "Unknown scalar variable");
            }
        }
        else if (i->op == OP_PROPERTY)
        {
            char name[DB_NAME_CAP];
            int object = split_member(p, p->pool + i->a, name);
            if (object >= 0)
            {
                if (!member_value(p, object, name, v))
                    return raise_at(e, i->line, "Unknown or inaccessible member");
            }
            else
            {
                const char *path = p->pool + i->a;
                char root[DB_NAME_CAP];
                if (!part(&path, root))
                    return raise_at(e, i->line, "Invalid property");
                const db_exception *value = 0;
                for (unsigned j = r->depth; j; j--)
                {
                    db_try_frame *f = &r->frames[j - 1];
                    if (f->phase == PH_CATCH && equal(p->pool + p->code[f->handler].a, root))
                    {
                        value = &f->pending;
                        break;
                    }
                }
                if (!value || (!equal(path, "MESSAGE") && !equal(path, "CLASSNAME")))
                    return raise_at(e, i->line, "Unknown or inaccessible member");
                copy(v->text,
                     equal(path, "MESSAGE") ? value->message : db_exception_name(p, value->type));
            }
        }
        else
            return raise_at(e, i->line, "Invalid expression instruction");
    }
    if (n != 1)
        return raise_at(e, p->code[start].line, "Invalid expression");
    out->kind = stack[0].kind;
    if (out->kind == VAL_INT || out->kind == VAL_OBJECT)
        out->number = stack[0].number;
    else
        copy(out->text, stack[0].text);
    return 1;
}
/* Unwind to the nearest handler or FINALLY, without discarding outer catches. */
static int propagate(db_program *p, const db_exception *e)
{
    db_runtime *r = &p->exec;
    while (r->depth > r->base_depth)
    {
        db_try_frame *f = &r->frames[r->depth - 1];
        db_instruction *t = &p->code[f->instruction];
        if (f->phase == PH_FINALLY)
        {
            r->depth--;
            continue;
        }
        f->pending = *e;
        if (f->phase == PH_TRY)
        {
            for (unsigned h = t->a; h < t->b; h = p->code[h].b)
            {
                db_instruction *c = &p->code[h];
                if (is_a(p, e->type, (int)c->d - DB_CLASS_BIAS))
                {
                    f->handler = h;
                    f->phase = PH_CATCH;
                    r->pc = h + 1;
                    return 1;
                }
            }
        }
        f->phase = PH_FINALLY;
        r->pc = t->b;
        return 1;
    }
    p->runtime_line = e->line;
    p->runtime_type = e->type;
    copy(p->runtime_message, e->message);
    p->runtime_error = p->runtime_message;
    r->status = DB_FAILED;
    return 0;
}
static int execute(db_program *p);
/* Synchronous class initializers and event methods use an isolated instruction range. */
static int run_range(db_program *p, int self, int scope, int sender, unsigned param, unsigned start,
                     unsigned end, db_exception *e)
{
    db_runtime *r = &p->exec;
    if (r->call_depth >= 4)
        return raise_at(e, start < p->code_count ? p->code[start].line : p->line,
                        "Method nesting limit reached");
    unsigned pc = r->pc, stop = r->stop, base = r->base_depth, depth = r->depth,
             oldparam = r->param;
    int oldself = r->self, oldscope = r->scope, oldsender = r->sender, status = r->status;
    r->pc = start;
    r->stop = end;
    r->base_depth = depth;
    r->self = self;
    r->scope = scope;
    r->sender = sender;
    r->param = param;
    r->call_depth++;
    int result = execute(p);
    r->call_depth--;
    r->pc = pc;
    r->stop = stop;
    r->base_depth = base;
    r->depth = depth;
    r->self = oldself;
    r->scope = oldscope;
    r->sender = oldsender;
    r->param = oldparam;
    r->status = status;
    if (result != DB_DONE)
    {
        raise_type(e, p->runtime_line, p->runtime_type, p->runtime_message);
        p->runtime_error = 0;
        p->runtime_line = 0;
        return 0;
    }
    return 1;
}
static int init_object(db_program *p, int object, db_exception *e)
{
    int chain[DB_CLASS_LIMIT];
    unsigned n = 0;
    for (int c = p->objects[object].class_id; c >= 0; c = p->classes[c].parent)
        chain[n++] = c;
    while (n)
    {
        int c = chain[--n];
        db_class *cls = &p->classes[c];
        /* Register the fields of this declaring class before executing any initializer. */
        int oldscope = p->exec.scope;
        p->exec.scope = c;
        for (unsigned at = cls->start; at < cls->end; at++)
        {
            db_instruction *i = &p->code[at];
            if (i->op == OP_METHOD)
            {
                at = i->a - 1;
                continue;
            }
            if (i->op != OP_DECLARE)
                continue;
            if (!member_create(p, object, i->a, (int)i->c))
            {
                p->exec.scope = oldscope;
                return raise_at(e, i->line, "Member limit reached");
            }
        }
        p->exec.scope = oldscope;
        if (!run_range(p, object, c, -1, 0, cls->start, cls->end, e))
            return 0;
    }
    return 1;
}
static int execute(db_program *p)
{
    db_runtime *r = &p->exec;
    db_exception e;
    for (;;)
    {
        /* Completing a section can immediately complete its enclosing section. */
        if (r->depth > r->base_depth)
        {
            db_try_frame *f = &r->frames[r->depth - 1];
            db_instruction *t = &p->code[f->instruction];
            if (f->phase == PH_TRY && r->pc == t->a)
            {
                f->phase = PH_FINALLY;
                r->pc = t->b;
                continue;
            }
            if (f->phase == PH_CATCH && r->pc == p->code[f->handler].b)
            {
                f->pending.line = 0;
                f->phase = PH_FINALLY;
                r->pc = t->b;
                continue;
            }
            if (f->phase == PH_FINALLY && r->pc == t->c)
            {
                e = f->pending;
                r->depth--;
                if (e.line && !propagate(p, &e))
                    return DB_FAILED;
                continue;
            }
        }
        if (r->pc == r->stop)
        {
            r->status = DB_DONE;
            return DB_DONE;
        }
        unsigned at = r->pc++;
        db_instruction *i = &p->code[at];
        switch (i->op)
        {
        case OP_CLASS:
        case OP_METHOD:
            r->pc = i->a;
            continue;
        case OP_NEW:
        {
            if (qualified(p->pool + i->a))
            {
                raise_at(&e, i->line, "Only PUSHBUTTON member construction is supported");
                break;
            }
            db_variable *v = var(p, i->a, 1);
            if (!v)
            {
                raise_at(&e, i->line, "Variable limit reached");
                break;
            }
            if (v->object >= 0)
            {
                raise_at(&e, i->line, "Object variable already assigned");
                break;
            }
            int j = alloc_object(p, (int)i->c - DB_CLASS_BIAS, -1);
            if (j < 0)
            {
                raise_at(&e, i->line, "Object limit reached");
                break;
            }
            v->kind = VAL_NONE;
            v->object = j;
            if (!init_object(p, j, &e))
            {
                release_object(p, j);
                break;
            }
            continue;
        }
        case OP_BUTTON:
        {
            int owner = object_path(p, p->pool + i->c);
            if (owner < 0 || !form_class(p, p->objects[owner].class_id))
            {
                raise_at(&e, i->line, "PUSHBUTTON requires a FORM owner");
                break;
            }
            db_value text = {.kind = VAL_STRING};
            copy(text.text, "Button");
            if (r->pc != i->b && !eval(p, r->pc, i->b, &text, &e))
                break;
            r->pc = i->b;
            if (text.kind != VAL_STRING)
            {
                raise_type(&e, i->line, DB_TYPE_ERROR, "Button label must be a string");
                break;
            }
            int j = alloc_object(p, DB_BASE_BUTTON, owner);
            if (j < 0)
            {
                raise_at(&e, i->line, "Object limit reached");
                break;
            }
            copy(p->objects[j].text, text.text);
            db_value v = {.kind = VAL_OBJECT, .number = j};
            if (!store_member(p, i->a, &v, &e, i->line))
            {
                release_object(p, j);
                break;
            }
            continue;
        }
        case OP_BIND:
        {
            char name[DB_NAME_CAP];
            int button = split_member(p, p->pool + i->a, name);
            if (button < 0 || p->objects[button].class_id != DB_BASE_BUTTON ||
                !equal(name, "ONCLICK") || !valid_object(p, r->self) ||
                p->objects[button].owner != r->self)
            {
                raise_at(&e, i->line, "OnClick requires an owned PUSHBUTTON");
                break;
            }
            int method = method_find(p, p->objects[r->self].class_id, p->pool + i->b, r->scope);
            if (method < 0)
            {
                raise_at(&e, i->line, "Unknown or inaccessible event method");
                break;
            }
            p->objects[button].handler = method;
            continue;
        }
        case OP_DECLARE:
        {
            if (!valid_object(p, r->self))
            {
                raise_at(&e, i->line, "Declaration requires THIS");
                break;
            }
            db_member *m = member_local(p, r->self, r->scope, i->a);
            if (!m)
            {
                raise_at(&e, i->line, "Member declaration missing");
                break;
            }
            if (r->pc != i->b)
            {
                db_value v;
                if (!eval(p, r->pc, i->b, &v, &e))
                    break;
                assign_member(m, &v);
            }
            r->pc = i->b;
            continue;
        }
        case OP_CALL:
        {
            const char *b = p->pool + i->b;
            int object = object_path(p, p->pool + i->a);
            if (equal(b, "FREE"))
            {
                if (object >= 0)
                    release_object(p, object);
                continue;
            }
            if (object < 0)
            {
                raise_at(&e, i->line, "Object variable is not assigned");
                break;
            }
            db_object *o = &p->objects[object];
            if (equal(b, "OPEN") || equal(b, "READMODAL"))
            {
                int modal = equal(b, "READMODAL");
                if (!form_class(p, o->class_id))
                {
                    raise_at(&e, i->line,
                             modal ? "ReadModal requires a FORM object"
                                   : "Open requires a FORM object");
                    break;
                }
                if (modal && r->call_depth)
                {
                    raise_at(&e, i->line, "ReadModal inside a method is not supported");
                    break;
                }
                o->open = 1;
                if (modal)
                {
                    r->modal_object = object;
                    r->status = DB_WAIT_MODAL;
                    return DB_WAIT_MODAL;
                }
                continue;
            }
            int method = method_find(p, o->class_id, b, r->scope);
            if (method >= 0)
            {
                db_method *m = &p->methods[method];
                if (m->param)
                {
                    raise_at(&e, i->line, "Method requires an event parameter");
                    break;
                }
                if (run_range(p, object, m->declaring, -1, m->param, m->start, m->end, &e))
                    continue;
                break;
            }
            raise_at(&e, i->line,
                     method == -2 ? "Method is not accessible" : "Unknown object method");
            break;
        }
        case OP_PRINT:
        case OP_THROW:
        case OP_ASSIGN:
        case OP_SET:
        {
            db_value value;
            char text[DB_TEXT_CAP];
            if (i->op == OP_THROW && r->pc == i->b)
            {
                value.kind = VAL_STRING;
                copy(value.text, db_exception_name(p, (int)i->d - DB_CLASS_BIAS));
            }
            else if (!eval(p, r->pc, i->b, &value, &e))
                break;
            r->pc = i->b;
            if (i->op == OP_SET)
            {
                if (store_member(p, i->a, &value, &e, i->line))
                    continue;
                break;
            }
            if (i->op == OP_ASSIGN)
            {
                if (valid_object(p, r->self))
                {
                    int denied;
                    db_member *m = member_find(p, r->self, p->pool + i->a, &denied);
                    if (m)
                    {
                        assign_member(m, &value);
                        continue;
                    }
                    if (denied)
                    {
                        raise_at(&e, i->line, "Member is not accessible");
                        break;
                    }
                }
                db_variable *v = var(p, i->a, 1);
                if (!v)
                {
                    raise_at(&e, i->line, "Variable limit reached");
                    break;
                }
                if (v->object >= 0)
                {
                    raise_at(&e, i->line, "Object variable already assigned");
                    break;
                }
                v->kind = value.kind;
                if (value.kind == VAL_OBJECT)
                {
                    v->object = value.number;
                    v->kind = VAL_NONE;
                }
                else if (value.kind == VAL_INT)
                    v->number = value.number;
                else
                    copy(v->text, value.text);
                continue;
            }
            value_text(&value, text);
            if (i->op == OP_THROW)
            {
                raise_type(&e, i->line, i->a ? (int)i->d - DB_CLASS_BIAS : DB_BASE_EXCEPTION, text);
                break;
            }
            if (p->output_count == DB_LOG_LIMIT)
            {
                raise_at(&e, i->line, "Output line limit reached");
                break;
            }
            copy(p->output[p->output_count++], text);
            continue;
        }
        case OP_TRY:
        {
            if (r->depth == DB_TRY_LIMIT)
            {
                raise_at(&e, i->line, "TRY nesting limit reached");
                break;
            }
            db_try_frame *f = &r->frames[r->depth++];
            f->instruction = at;
            f->phase = PH_TRY;
            f->handler = 0;
            f->pending.line = 0;
            f->pending.message[0] = 0;
            continue;
        }
        default:
            raise_at(&e, i->line, "Invalid interpreter instruction");
            break;
        }
        if (!propagate(p, &e))
            return DB_FAILED;
    }
}
void db_cancel(db_program *p)
{
    db_runtime *r = &p->exec;
    r->status = DB_FAILED;
    r->modal_object = r->self = r->scope = r->sender = -1;
    r->pc = r->depth = r->var_count = r->generation = r->param = r->call_depth = r->base_depth = 0;
    r->stop = p->code_count;
}
int db_execute(db_program *p)
{
    db_cancel(p);
    p->object_count = p->member_count = p->output_count = p->runtime_line = 0;
    p->runtime_error = 0;
    p->runtime_type = DB_BASE_EXCEPTION;
    p->runtime_message[0] = 0;
    if (p->error)
        return DB_FAILED;
    unsigned at = 0;
    while (at < p->code_count && p->code[at].op == OP_CLASS)
        at = p->code[at].a;
    if (at == p->code_count)
    { /* Legacy declaration-only preview. */
        db_exception e;
        p->object_count = p->count;
        for (unsigned i = 0; i < p->count; i++)
        {
            p->objects[i] = (db_object){.class_id = (int)i,
                                        .active = 1,
                                        .open = p->classes[i].form,
                                        .generation = ++p->exec.generation,
                                        .owner = -1,
                                        .x = 4 + (int)(i % 6) * 3,
                                        .y = 2 + (int)(i % 6),
                                        .w = 40,
                                        .h = 10,
                                        .handler = -1};
            copy(p->objects[i].text, p->classes[i].name);
        }
        for (unsigned i = 0; i < p->count; i++)
            if (p->classes[i].form && !init_object(p, (int)i, &e))
            {
                propagate(p, &e);
                return DB_FAILED;
            }
        for (unsigned i = 0; i < p->count; i++)
            if (!p->classes[i].form)
                p->objects[i].active = 0;
        p->exec.status = DB_DONE;
        return DB_DONE;
    }
    return execute(p);
}
int db_resume_modal(db_program *p, int object)
{
    db_runtime *r = &p->exec;
    if (r->status != DB_WAIT_MODAL || object != r->modal_object || object < 0 ||
        (unsigned)object >= p->object_count)
        return r->status;
    p->objects[object].open = 0;
    r->modal_object = -1;
    return execute(p);
}
int db_click(db_program *p, int button)
{
    if (!valid_object(p, button))
        return 0;
    db_object *o = &p->objects[button];
    if (o->class_id != DB_BASE_BUTTON || o->handler < 0 || !valid_object(p, o->owner) ||
        !p->objects[o->owner].open)
        return 0;
    int owner = o->owner;
    db_method *m = &p->methods[o->handler];
    db_exception e;
    if (run_range(p, owner, m->declaring, button, m->param, m->start, m->end, &e))
    {
        if (p->exec.status == DB_WAIT_MODAL && p->exec.modal_object == owner &&
            !p->objects[owner].open)
            db_resume_modal(p, owner);
        return 1;
    } /* An event failure is delivered to the suspended ReadModal TRY, if any. */
    if (p->exec.status == DB_WAIT_MODAL)
    {
        p->objects[owner].open = 0;
        p->exec.modal_object = -1;
        if (propagate(p, &e))
            execute(p);
    }
    else
        propagate(p, &e);
    return 0;
}
