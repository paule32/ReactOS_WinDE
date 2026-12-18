#include "parser.h"
#include "geometry272.h"
#include "controls275.h"
#ifdef REDE_DBASEW262
#include "preproc218.h"
#include "alloc262.h"
#include "pages262.inc"
#endif
#include "../shell32/display213.h"
#ifdef REDE_SCRIPT_WIN32218
#include "../shell32/abi.h"
#endif
static void db_set_error218(db_program *p,unsigned code){p->last_error=code;
#ifdef REDE_SCRIPT_WIN32218
    SetLastError(code);
#endif
}
static unsigned db_get_error218(db_program *p){
#ifdef REDE_SCRIPT_WIN32218
    p->last_error=GetLastError();
#endif
    return p->last_error;
}
#ifdef REDE_PRINT207
#include "../printing/spool207.h"
#endif
typedef struct
{
    const unsigned char *p;
    unsigned n, i, line;
    const char *error;
#ifdef REDE_DBASEW262
    pp218 *stream;
#endif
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
    NUMBER, TK_EQ, TK_INC, TK_DEC, TK_PLUS_EQ, TK_MINUS_EQ, TK_PRINT_MORE,
    TK_TRUE, TK_FALSE, TK_NOT, TK_AND, TK_XOR, TK_OR
};
#include "opcodes267.h"
typedef struct
{
    db_program *p;
    lexer l;
    token t;
    int scope;
    unsigned root, first, with_depth, lex, routine, loop_depth, breaks[DB_TRY_LIMIT];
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
#ifdef REDE_DBASEW262
        if (l->i == l->n && l->stream)
        {
            pp218 *pp = l->stream;
            if (pp_next262(pp) != PP218_OK) l->error = pp->error;
            l->i = 0;
            l->n = pp->used;
            l->p = (const unsigned char *)pp->out;
        }
#endif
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
    {
        if (l->error) t.kind = -1;
        return t;
    }
    unsigned c = peek(l, 0), n = 0;
    if (c == '.')
    {
        static const char *const logical[] = {".T.", ".F.", ".NOT.", ".AND.", ".XOR.", ".OR."};
        for (unsigned k = 0; k < sizeof logical / sizeof *logical; ++k)
        {
            unsigned j = 0;
            while (logical[k][j] && upper(peek(l, j)) == (unsigned)logical[k][j]) ++j;
            if (!logical[k][j])
            {
                while (j--) advance(l);
                t.kind = TK_TRUE + (int)k;
                return t;
            }
        }
    }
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
    unsigned d = peek(l, 1);
    if (c == '?' && d == '?') { advance(l); advance(l); t.kind=TK_PRINT_MORE; return t; }
    if ((c == '=' && d == '=') || (c == '+' && (d == '+' || d == '=')) ||
        (c == '-' && (d == '-' || d == '=')))
    {
        t.kind = c == '=' ? TK_EQ : c == '+' ? (d == '+' ? TK_INC : TK_PLUS_EQ) :
                 (d == '-' ? TK_DEC : TK_MINUS_EQ);
        advance(l); advance(l); return t;
    }
    if (c == '=' || c == '.' || c == '(' || c == ')' || c == '?' || c == '+' || c == '-' ||
        c == '*' || c == '/' || c == ',' || c == ':' || c == '<' || c == '>')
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
    return keyword(t, "DO") || keyword(t, "CLASS") || keyword(t, "OF") || keyword(t, "ENDCLASS") || keyword(t, "TRY") ||
           keyword(t, "CATCH") || keyword(t, "FINALLY") || keyword(t, "ENDTRY") ||
           keyword(t, "END") || keyword(t, "NEW") || keyword(t, "THROW") || keyword(t, "RAISE") ||
           keyword(t, "WITH") || keyword(t, "ENDWITH") || keyword(t, "PROCEDURE") ||
           keyword(t, "RETURN") || keyword(t, "PUBLIC") || keyword(t, "PRIVATE") ||
           keyword(t, "PROTECTED") || keyword(t, "LOCAL") || keyword(t, "IF") ||
           keyword(t, "ELSE") || keyword(t, "ENDIF") || keyword(t, "FUNCTION") ||
           keyword(t, "WHILE") || keyword(t, "ENDWHILE") || keyword(t, "FOR") ||
           keyword(t, "TO") || keyword(t, "ENDFOR") || keyword(t, "BREAK") || keyword(t,"PROPERTY");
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
#ifdef REDE_DBASEW262
    if (equal(s,"GRID")) return class275(GRID275);
    for (int k = 1; k < TYPES275; k++)
        if (equal(s, classes275[k]))
            return class275(k);
#endif
    if (equal(s, "STRING")) return DB_BASE_STRING;
    if (equal(s, "PRINTER")) return DB_BASE_PRINTER;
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
#ifdef REDE_DBASEW262
    if (!room_string262(q->p, n))
        return fail(q, t.line, "Not enough memory for string pool");
#endif
    if (n > DB_POOL_CAP - q->p->pool_used)
        return fail(q, t.line, "String pool limit reached");
    *out = q->p->pool_used;
    copy(DB_STR262(q->p, *out), t.name);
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
#ifdef REDE_DBASEW262
    if (!room_instruction262(p))
    {
        fail(q, line, "Not enough memory for instructions");
        return 0;
    }
#endif
    db_instruction *i = &DB_INS262(p, p->code_count++);
    *i = (db_instruction){op, line, 0, 0, 0, 0, q->lex};
    /* Link declarations by one-based index. Repeated assignments must not
       rescan the entire compiled program to check for a shadowing LOCAL. */
    if (op == OP_LOCAL)
    {
        i->d = p->last_local262;
        p->last_local262 = p->code_count;
    }
    return i;
}
static int lex_enter(parser *q, int parent)
{
    if (q->p->lex_count == DB_SCOPE_LIMIT)
        return fail(q, q->t.line, "Scope nesting limit reached");
#ifdef REDE_DBASEW262
    if (!room_scope262(q->p)) return fail(q, q->t.line, "Not enough memory for scopes");
#endif
    q->lex = q->p->lex_count++;
    DB_PARENT262(q->p, q->lex) = parent;
    return 1;
}
static int lex_contains(const db_program *p, unsigned outer, unsigned inner)
{
    for (int k = (int)inner; k >= 0 && (unsigned)k < p->lex_count; k = DB_PARENT262(p, k))
        if ((unsigned)k == outer) return 1;
    return 0;
}
static unsigned lex_root(const db_program *p, unsigned lex)
{
    while (lex < p->lex_count && DB_PARENT262(p, lex) >= 0) lex = (unsigned)DB_PARENT262(p, lex);
    return lex;
}
static int local_declared(const db_program *p, const char *name, unsigned lex, int visible)
{
    for (unsigned link = p->last_local262; link;)
    {
        const db_instruction *decl = &DB_INS262(p, link - 1);
        if (equal(name, DB_STR262(p, decl->a)) &&
            (visible ? lex_contains(p, decl->lex, lex) :
                       lex_root(p, decl->lex) == lex_root(p, lex))) return 1;
        link = decl->d;
    }
    return 0;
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
    if (equal(t->name,"SUPER") && q->t.kind == '(')
    {
        if (q->scope < 0) return fail(q,t->line,"super() requires a class");
        step(q); if (!need(q,')',"Expected ) after super(")) return 0;
        if (q->t.kind != '.') return fail(q,t->line,"Expected member after super()");
        copy(t->name,"$SUPER");
    }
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
    if (q->with_depth && !qualified(t->name) && !equal(t->name, "THIS") &&
        !local_declared(q->p, t->name, q->lex, 1))
    {
        token base = q->targets[q->with_depth - 1];
        if (!path_part(q, &base, *t))
            return 0;
        *t = base;
    }
    return 1;
}
/* Expressions compile to bounded postfix instructions. Recursive syntax is
 * limited separately from block nesting; expression evaluation is iterative. */
static int expr_add(parser *q, unsigned depth);
static int expr_compare(parser *q, unsigned depth);
static int arguments(parser *q, unsigned depth, unsigned *count)
{
    *count = 0;
    if (!need(q, '(', "Expected (")) return 0;
    if (q->t.kind != ')') for (;;)
    {
        if (*count == DB_PARAM_LIMIT) return fail(q, q->t.line, "Parameter limit reached");
        if (!expr_compare(q, depth + 1)) return 0;
        ++*count;
        if (q->t.kind != ',') break;
        step(q);
    }
    return need(q, ')', "Expected )");
}
static int expr_atom(parser *q, unsigned depth)
{
    token t = q->t;
    db_instruction *j;
    if (depth >= DB_EXPR_LIMIT)
        return fail(q, t.line, "Expression nesting limit reached");
    if (t.kind == '(')
    {
        step(q);
        return expr_compare(q, depth + 1) && need(q, ')', "Expected )");
    }
    if (t.kind == '-' || t.kind == '+')
    {
        step(q);
        if (!expr_atom(q, depth + 1))
            return 0;
        return t.kind == '+' || emit(q, OP_NEG, t.line) != 0;
    }
    if (t.kind == TK_TRUE || t.kind == TK_FALSE)
    {
        step(q);
        j = emit(q, OP_NUMBER, t.line);
        if (!j) return 0;
        j->a = t.kind == TK_TRUE;
        return 1;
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
    if (q->t.kind == '(')
    {
        unsigned argc;
        if (!arguments(q, depth, &argc)) return 0;
        j = emit(q, OP_INVOKE, t.line);
        if (!j || !save(q, t, &j->a)) return 0;
        j->b = argc;
        return 1;
    }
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
static int expr_relation(parser *q, unsigned depth)
{
    if (!expr_add(q, depth)) return 0;
    int op = q->t.kind;
    if (op != '=' && op != TK_EQ && op != '<' && op != '>') return 1;
    unsigned line = q->t.line, code = (op == '=' || op == TK_EQ) ? OP_EQ : op == '<' ? OP_LT : OP_GT;
    step(q);
    if (op == '<' && q->t.kind == '>') { code = OP_NE; step(q); }
    else if ((op == '<' || op == '>') && q->t.kind == '=') { code = op == '<' ? OP_LE : OP_GE; step(q); }
    return expr_add(q, depth) && emit(q, code, line) != 0;
}
#include "syntax248.inc"
static int expression(parser *q, db_instruction *i)
{
    if (!expr_compare(q, 0))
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
    unsigned outer = q->lex;
    db_instruction *i = emit(q, OP_TRY, line);
    if (!i || !lex_enter(q, (int)outer) || !block(q, depth + 1))
        return 0;
    unsigned body = q->lex;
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
        if (!h || !save(q, var, &h->a) || !save(q, type, &h->c) ||
            !lex_enter(q, (int)body) || !block(q, depth + 1))
            return 0;
        h->b = q->p->code_count; /* next sibling handler or FINALLY */
        q->lex = body;
    }
    i->b = q->p->code_count;
    if (keyword(q->t, "FINALLY"))
    {
        step(q);
        if (!lex_enter(q, (int)body) || !block(q, depth + 1))
            return 0;
    }
    q->lex = outer;
    i->c = q->p->code_count;
    return word(q, "ENDTRY", "Expected ENDTRY");
}
static int class_body(parser *q);
static int procedure_body(parser *q, int cid, int vis);
/* Compound updates use the same checked arithmetic and property assignment. */
static int update(parser *q, token t, int op)
{
    db_instruction *i = emit(q, qualified(t.name) ? OP_SET : OP_ASSIGN, t.line);
    if (!i || !save(q, t, &i->a)) return 0;
    db_instruction *v = emit(q, qualified(t.name) ? OP_PROPERTY : OP_VAR, t.line);
    if (!v) return 0;
    v->a = i->a;
    if (op == TK_INC || op == TK_DEC)
    {
        v = emit(q, OP_NUMBER, t.line);
        if (!v) return 0;
        v->a = 1;
    }
    else if (!expr_compare(q, 0)) return 0;
    if (!emit(q, (op == TK_INC || op == TK_PLUS_EQ) ? OP_ADD : OP_SUB, t.line)) return 0;
    i->b = q->p->code_count;
    return 1;
}
static int return_statement(parser *q)
{
    unsigned line = q->t.line;
    step(q);
    db_instruction *i = emit(q, OP_RETURN, line);
    if (!i) return 0;
    if (q->routine == 2) return expression(q, i);
    i->b = q->p->code_count;
    return 1;
}
static int loop_statement(parser *q, unsigned depth)
{
    token t = q->t, counter, hidden = {{0},0,IDENT};
    unsigned outer = q->lex, head;
    int is_for = keyword(t, "FOR");
    if (depth >= DB_TRY_LIMIT) return fail(q, t.line, "Block nesting limit reached");
    step(q);
    if (is_for)
    {
        if (!identifier(q, &counter, "Expected FOR variable") || !path_tail(q, &counter) ||
            !with_target(q, &counter) || !need(q, '=', "Expected = in FOR")) return 0;
        db_instruction *init = emit(q, qualified(counter.name) ? OP_SET : OP_ASSIGN, t.line);
        if (!init || !save(q, counter, &init->a) || !expression(q, init) ||
            !word(q, "TO", "Expected TO") || !lex_enter(q, (int)outer)) return 0;
        /* Unspellable name: internal upper bound, evaluated once per loop entry. */
        hidden.line = t.line;
        unsigned id = q->p->code_count;
        hidden.name[0] = '$'; hidden.name[1] = 'F';
        for (int k=11;k>=2;k--) { hidden.name[k]=(char)('0'+id%10u); id/=10u; }
        db_instruction *decl = emit(q, OP_LOCAL, t.line);
        if (!decl || !save(q, hidden, &decl->a)) return 0;
        db_instruction *limit = emit(q, OP_ASSIGN, t.line);
        if (!limit) return 0;
        limit->a = decl->a;
        if (!expression(q, limit)) return 0;
        head = q->p->code_count;
        db_instruction *cond = emit(q, OP_IF, t.line);
        db_instruction *v = emit(q, qualified(counter.name) ? OP_PROPERTY : OP_VAR, t.line);
        if (!cond || !v || !save(q, counter, &v->a)) return 0;
        v = emit(q, OP_VAR, t.line);
        if (!v) return 0;
        v->a = decl->a;
        if (!emit(q, OP_LE, t.line)) return 0;
        cond->b = q->p->code_count;
    }
    else
    {
        head = q->p->code_count;
        db_instruction *cond = emit(q, OP_IF, t.line);
        if (!cond || !expression(q, cond)) return 0;
    }
    unsigned loop_scope = q->lex;
    if (q->loop_depth == DB_TRY_LIMIT) return fail(q,t.line,"Loop nesting limit reached");
    q->breaks[q->loop_depth++]=0;
    if (!lex_enter(q, (int)loop_scope) || !block(q, depth + 1)) return 0;
    q->lex = loop_scope;
    if (!word(q, is_for ? "ENDFOR" : "ENDWHILE", is_for ? "Expected ENDFOR" : "Expected ENDWHILE")) return 0;
    if (is_for && !update(q, counter, TK_INC)) return 0;
    db_instruction *jump = emit(q, OP_JUMP, t.line);
    if (!jump) return 0;
    jump->a = head;
    DB_INS262(q->p, head).a = q->p->code_count;
    unsigned fix=q->breaks[--q->loop_depth];
    while(fix) { db_instruction *b=&DB_INS262(q->p, fix-1); fix=b->a; b->a=q->p->code_count; }
    q->lex = outer;
    return 1;
}
static int statement(parser *q, unsigned depth)
{
    token t = q->t, other;
    db_instruction *i;
    if (keyword(t,"DO")) return do_statement248(q);
    if (keyword(t,"SET")) {
        step(q); if(!word(q,"PRINTER","Expected PRINTER after SET")) return 0;
        i=emit(q,OP_PRINTER,t.line); if(!i)return 0;
        if(keyword(q->t,"ON")){i->a=1;step(q);return 1;}
        if(keyword(q->t,"OFF")){i->a=2;step(q);return 1;}
        if(!word(q,"TO","Expected ON, OFF or TO"))return 0;
        i->a=3;
        if(q->t.kind==STRING){if(!equal(q->t.name,"SPOOL"))return fail(q,t.line,"Only local SPOOL is supported");step(q);}
        return 1;
    }
    if (keyword(t, "TRY"))
        return try_block(q, depth);
    if (keyword(t,"BREAK")) {
        if (!q->loop_depth) return fail(q,t.line,"BREAK outside loop");
        step(q); i=emit(q,OP_BREAK,t.line); if(!i) return 0;
        i->a=q->breaks[q->loop_depth-1]; q->breaks[q->loop_depth-1]=q->p->code_count; return 1;
    }
    if (keyword(t, "LOCAL"))
    {
        step(q);
        for (;;)
        {
            if (!identifier(q, &other, "Expected local variable name")) return 0;
            if (equal(other.name, "THIS")) return fail(q, other.line, "Invalid local variable name");
            for (unsigned k = 0; k < q->p->code_count; k++)
                if (DB_INS262(q->p, k).op == OP_LOCAL && DB_INS262(q->p, k).lex == q->lex &&
                    equal(DB_STR262(q->p, DB_INS262(q->p, k).a), other.name))
                    return fail(q, other.line, "Duplicate LOCAL declaration");
            i = emit(q, OP_LOCAL, other.line);
            if (!i || !save(q, other, &i->a)) return 0;
            if (q->t.kind != ',') return 1;
            step(q);
        }
    }
    if (keyword(t, "RETURN"))
    {
        if (!q->routine && !q->root) return fail(q, t.line, "RETURN outside procedure or function");
        return return_statement(q);
    }
    if (keyword(t, "WHILE") || keyword(t, "FOR")) return loop_statement(q, depth);
    if (keyword(t, "IF"))
    {
        unsigned outer = q->lex;
        if (depth >= DB_TRY_LIMIT) return fail(q, t.line, "Block nesting limit reached");
        step(q);
        i = emit(q, OP_IF, t.line);
        if (!i || !expression(q, i) || !lex_enter(q, (int)outer) || !block(q, depth + 1)) return 0;
        if (keyword(q->t, "ELSE"))
        {
            db_instruction *jump = emit(q, OP_JUMP, q->t.line);
            if (!jump) return 0;
            i->a = q->p->code_count;
            step(q);
            if (!lex_enter(q, (int)outer) || !block(q, depth + 1)) return 0;
            jump->a = q->p->code_count;
        }
        else i->a = q->p->code_count;
        q->lex = outer;
        return word(q, "ENDIF", "Expected ENDIF");
    }
    if (keyword(t, "WITH"))
    {
        step(q);
        if (q->with_depth == 8 || depth >= DB_TRY_LIMIT)
            return fail(q, t.line, "WITH nesting limit reached");
        if (!need(q, '(', "Expected ( after WITH") ||
            !identifier(q, &other, "Expected WITH object") || !path_tail(q, &other) ||
            !with_target(q, &other) || !need(q, ')', "Expected )"))
            return 0;
        unsigned outer = q->lex;
        if (!lex_enter(q, (int)outer)) return 0;
        q->targets[q->with_depth++] = other;
        while (q->t.kind && !keyword(q->t, "ENDWITH"))
        {
            if (!statement(q, depth + 1))
                return 0;
        }
        q->with_depth--;
        q->lex = outer;
        return word(q, "ENDWITH", "Expected ENDWITH");
    }
    if (t.kind == '?' || t.kind == TK_PRINT_MORE || keyword(t, "THROW") || keyword(t, "RAISE"))
    {
        step(q);
        i = emit(q, t.kind == '?' ? OP_PRINT : t.kind == TK_PRINT_MORE ? OP_PRINT_MORE : OP_THROW, t.line);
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
    if (q->t.kind == TK_INC || q->t.kind == TK_DEC || q->t.kind == TK_PLUS_EQ || q->t.kind == TK_MINUS_EQ)
    {
        int op = q->t.kind; step(q); return update(q, t, op);
    }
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
        if (!identifier(q, &other, "Expected class name")) return 0;
        i = emit(q, OP_NEW, t.line);
        if (!i || !save(q,t,&i->a) || !save(q,other,&i->b) || !arguments(q,0,&i->c)) return 0;
        i->d=q->p->code_count;
        return 1;
    }
    unsigned cut = 0;
    for (unsigned k = 0; t.name[k]; k++)
        if (t.name[k] == '.')
            cut = k;
    if (q->t.kind != '(') return fail(q, q->t.line, "Expected = or method call");
    i = emit(q, cut ? OP_CALL : OP_PROC_CALL, t.line);
    if (!i) return 0;
    if (cut)
    {
        other = t;
        copy(other.name, t.name + cut + 1);
        t.name[cut] = 0;
        if (!save(q, other, &i->b)) return 0;
    }
    if (!save(q, t, &i->a)) return 0;
    if (!arguments(q, 0, &i->d)) return 0;
    i->c = q->p->code_count;
    return 1;
}
static int block(parser *q, unsigned depth)
{
    while (q->t.kind)
    {
        if (q->t.kind < 0)
            return fail(q, q->t.line, "Invalid token");
        if (keyword(q->t, "CATCH") || keyword(q->t, "FINALLY") || keyword(q->t, "ENDTRY") ||
            keyword(q->t, "END") || keyword(q->t, "ELSE") || keyword(q->t, "ENDIF") ||
            keyword(q->t, "ENDWHILE") || keyword(q->t, "ENDFOR"))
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
        else if ((keyword(q->t, "PROCEDURE") || keyword(q->t, "FUNCTION")))
        {
            if (depth || q->scope >= 0 || q->lex != q->root)
                return fail(q, q->t.line, "PROCEDURE must be declared at program level");
            if (!procedure_body(q, -1, DB_PUBLIC)) return 0;
        }
        else if (!statement(q, depth))
            return 0;
    }
    return 1;
}
static int procedure_body(parser *q, int cid, int vis)
{
    db_program *p = q->p;
    token method;
    unsigned function = keyword(q->t, "FUNCTION");
    step(q);
    if (!identifier(q, &method, "Expected method name")) return 0;
    if (p->method_count == DB_METHOD_LIMIT)
        return fail(q, method.line, "Method limit reached");
#ifdef REDE_DBASEW262
    if(!room_method293(p))return fail(q,method.line,"Not enough memory for methods");
#endif
    db_method *m = &DB_METHOD293(p,p->method_count++);
    *m = (db_method){.declaring=cid, .visibility=vis, .function=function};
    if (!save(q, method, &m->name)) return 0;
    db_instruction *jump = emit(q, cid < 0 ? OP_PROC : OP_METHOD, method.line);
    if (!jump) return 0;
    unsigned outer = q->lex, oldroutine = q->routine;
    if (!lex_enter(q, -1)) return 0;
    q->routine = function ? 2 : 1;
    m->start = p->code_count;
    if (q->t.kind == '(')
    {
        step(q);
        if (q->t.kind != ')') for (;;)
        {
            token param;
            if (m->argc == DB_PARAM_LIMIT) return fail(q, q->t.line, "Parameter limit reached");
            if (!identifier(q, &param, "Expected parameter name")) return 0;
            if (equal(param.name, "THIS")) return fail(q, param.line, "Invalid parameter name");
            for (unsigned k=0;k<m->argc;k++)
                if (equal(DB_STR262(p, m->params[k]),param.name)) return fail(q,param.line,"Duplicate parameter");
            if (!save(q,param,&m->params[m->argc])) return 0;
            db_instruction *decl = emit(q, OP_LOCAL, param.line);
            if (!decl) return 0;
            decl->a = m->params[m->argc++];
            decl->b = 1;
            if (q->t.kind != ',') break;
            step(q);
        }
        if (!need(q, ')', "Expected )")) return 0;
    }
    for(unsigned k=0;k+1<p->method_count;k++)
        if(DB_METHOD293(p,k).start >= q->first && DB_METHOD293(p,k).declaring==cid && DB_METHOD293(p,k).argc==m->argc && equal(DB_STR262(p, DB_METHOD293(p,k).name),method.name))
            return fail(q,method.line,"Duplicate overload signature");
    if (m->argc) m->param = m->params[0];
    while (q->t.kind && !keyword(q->t, "RETURN") && !keyword(q->t, "ENDCLASS"))
        if (!statement(q, 0)) return 0;
    if (!keyword(q->t, "RETURN")) return fail(q,q->t.line,"Expected RETURN");
    if (!return_statement(q)) return 0;
    m->end = jump->a = p->code_count;
    q->lex = outer; q->routine = oldroutine;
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
    unsigned outer = q->lex;
    if (!lex_enter(q, -1)) return 0;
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
        if ((keyword(q->t, "PROCEDURE") || keyword(q->t, "FUNCTION")))
        {
            if (!procedure_body(q, cid, vis)) return 0;
        }
        else if (decl || keyword(q->t,"PROPERTY"))
        {
            int property=keyword(q->t,"PROPERTY"); if(property) step(q);
            token v;
            if (!identifier(q, &v, "Expected member name"))
                return 0;
            db_instruction *j = emit(q, OP_DECLARE, v.line);
            if (!j || !save(q, v, &j->a))
                return 0;
            j->c = (unsigned)vis;
            if(property && (keyword(q->t,"READ") || keyword(q->t,"WRITE"))) {
                db_instruction *a=emit(q,OP_PROPERTY,v.line); if(!a) return 0;
                j->d=q->p->code_count;
                while(keyword(q->t,"READ") || keyword(q->t,"WRITE")) {
                    int rd=keyword(q->t,"READ"); step(q); token accessor;
                    unsigned *slot=rd?&a->a:&a->b;
                    if(*slot || !identifier(q,&accessor,"Expected property accessor") || !save(q,accessor,slot)) return 0;
                }
            }
            else if (q->t.kind == '=')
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
    q->lex = outer;
    return 1;
}
static int parent_type(const db_program *p, int c)
{
    if (c >= 0)
        return p->classes[c].parent;
    if (kind275(c))
        return !nonvisual292(kind275(c)) ? DB_BASE_BUTTON : DB_BASE_OBJECT;
    if (c == DB_DIV_ZERO || c == DB_OVERFLOW || c == DB_TYPE_ERROR)
        return DB_BASE_EXCEPTION;
    if (c == DB_BASE_EXCEPTION || c == DB_BASE_FORM || c == DB_BASE_BUTTON || c == DB_BASE_STRING || c == DB_BASE_PRINTER)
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
            db_instruction *j = &DB_INS262(p, i);
            if (j->op == OP_METHOD)
            {
                i = j->a - 1;
                continue;
            }
            if (j->op != OP_DECLARE)
                continue;
            for (unsigned k = cls->start; k < i; k++)
            {
                db_instruction *d = &DB_INS262(p, k);
                if (d->op == OP_METHOD)
                {
                    k = d->a - 1;
                    continue;
                }
                if (d->op == OP_DECLARE && equal(DB_STR262(p, d->a), DB_STR262(p, j->a)))
                    return fail(q, j->line, "Duplicate member declaration");
            }
        }
    }
    for (unsigned i = q->first; i < p->code_count; i++)
    {
        db_instruction *j = &DB_INS262(p, i);
#ifdef REDE_DBASEW262
        if (!(i & 4095u) && db_break263()) return fail(q, j->line, "Interrupted");
#endif
        if (j->op == OP_NEW)
        {
            int c = find_class(p, DB_STR262(p, j->b));
            if (c == -1)
                return fail(q, j->line, "Unknown class in NEW");
            j->b = kind275(c) ? (unsigned)(NEW275 + kind275(c)) : (unsigned)(c + DB_CLASS_BIAS);
            int button=is_a(p,c,DB_BASE_BUTTON);
            if (button && !j->c) return fail(q,j->line,"PUSHBUTTON requires a FORM owner");
            if (j->c>(button?2u:1u)) return fail(q,j->line,"Invalid constructor argument count");
        }
        else if (j->op == OP_CATCH || (j->op == OP_THROW && j->a))
        {
            int c = find_class(p, DB_STR262(p, (j->op == OP_CATCH ? j->c : j->a)));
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
    q.l = (lexer){.p=src, .n=n, .line=1};
#ifdef REDE_DBASEW262
    q.l.stream = p->stream262;
#endif
    q.scope = -1;
    p->method_count = p->member_count = 0;
    p->exited=0; p->exit_code=p->last_error=0; p->last_child_exit=0xffffffffu;
    p->do_loader = 0;
    p->do_context = 0;
    p->module_count = 1;
    p->modules[0] = (db_module248){0};
    p->script_context=0; p->script_runner=0;
    #ifdef REDE_PRINT207
    db_cancel(p);
    #endif
    p->count = p->code_count = p->object_count = p->output_count = 0;
    p->last_local262 = p->entry267 = 0;
    p->lex_count = p->pool_used = 0;
    p->line = 1;
    p->error = 0;
    p->error_line = 0;
    p->runtime_error = 0;
    p->runtime_line = 0;
    p->runtime_type = DB_BASE_EXCEPTION;
    p->runtime_message[0] = 0;
    db_cancel(p);
#ifdef REDE_DBASEW262
    if (!room_string262(p, 1) || !room_scope262(p))
        return fail(&q, 1, "Not enough memory for interpreter");
#endif
    p->lex_count = p->pool_used = 1;
    DB_PARENT262(p, 0) = -1;
    DB_STR262(p, 0)[0] = 0;
    if (n >= 3 && src[0] == 0xef && src[1] == 0xbb && src[2] == 0xbf)
        q.l.i = 3;
    step(&q);
    if (!block(&q, 0) || !resolve(&q))
        return 0;
    p->modules[0].end = p->code_count;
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
    VAL_OBJECT, VAL_BIGINT285, VAL_BIGFLOAT285
};
#ifdef REDE_GMP285
#include "big285.h"
#endif
static db_variable *local_var(db_program *p, const char *name)
{
    db_runtime *r = &p->exec;
    for (unsigned i = r->local_count; i; i--)
    {
        db_variable *v = &r->locals[i-1];
        if (v->call == r->call_depth && lex_contains(p, v->lex, r->lex) &&
            equal(DB_STR262(p, v->name), name)) return v;
    }
    return 0;
}
static void prune_locals(db_program *p, unsigned lex)
{
    db_runtime *r = &p->exec;
    for (unsigned i = 0; i < r->local_count;)
    {
        db_variable *v = &r->locals[i];
        if (v->call == r->call_depth && !lex_contains(p, v->lex, lex))
        {
            /* Keep declaration order for shadowing. Caller frames are retained. */
            for (unsigned j = i + 1; j < r->local_count; j++) r->locals[j-1] = r->locals[j];
            r->local_count--;
        }
        else i++;
    }
    r->lex = lex;
}
static db_variable *declare_local(db_program *p, unsigned name)
{
    db_runtime *r = &p->exec;
    db_variable *v = 0;
    for (unsigned i=0;i<r->local_count;i++)
        if (r->locals[i].call==r->call_depth && r->locals[i].lex==r->lex &&
            equal(DB_STR262(p, r->locals[i].name),DB_STR262(p, name))) { v=&r->locals[i]; break; }
    if (!v) { if (r->local_count == DB_LOCAL_LIMIT) return 0; v=&r->locals[r->local_count++]; }
    *v = (db_variable){.name=name, .lex=r->lex, .call=r->call_depth, .object=-1, .kind=VAL_NONE};
    return v;
}
static db_variable *global_var(db_program *p, const char *name)
{
    db_runtime *r = &p->exec;
    for (unsigned i = 0; i < r->var_count; i++)
        if (equal(DB_STR262(p, r->vars[i].name), name)) return &r->vars[i];
    return 0;
}
static db_variable *var(db_program *p, unsigned name, int create)
{
    db_runtime *r = &p->exec;
    const char *text = DB_STR262(p, name);
    db_variable *v = local_var(p, text);
    if (v) return v;
    if (local_declared(p, text, r->lex, 1)) return 0;
    v = global_var(p, text);
    if (v) return v;
    if (!create || r->var_count == DB_GLOBAL_LIMIT || local_declared(p, text, r->lex, 0)) return 0;
    v = &r->vars[r->var_count++];
    *v = (db_variable){.name=name, .object=-1, .kind=VAL_NONE};
    return v;
}
static const char *var_error(db_program *p, unsigned name)
{
    return local_declared(p, DB_STR262(p, name), p->exec.lex, 0) ?
           "LOCAL variable is outside its scope or not declared yet" : "Variable limit reached";
}
int db_button_class(const db_program *p, int c)
{
    return is_a(p, c, DB_BASE_BUTTON);
}
#ifdef REDE_DBASEW262
#include "formprops292.h"
static int form_property292(const char *name)
{
    for(int k=0;k<PROP_COUNT292;k++) if(equal(name,prop_keys292[k])) return 1;
    return 0;
}
#endif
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
static int method_find(db_program *p, int cls, const char *name, int lexical, int argc)
{
    if (lexical >= 0 && is_a(p, cls, lexical))
        for (unsigned k = 0; k < p->method_count; k++)
        {
            db_method *m = &DB_METHOD293(p,k);
            if (m->declaring == lexical && m->visibility == DB_PRIVATE &&
                equal(name, DB_STR262(p, m->name)) && (argc<0 || m->argc==(unsigned)argc))
                return (int)k;
        }
    for (int c = cls; c >= 0; c = p->classes[c].parent)
        for (unsigned k = 0; k < p->method_count; k++)
        {
            db_method *m = &DB_METHOD293(p,k);
            if (m->declaring == c && equal(name, DB_STR262(p, m->name)) && (argc<0 || m->argc==(unsigned)argc))
            {
                if (m->visibility == DB_PRIVATE && c != cls && c != lexical)
                    continue;
                return accessible(p, c, m->visibility) ? (int)k : -2;
            }
        }
    return -1;
}
static db_member *member_find_from(db_program *p, int object, const char *name, int *denied, int super)
{
    int scope = p->exec.scope, cls = super ? parent_type(p,scope) : p->objects[object].class_id;
    *denied = 0;
    if (!super && scope >= 0 && is_a(p, cls, scope))
        for (unsigned k = 0; k < p->member_count; k++)
        {
            db_member *m = &p->members[k];
            if (m->owner == object && m->declaring == scope && m->visibility == DB_PRIVATE &&
                equal(name, DB_STR262(p, m->name)))
                return m;
        }
    for (int c = cls; c >= 0; c = p->classes[c].parent)
        for (unsigned k = 0; k < p->member_count; k++)
        {
            db_member *m = &p->members[k];
            if (m->owner == object && m->declaring == c && equal(name, DB_STR262(p, m->name)))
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
#ifdef REDE_DBASEW262
    if(!super && !*denied && form_class(p,p->objects[object].class_id) && form_property292(name))
        for(unsigned k=0;k<p->member_count;k++) {
            db_member *m=&p->members[k];
            if(m->owner==object && m->declaring==DB_BASE_FORM && equal(name,DB_STR262(p,m->name))) return m;
        }
#endif
    return 0;
}
static db_member *member_find(db_program *p,int object,const char *name,int *denied)
{ return member_find_from(p,object,name,denied,0); }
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
    if (equal(name, "THIS") || equal(name,"$SUPER"))
        return r->self;
    db_variable *v = local_var(p, name);
    if (v) return v->object;
    if (local_declared(p, name, r->lex, 1)) return -1;
    if (r->param && equal(name, DB_STR262(p, r->param))) return r->sender;
    v = global_var(p, name);
    if (v) return v->object;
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
    int object = base_object(p, name), super=equal(name,"$SUPER");
    while (*path)
    {
        if (!valid_object(p, object) || !part(&path, name))
            return -1;
        if (equal(name, "OWNER")) { object = p->objects[object].owner; continue; }
        int denied;
        db_member *m = member_find_from(p, object, name, &denied,super); super=0;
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
static int run_range(db_program *,int,int,int,const db_method *,unsigned,unsigned,const db_value *,db_value *,db_exception *);
static int read_member(db_program *,db_member *,db_value *,db_exception *,unsigned);
static int write_member(db_program *,db_member *,const db_value *,db_exception *,unsigned);
static int state_property275(db_object *o, const char *name)
{
    int k = kind275(o->class_id);
    return ((k == CHECK275 || k == RADIO275) && equal(name,"CHECKED")) ||
           (k == LIST275 && equal(name,"ITEMINDEX"));
}
static int member_value_from(db_program *p, int object, const char *name, db_value *v, int super, db_exception *e, unsigned line)
{
    db_object *o = &p->objects[object];
    int denied; db_member *declared=member_find_from(p,object,name,&denied,super);
    if(declared) return read_member(p,declared,v,e,line);
    if(denied) return raise_at(e,line,"Member is not accessible");
    if (state_property275(o, name))
    {
        v->kind = VAL_INT;
        v->number = o->state275;
        return 1;
    }
    if (equal(name, "OWNER"))
    {
        if (!valid_object(p, o->owner)) return raise_at(e,line,"Unknown or inaccessible member");
        v->kind = VAL_OBJECT; v->number = o->owner; return 1;
    }
    int *geo = geometry_property(o, name);
    if (geo)
    {
        v->kind = VAL_INT;
        v->number = *geo;
        return 1;
    }
    if (is_a(p,o->class_id,DB_BASE_STRING) && equal(name,"LENGTH")) { v->kind=VAL_INT; v->number=(int)length(o->text); return 1; }
    if (equal(name, "TEXT") || (is_a(p,o->class_id,DB_BASE_STRING) && equal(name,"VALUE")))
    {
        v->kind = VAL_STRING;
        copy(v->text, o->text);
        return 1;
    }
    return raise_at(e,line,"Unknown or inaccessible member");
}
static int member_value(db_program *p,int object,const char *name,db_value *v,db_exception *e,unsigned line)
{ return member_value_from(p,object,name,v,0,e,line); }
static db_member *member_create(db_program *p, int object, unsigned name, int vis)
{
    if (p->member_count == DB_MEMBER_LIMIT)
        return 0;
#ifdef REDE_DBASEW262
    if (!room_members293(p)) return 0;
#endif
    db_member *m = &p->members[p->member_count++];
    *m = (db_member){0};
    m->owner = object;
    m->declaring = p->exec.scope;
    m->visibility = vis;
    m->name = name;
    m->kind = VAL_NONE;
    m->number = 0; m->reader=m->writer=0;
    return m;
}
static db_member *member_local(db_program *p, int object, int declaring, unsigned name)
{
    for (unsigned k = 0; k < p->member_count; k++)
    {
        db_member *m = &p->members[k];
        if (m->owner == object && m->declaring == declaring &&
            equal(DB_STR262(p, m->name), DB_STR262(p, name)))
            return m;
    }
    return 0;
}
static void assign_member(db_member *m, const db_value *v)
{
    m->kind = v->kind;
#ifdef REDE_GMP285
    m->big=big_kind285(v->kind)?v->big:0;
#endif
    m->number = v->kind == VAL_INT || v->kind == VAL_OBJECT ? v->number : 0;
    if (v->kind == VAL_STRING)
        copy(m->text, v->text);
}
static db_member *accessor_field(db_program *p,db_member *m,unsigned name)
{
    int old=p->exec.scope; p->exec.scope=m->declaring;
    db_member *field=0;
    for(int cls=m->declaring;cls>=0 && !field;cls=parent_type(p,cls))
        for(unsigned k=0;k<p->member_count;k++) {
            db_member *f=&p->members[k];
            if(f->owner==m->owner && f->declaring==cls && equal(DB_STR262(p, f->name),DB_STR262(p, name))) {
                if(accessible(p,cls,f->visibility)) field=f;
                break;
            }
        }
    p->exec.scope=old;
    return field && field!=m && !field->reader && !field->writer ? field : 0;
}
static int accessor_method(db_program *p,db_member *m,unsigned name,int argc)
{
    int old=p->exec.scope; p->exec.scope=m->declaring;
    int idx=method_find(p,p->objects[m->owner].class_id,DB_STR262(p, name),m->declaring,argc);
    p->exec.scope=old; return idx;
}
static int read_member(db_program *p,db_member *m,db_value *v,db_exception *e,unsigned line)
{
    if(m->reader || m->writer) {
        if(!m->reader) return raise_at(e,line,"Property is write-only");
        db_member *f=accessor_field(p,m,m->reader);
        if(f) m=f;
        else {
            int idx=accessor_method(p,m,m->reader,0);
            if(idx<0 || !DB_METHOD293(p,idx).function) return raise_at(e,line,"Invalid property reader");
            db_method *a=&DB_METHOD293(p,idx);
            return run_range(p,m->owner,a->declaring,-1,a,a->start,a->end,0,v,e);
        }
    }
    if(m->kind==VAL_NONE) return raise_at(e,line,"Uninitialized member");
    v->kind=m->kind; v->number=m->number;
#ifdef REDE_GMP285
    v->big=big_kind285(m->kind)?m->big:0;
#endif
    if(v->kind==VAL_STRING) copy(v->text,m->text);
    return 1;
}
static int write_member(db_program *p,db_member *m,const db_value *v,db_exception *e,unsigned line)
{
    if(m->reader || m->writer) {
        if(!m->writer) return raise_at(e,line,"Property is read-only");
        db_member *f=accessor_field(p,m,m->writer);
        if(f) m=f;
        else {
            int idx=accessor_method(p,m,m->writer,1);
            if(idx<0 || DB_METHOD293(p,idx).function) return raise_at(e,line,"Invalid property writer");
            db_method *a=&DB_METHOD293(p,idx);
            return run_range(p,m->owner,a->declaring,-1,a,a->start,a->end,v,0,e);
        }
    }
    assign_member(m,v); return 1;
}
static int super_direct(const char *path)
{
    if(*path!='$') return 0;
    unsigned dots=0; for(;*path;path++) if(*path=='.') dots++;
    return dots==1;
}
static int store_member(db_program *p, unsigned offset, const db_value *v, db_exception *e,
                        unsigned line)
{
    const char *path = DB_STR262(p, offset);
    char name[DB_NAME_CAP];
    int object = split_member(p, path, name);
    if (object < 0)
        return raise_at(e, line, "Unknown member object");
    db_object *o = &p->objects[object];
    int denied, super=super_direct(path);
    db_member *m=member_find_from(p,object,name,&denied,super);
    if(m) return write_member(p,m,v,e,line);
    if(denied) return raise_at(e,line,"Member is not accessible");
#ifdef REDE_DBASEW262
    if (equal(name,"ONCLICK") && v->kind == VAL_INT && v->number == 0 &&
        (form_class(p,o->class_id) || db_button_class(p,o->class_id)))
    {
        o->handler = -1;
        return 1;
    }
#endif
    if (state_property275(o, name))
    {
        if (v->kind != VAL_INT || v->number < 0 ||
            v->number > (kind275(o->class_id) == LIST275 ? 255 : 1))
            return raise_at(e, line, "Invalid control state");
        o->state275 = v->number;
        return 1;
    }
    if (equal(name, "OWNER")) return raise_at(e, line, "Owner is read-only");
    int *geo = geometry_property(o, name);
    if (geo)
    {
        if (v->kind != VAL_INT)
            return raise_type(e, line, DB_TYPE_ERROR, "Integer geometry required");
        int horizontal = geo == &o->x || geo == &o->w;
        int button = db_button_class(p, o->class_id);
        /* Both PE targets define _WIN32. Only the graphical compiler and
           graphical DBRUN use the DBASEW interpreter configuration. */
        int maxgeo = horizontal ? (int)DISPLAY213_MAX_COLS : 80;
#ifdef REDE_DBASEW262
        if (button || kind275(o->class_id) || form_class(p, o->class_id))
            maxgeo = DB_PIXEL_MAX272;
#endif
        if (v->number < -maxgeo || v->number > maxgeo ||
            ((geo == &o->w || geo == &o->h) && v->number < 1) ||
            (button && (geo == &o->x || geo == &o->y) && v->number < 0))
            return raise_at(e, line, "Geometry out of range");
        *geo = v->number;
        return 1;
    }
    if (is_a(p,o->class_id,DB_BASE_STRING) && equal(name,"LENGTH")) return raise_at(e,line,"Length is read-only");
    if (equal(name, "TEXT") || (is_a(p,o->class_id,DB_BASE_STRING) && equal(name,"VALUE")))
    {
        if (v->kind != VAL_STRING)
            return raise_type(e, line, DB_TYPE_ERROR, "String Text required");
        copy(o->text, v->text);
        return 1;
    }
#ifdef REDE_DBASEW262
    if(!m && !super && !denied && form_class(p,o->class_id) && form_property292(name))
    {
        unsigned cut=0;
        for(unsigned i=0;path[i];i++) if(path[i]=='.') cut=i;
        m=member_create(p,object,offset+cut+1,DB_PUBLIC);
        if(!m) return raise_at(e,line,"Member limit reached");
        m->declaring=DB_BASE_FORM;
        return write_member(p,m,v,e,line);
    }
#endif
    if (!m)
    {
        if (super || denied || p->exec.scope < 0 || object != p->exec.self)
            return raise_at(e, line, "Member is not accessible");
        unsigned cut = 0;
        for (unsigned i = 0; path[i]; i++)
            if (path[i] == '.')
                cut = i;
        m = member_create(p, object, offset + cut + 1, DB_PUBLIC);
        if (!m)
            return raise_at(e, line, "Member limit reached");
    }
    return write_member(p,m,v,e,line);
}
static void release_object(db_program *p, int object)
{
    if (!valid_object(p, object))
        return;
    for (unsigned i = 0; i < p->object_count; i++)
        if (p->objects[i].active && p->objects[i].owner == object)
            release_object(p, (int)i);
#ifdef REDE_PRINT207
    if(p->objects[object].printer_handle) (void)ClosePrinter((void*)(uintptr_t)p->objects[object].printer_handle);
#endif
    p->objects[object].printer_handle=p->objects[object].printer_job=0;
#ifdef REDE_DBASEW262
    int owner293=p->objects[object].owner;
    if (valid_object(p,owner293) && p->objects[owner293].child_count293)
        p->objects[owner293].child_count293--;
#endif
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
        if (p->exec.vars[i].object == object) p->exec.vars[i].object = -1;
    for (unsigned i = 0; i < p->exec.local_count; i++)
        if (p->exec.locals[i].object == object) p->exec.locals[i].object = -1;
}
/* Shared by NEW and the declaration-only form preview. A value in the
   object always has the same units as the source property and its getter. */
static void default_geometry272(db_program *p, db_object *o, unsigned index, int button)
{
    int step = (int)(index % 6);
#ifdef REDE_DBASEW262
    if (button || form_class(p, o->class_id))
    {
        o->x = button ? 0 : 50 + step * 24;
        o->y = button ? 0 : 50 + step * 24;
        o->w = button ? 66 : 354;
        o->h = button ? 24 : 226;
        return;
    }
#else
    (void)p;
#endif
    o->x = button ? 0 : 4 + step * 3;
    o->y = button ? 0 : 2 + step;
    o->w = button ? 8 : 40;
    o->h = button ? 1 : 10;
}
static int alloc_object(db_program *p, int cls, int owner)
{
    unsigned j = 0;
    while (j < p->object_count && p->objects[j].active)
        j++;
    if (j == DB_OBJECT_LIMIT)
        return -1;
#ifdef REDE_DBASEW262
    if (valid_object(p,owner) && form_class(p,p->objects[owner].class_id) &&
        p->objects[owner].child_count293 >= DB_FORM_COMPONENTS293) return -1;
    if (!room_objects293(p,j+1)) return -1;
    if (valid_object(p,owner) && form_class(p,p->objects[owner].class_id))
        p->objects[owner].child_count293++;
#endif
    if (j == p->object_count)
        p->object_count++;
    db_object *o = &p->objects[j];
    int button = db_button_class(p, cls);
    *o = (db_object){.class_id = cls,
                     .active = 1,
                     .generation = ++p->exec.generation,
                     .owner = owner,
                     .handler = -1};
    default_geometry272(p, o, j, button);
    copy(o->text, button ? "Button" : cls < 0 ? "FORM" : p->classes[cls].name);
    return (int)j;
}
static int value_text(const db_value *v, char *out)
{
#ifdef REDE_GMP285
    if(big_kind285(v->kind)){
        char *s=big_text285(v);if(!s)return 0;
        if(gmp285_len(s)>=DB_TEXT_CAP){gmp285_free(s);return 0;}
        copy(out,s);gmp285_free(s);return 1;
    }
#endif
    if (v->kind == VAL_STRING)
    {
        copy(out, v->text);
        return 1;
    }
    if (v->kind == VAL_OBJECT)
    {
        copy(out, "Object");
        return 1;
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
    return 1;
}
static int invoke(db_program *, unsigned, int, unsigned, const db_value *, db_value *, db_exception *, unsigned);
static int eval_many(db_program *p, unsigned start, unsigned end, db_value *out, unsigned count, db_exception *e)
{
    db_value *stack = p->exec.eval_stack+p->exec.eval_base;
    unsigned cap=DB_EVAL_LIMIT-p->exec.eval_base;
    unsigned n = 0;
    db_runtime *r = &p->exec;
    for (unsigned at = start; at < end; at++)
    {
#ifdef REDE_DBASEW262
        if (at != start && !((at - start) & 511u) && db_break263())
        {
            p->exited = 1;
            return 0;
        }
#endif
        db_instruction *i = &DB_INS262(p, at);
        if (i->op == OP_INVOKE)
        {
            if (n < i->b || n-i->b >= cap) return raise_at(e,i->line,"Invalid function arguments");
            db_value result;
            unsigned base=r->eval_base; r->eval_base+=n;
            int ok=invoke(p,i->a,1,i->b,stack+n-i->b,&result,e,i->line);
            r->eval_base=base; if(!ok) return 0;
            n -= i->b; stack[n++] = result;
            continue;
        }
        if (i->op >= OP_NOT && i->op <= OP_OR)
        {
            unsigned need = i->op == OP_NOT ? 1 : 2;
#ifdef REDE_GMP285
            if(n>=need && big_numeric285(&stack[n-1]) && big_numeric285(&stack[n-need]) &&
               (big_kind285(stack[n-1].kind)||big_kind285(stack[n-need].kind))){
                int a=big_truth285(&stack[n-need]),b=big_truth285(&stack[n-1]);n-=need-1;
                stack[n-1]=(db_value){.kind=VAL_INT,.number=i->op==OP_NOT?!a:i->op==OP_AND?a&&b:i->op==OP_XOR?a!=b:a||b};continue;
            }
#endif
            if (n < need || stack[n-1].kind != VAL_INT || stack[n-need].kind != VAL_INT)
                return raise_type(e, i->line, DB_TYPE_ERROR, "Logical operand required");
            int a = !!stack[n-need].number, b = !!stack[n-1].number;
            n -= need - 1;
            stack[n-1].number = i->op == OP_NOT ? !a : i->op == OP_AND ? a && b :
                                i->op == OP_XOR ? a != b : a || b;
            continue;
        }
        if (i->op == OP_NEG)
        {
#ifdef REDE_GMP285
            if(n && big_kind285(stack[n-1].kind)){
                db_value zero={.kind=VAL_INT};if(!big_binary285(p,&zero,&stack[n-1],OP_SUB,e,i->line))return 0;
                stack[n-1]=zero;continue;
            }
#endif
            if (!n || stack[n - 1].kind != VAL_INT)
                return raise_type(e, i->line, DB_TYPE_ERROR, "Numeric operand required");
            if (stack[n - 1].number == (-2147483647 - 1))
                return raise_type(e, i->line, DB_OVERFLOW, "Integer overflow");
            stack[n - 1].number = -stack[n - 1].number;
            continue;
        }
        if (i->op >= OP_EQ && i->op <= OP_GE)
        {
            if (n < 2) return raise_at(e, i->line, "Invalid comparison");
            db_value *b = &stack[--n], *a = &stack[n-1];
#ifdef REDE_GMP285
            if(big_kind285(a->kind)||big_kind285(b->kind)){
                if(!big_numeric285(a)||!big_numeric285(b))return raise_type(e,i->line,DB_TYPE_ERROR,"Numeric comparison required");
                int x=big_compare285(a,b);
                *a=(db_value){.kind=VAL_INT,.number=i->op==OP_EQ?x==0:i->op==OP_NE?x!=0:i->op==OP_LT?x<0:i->op==OP_LE?x<=0:i->op==OP_GT?x>0:x>=0};continue;
            }
#endif
            if (a->kind == VAL_STRING && b->kind == VAL_STRING)
            {
                unsigned k = 0;
                while (a->text[k] && a->text[k] == b->text[k]) ++k;
                a->kind = b->kind = VAL_INT;
                a->number = (unsigned char)a->text[k];
                b->number = (unsigned char)b->text[k];
            }
            if (a->kind != VAL_INT || b->kind != VAL_INT)
                return raise_type(e, i->line, DB_TYPE_ERROR, "Numeric comparison required");
            int x = a->number, y = b->number;
            a->number = i->op == OP_EQ ? x == y : i->op == OP_NE ? x != y :
                        i->op == OP_LT ? x < y : i->op == OP_LE ? x <= y :
                        i->op == OP_GT ? x > y : x >= y;
            continue;
        }
        if (i->op >= OP_ADD && i->op <= OP_DIV)
        {
            if (n < 2)
                return raise_at(e, i->line, "Invalid expression");
            db_value *b = &stack[--n], *a = &stack[n - 1];
#ifdef REDE_GMP285
            if(big_kind285(a->kind)||big_kind285(b->kind)){
                if(!big_binary285(p,a,b,i->op,e,i->line))return 0;
                continue;
            }
#endif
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
        if (n == cap)
            return raise_at(e, i->line, "Expression stack limit reached");
        db_value *v = &stack[n++];
        v->kind = VAL_STRING;
        if (i->op == OP_NUMBER)
        {
            v->kind = VAL_INT;
            v->number = (int)i->a;
        }
        else if (i->op == OP_LITERAL)
            copy(v->text, DB_STR262(p, i->a));
        else if (i->op == OP_VAR)
        {
            const char *name = DB_STR262(p, i->a);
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
#ifdef REDE_GMP285
                    if(big_kind285(v->kind))v->big=src->big;
                    else
#endif
                    if (v->kind == VAL_INT)
                        v->number = src->number;
                    else
                        copy(v->text, src->text);
                }
                else if (src || local_declared(p, name, r->lex, 1))
                    return raise_at(e, i->line, "LOCAL variable is uninitialized");
                else {
                    if(!valid_object(p,r->self)) return raise_at(e,i->line,local_declared(p,name,r->lex,0)?var_error(p,i->a):"Unknown scalar variable");
                    unsigned base=r->eval_base; r->eval_base+=n;
                    int ok=member_value(p,r->self,name,v,e,i->line); r->eval_base=base;
                    if(!ok) return 0;
                }
            }
        }
        else if (i->op == OP_PROPERTY)
        {
            char name[DB_NAME_CAP];
            int object = split_member(p, DB_STR262(p, i->a), name);
            if (object >= 0)
            {
                unsigned base=r->eval_base; r->eval_base+=n;
                int ok=member_value_from(p,object,name,v,super_direct(DB_STR262(p, i->a)),e,i->line); r->eval_base=base;
                if(!ok) return 0;
            }
            else
            {
                const char *path = DB_STR262(p, i->a);
                char root[DB_NAME_CAP];
                if (!part(&path, root))
                    return raise_at(e, i->line, "Invalid property");
                const db_exception *value = 0;
                for (unsigned j = r->depth; j; j--)
                {
                    db_try_frame *f = &r->frames[j - 1];
                    if (f->phase == PH_CATCH && equal(DB_STR262(p, DB_INS262(p, f->handler).a), root))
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
    if (n != count)
        return raise_at(e, start < p->code_count ? DB_INS262(p, start).line : p->line, "Invalid expression or argument list");
    for (unsigned k=0;k<count;k++) out[k]=stack[k];
    return 1;
}
static int eval(db_program *p, unsigned start, unsigned end, db_value *out, db_exception *e)
{
    return eval_many(p,start,end,out,1,e);
}
#include "modules248.inc"
/* Unwind to the nearest handler or FINALLY, without discarding outer catches. */
static int propagate(db_program *p, db_exception *e)
{
    db_runtime *r = &p->exec;
retry248:
    while (r->depth > r->base_depth)
    {
        db_try_frame *f = &r->frames[r->depth - 1];
        db_instruction *t = &DB_INS262(p, f->instruction);
        if (f->phase == PH_FINALLY)
        {
            r->depth--;
            continue;
        }
        f->transfer=0;
        f->pending = *e;
        if (f->phase == PH_TRY)
        {
            for (unsigned h = t->a; h < t->b; h = DB_INS262(p, h).b)
            {
                db_instruction *c = &DB_INS262(p, h);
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
    if (leave_do248(p,e)) goto retry248;
    p->runtime_line = e->line;
    p->runtime_type = e->type;
    copy(p->runtime_message, e->message);
    p->runtime_error = p->runtime_message;
    prune_locals(p, DB_SCOPE_LIMIT);
    r->status = DB_FAILED;
    return 0;
}
static int execute(db_program *p);
/* Synchronous class initializers and event methods use an isolated instruction range. */
static int run_range(db_program *p, int self, int scope, int sender, const db_method *method, unsigned start,
                     unsigned end, const db_value *args, db_value *out, db_exception *e)
{
    db_runtime *r = &p->exec;
    if (r->call_depth >= DB_CALL_LIMIT)
        return raise_at(e, start < p->code_count ? DB_INS262(p, start).line : p->line,
                        "Procedure or method recursion limit reached");
    unsigned pc = r->pc, stop = r->stop, base = r->base_depth, depth = r->depth,
             oldparam = r->param, oldlex = r->lex;
    int oldself = r->self, oldscope = r->scope, oldsender = r->sender, status = r->status;
    r->pc = start;
    r->stop = end;
    r->base_depth = depth;
    r->self = self;
    r->scope = scope;
    r->sender = sender;
    r->param = method ? method->param : 0;
    db_value oldresult = r->result;
    r->result = (db_value){0};
    r->call_depth++;
    int result = DB_DONE;
    if (method && method->argc)
    {
        r->lex = DB_INS262(p, start).lex;
        for (unsigned k=0;k<method->argc;k++)
        {
            db_variable *v = declare_local(p, method->params[k]);
            if (!v)
            {
                result = DB_FAILED; p->runtime_line = DB_INS262(p, start).line;
                p->runtime_type = DB_BASE_EXCEPTION; copy(p->runtime_message,"Local variable limit reached");
                break;
            }
            bind_value248(v, &args[k]);
        }
    }
    if (result != DB_FAILED) result = execute(p);
    if (result == DB_DONE && out) *out = r->result;
    r->result=oldresult;
    prune_locals(p, DB_SCOPE_LIMIT);
    r->call_depth--;
    r->lex = oldlex;
    r->pc = pc;
    r->stop = stop;
    r->base_depth = base;
    r->depth = depth;
    r->self = oldself;
    r->scope = oldscope;
    r->sender = oldsender;
    r->param = oldparam;
    r->status = status;
    if (p->exited) return 0;
    if (result != DB_DONE)
    {
        raise_type(e, p->runtime_line, p->runtime_type, p->runtime_message);
        p->runtime_error = 0;
        p->runtime_line = 0;
        return 0;
    }
    return 1;
}
static int string_call(db_program *p,int object,const char *name,unsigned argc,const db_value *args,db_value *out,db_exception *e,unsigned line)
{
    if(!valid_object(p,object) || !is_a(p,p->objects[object].class_id,DB_BASE_STRING)) return -1;
    char *text=p->objects[object].text; unsigned n=length(text);
    db_value v={.kind=VAL_STRING};
    if(equal(name,"LENGTH")) { if(argc) return raise_at(e,line,"Length takes no parameter"); v.kind=VAL_INT; v.number=(int)n; }
    else if(equal(name,"TOSTRING")) { if(argc) return raise_at(e,line,"ToString takes no parameter"); copy(v.text,text); }
    else if(equal(name,"CLEAR")) { if(argc || out) return raise_at(e,line,"Clear is a parameterless procedure"); text[0]=0; return 1; }
    else if(equal(name,"APPEND")) {
        if(argc!=1 || args[0].kind!=VAL_STRING || out) return raise_at(e,line,"Append requires one string parameter");
        if(length(args[0].text)>=DB_TEXT_CAP-n) return raise_at(e,line,"String length limit reached");
        copy(text+n,args[0].text); return 1;
    }
    else if(equal(name,"UPPER") || equal(name,"LOWER")) {
        if(argc) return raise_at(e,line,"Case conversion takes no parameter");
        for(unsigned k=0;k<n;k++) { unsigned c=(unsigned char)text[k]; v.text[k]=(char)(equal(name,"UPPER")?upper(c):(c>='A'&&c<='Z'?c+32:c)); } v.text[n]=0;
    }
    else if(equal(name,"SUBSTRING")) {
        if(argc!=2 || args[0].kind!=VAL_INT || args[1].kind!=VAL_INT || args[0].number<1 || args[1].number<0) return raise_at(e,line,"SubString requires start >= 1 and length >= 0");
        unsigned at=(unsigned)args[0].number-1, count=(unsigned)args[1].number;
        if(at>n) at=n;
        if(count>n-at) count=n-at;
        for(unsigned k=0;k<count;k++) v.text[k]=text[at+k];
        v.text[count]=0;
    }
    else return -1;
    if(out) *out=v;
    return 1;
}
static int printer_call(db_program *p,int object,const char *name,unsigned argc,const db_value *args,db_value *out,db_exception *e,unsigned line)
{
    if(!valid_object(p,object)||!is_a(p,p->objects[object].class_id,DB_BASE_PRINTER))return -1;
#ifndef REDE_PRINT207
    (void)name;(void)argc;(void)args;(void)out;
    return raise_at(e,line,"Printer service unavailable in this build");
#else
    db_object *o=&p->objects[object];void *h=(void*)(uintptr_t)o->printer_handle;
    if(equal(name,"JOBID") && !argc && out){*out=(db_value){.kind=VAL_INT,.number=(int)o->printer_job};return 1;}
    if(out)return raise_at(e,line,"Printer method is a procedure");
    if(equal(name,"BEGINDOC") && !argc){
        REDE_DOC_INFO_1A d={"dBASE document",0,"TEXT"};
        if(h||!OpenPrinterA("SPOOL",&h,0))return raise_at(e,line,"Cannot open printer spool");
        unsigned id=StartDocPrinterA(h,1,(unsigned char*)&d);
        if(!id){ClosePrinter(h);return raise_at(e,line,"Cannot create print job on C:");}
        o->printer_handle=(unsigned)(uintptr_t)h;o->printer_job=id;return 1;
    }
    if((equal(name,"WRITE")||equal(name,"WRITELN"))&&argc==1&&h){char buf[DB_TEXT_CAP];unsigned n,w;if(!value_text(args,buf))return raise_at(e,line,"Numeric output too long");n=length(buf);
        if(!WritePrinter(h,buf,n,&w)||w!=n)return raise_at(e,line,"Print spool write failed");
        if(equal(name,"WRITELN")&&(!WritePrinter(h,"\r\n",2,&w)||w!=2))return raise_at(e,line,"Print spool write failed");return 1;}
    if(equal(name,"ENDDOC")&&!argc&&h){if(!EndDocPrinter(h))return raise_at(e,line,"Cannot publish print job");ClosePrinter(h);o->printer_handle=0;return 1;}
    if(equal(name,"ABORT")&&!argc&&h){ClosePrinter(h);o->printer_handle=o->printer_job=0;return 1;}
    return raise_at(e,line,"Invalid printer method, parameters or document state");
#endif
}
#ifdef REDE_PRINT207
static int printer_set(db_program *p,unsigned action){
    void *h=(void*)(uintptr_t)p->print_handle;
    if(action==1){REDE_DOC_INFO_1A d={"dBASE output",0,"TEXT"};if(h||!OpenPrinterA("SPOOL",&h,0))return 0;unsigned id=StartDocPrinterA(h,1,(unsigned char*)&d);if(!id){ClosePrinter(h);return 0;}p->print_handle=(unsigned)(uintptr_t)h;p->print_job=id;p->print_started=0;return 1;}
    if(!h)return 1;
    if(!EndDocPrinter(h))return 0;ClosePrinter(h);p->print_handle=p->print_started=0;return 1;
}
static int printer_output(db_program *p,const char *text,int newline){void *h=(void*)(uintptr_t)p->print_handle;unsigned n=length(text),w;
    if(newline&&p->print_started&&(!WritePrinter(h,"\r\n",2,&w)||w!=2))return 0;
    if(!WritePrinter(h,(void*)text,n,&w)||w!=n)return 0;p->print_started=1;return 1;}
#endif
static int invoke(db_program *p, unsigned name, int want_value, unsigned argc,
                  const db_value *args, db_value *out, db_exception *e, unsigned line)
{
    const char *path = DB_STR262(p, name), *method_name=path;
    if(equal(path,"BIGINTEGER")||equal(path,"BIGFLOAT")||equal(path,"BIGPOW")||equal(path,"BIGPRECISION")){
#ifdef REDE_GMP285
        return big_builtin285(p,path,want_value,argc,args,out,e,line);
#else
        return raise_at(e,line,"GMP support is not enabled in this build");
#endif
    }
    if (equal(path,"GetLastError") || equal(path,"GetExitCode")) {
        if(argc || !want_value) return raise_at(e,line,"Expected a parameterless function");
        *out=(db_value){.kind=VAL_INT,.number=(int)(equal(path,"GetLastError")?db_get_error218(p):p->last_child_exit)};
        return 1;
    }
    if(equal(path,"RunScript")) {
        if(argc!=1 || args[0].kind!=VAL_STRING || !want_value)return raise_at(e,line,"RunScript requires a filename and returns an exit code");
        unsigned code=0xffffffffu,error=50;
        int ok=p->script_runner&&p->script_runner(p,p->script_context,args[0].text,line,&code,&error);
        p->last_child_exit=ok?code:0xffffffffu;db_set_error218(p,ok?0:error);
        *out=(db_value){.kind=VAL_INT,.number=(int)p->last_child_exit};return 1;
    }
    if (equal(path,"SetLastError") || equal(path,"ExitProcess")) {
        if(want_value || argc!=1 || args[0].kind!=VAL_INT) return raise_at(e,line,"Expected one integer parameter");
        if(equal(path,"SetLastError")) {db_set_error218(p,(unsigned)args[0].number);return 1;}
        p->exit_code=(unsigned)args[0].number;p->exited=1;
        return 1;
    }

    unsigned module = db_module_at248(p, p->exec.pc ? p->exec.pc-1 : 0);
    int object=-1, index=-1;
    unsigned cut=0;
    for (unsigned k=0;path[k];k++) if(path[k]=='.') cut=k;
    if(cut)
    {
        char owner[DB_TEXT_CAP];
        for(unsigned k=0;k<cut;k++) owner[k]=path[k];
        owner[cut]=0; method_name=path+cut+1;
        object=object_path(p,owner);
        if(!valid_object(p,object)) return raise_at(e,line,"Object variable is not assigned");
        index=method_find(p,equal(owner,"$SUPER")?parent_type(p,p->exec.scope):p->objects[object].class_id,method_name,p->exec.scope,(int)argc);
    }
    else
    {
        if(valid_object(p,p->exec.self))
        {
            object=p->exec.self;
            index=method_find(p,p->objects[object].class_id,method_name,p->exec.scope,(int)argc);
        }
        if(index==-1)
        {
            object=-1;
            for(unsigned k=0;k<p->method_count;k++)
                if(DB_METHOD293(p,k).declaring==-1 && db_module_at248(p,DB_METHOD293(p,k).start)==module && equal(DB_STR262(p, DB_METHOD293(p,k).name),method_name) && DB_METHOD293(p,k).argc==argc) { index=(int)k; break; }
        }
    }
    if(index==-1 && object>=0) { int b=printer_call(p,object,method_name,argc,args,want_value?out:0,e,line); if(b>=0)return b; }
    if(index==-1 && object>=0) { int b=string_call(p,object,method_name,argc,args,want_value?out:0,e,line); if(b>=0) return b; }
    if(index==-1) {
        if(object>=0 && method_find(p,p->objects[object].class_id,method_name,p->exec.scope,-1)>=0) return raise_at(e,line,"Procedure or function parameter mismatch");
        if(object<0) for(unsigned k=0;k<p->method_count;k++) if(DB_METHOD293(p,k).declaring==-1 && db_module_at248(p,DB_METHOD293(p,k).start)==module && equal(DB_STR262(p, DB_METHOD293(p,k).name),method_name)) return raise_at(e,line,"Procedure or function parameter mismatch");
    }
    if(index<0) return raise_at(e,line,index==-2?"Method is not accessible":"Unknown procedure or function");
    db_method *m=&DB_METHOD293(p,index);
    if(argc!=m->argc) return raise_at(e,line,"Procedure or function parameter mismatch");
    if(want_value && !m->function) return raise_at(e,line,"Procedure has no return value");
    return run_range(p,object,m->declaring,-1,m,m->start,m->end,args,out,e);
}
/* RETURN unwinds active TRY frames through FINALLY before leaving the call. */
static void finish_transfer(db_program *p,unsigned target)
{
    db_runtime *r=&p->exec;
    while(r->depth>r->base_depth)
    {
        db_try_frame *f=&r->frames[r->depth-1];
        db_instruction *t=&DB_INS262(p, f->instruction);
        if(target>f->instruction && target<t->c) { r->pc=target; return; }
        if(f->phase==PH_FINALLY) { r->depth--; continue; }
        f->phase=PH_FINALLY; f->pending.line=0;
        f->transfer=1; f->target=target;
        r->pc=DB_INS262(p, f->instruction).b;
        return;
    }
    r->pc=target;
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
            db_instruction *i = &DB_INS262(p, at);
            if (i->op == OP_METHOD)
            {
                at = i->a - 1;
                continue;
            }
            if (i->op != OP_DECLARE)
                continue;
            db_member *m=member_create(p,object,i->a,(int)i->c);
            if (!m)
            {
                p->exec.scope = oldscope;
                return raise_at(e, i->line, "Member limit reached");
            }
            if(i->d) { db_instruction *a=&DB_INS262(p, i->d-1); m->reader=a->a; m->writer=a->b; }
        }
        p->exec.scope = oldscope;
        if (!run_range(p, object, c, -1, 0, cls->start, cls->end, 0, 0, e))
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
        if(p->exited) {
            while (leave_do248(p,0)) {}
            for(unsigned k=0;k<p->object_count;k++) p->objects[k].open=0;
            if(!r->call_depth) {db_cancel(p); r->status=DB_DONE;}
            return DB_DONE;
        }
        /* Completing a section can immediately complete its enclosing section. */
        if (r->depth > r->base_depth)
        {
            db_try_frame *f = &r->frames[r->depth - 1];
            db_instruction *t = &DB_INS262(p, f->instruction);
            if (f->phase == PH_TRY && r->pc == t->a)
            {
                f->phase = PH_FINALLY;
                r->pc = t->b;
                continue;
            }
            if (f->phase == PH_CATCH && r->pc == DB_INS262(p, f->handler).b)
            {
                f->pending.line = 0;
                f->phase = PH_FINALLY;
                r->pc = t->b;
                continue;
            }
            if (f->phase == PH_FINALLY && r->pc == t->c)
            {
                e = f->pending;
                unsigned transfer=f->transfer, target=f->target;
                r->depth--;
                if (e.line && !propagate(p, &e))
                    return DB_FAILED;
                if (transfer && !e.line) finish_transfer(p,target);
                continue;
            }
        }
        if (r->pc > r->stop || r->stop > p->code_count)
        {
            raise_at(&e, 1, "Invalid instruction range");
            propagate(p, &e);
            return DB_FAILED;
        }
        if (r->pc == r->stop)
        {
            if (leave_do248(p,0)) continue;
            prune_locals(p, DB_SCOPE_LIMIT);
            r->status = DB_DONE;
            return DB_DONE;
        }
#ifdef REDE_DBASEW262
        /* Unsigned wrap merely starts another polling interval. The exit
           path unwinds nested calls and DO without throwing a catchable error. */
        if (!(r->steps++ & 511u) && db_break263())
        {
            p->exited = 1;
            continue;
        }
#else
        /* The separate text-mode interpreter retains its original guard. */
        if (++r->steps > DB_STEP_LIMIT)
        {
            raise_at(&e, DB_INS262(p, r->pc).line, "Execution step limit reached");
            r->depth = r->base_depth;
            while (leave_do248(p,&e)) r->depth=r->base_depth;
            propagate(p,&e); return DB_FAILED;
        }
#endif
        unsigned at = r->pc++;
        db_instruction *i = &DB_INS262(p, at);
        prune_locals(p, i->lex);
#ifdef REDE_GMP285
        big_collect285(p);
#endif
        switch (i->op)
        {
        case OP_CLASS:
        case OP_PROC:
        case OP_METHOD:
            r->pc = i->a;
            continue;
        case OP_LOCAL:
            if (i->b) continue; /* parameter already installed, or event Sender */
            if (!declare_local(p, i->a)) { raise_at(&e, i->line, "Local variable limit reached"); break; }
            continue;
        case OP_IF:
        {
            db_value v;
            if (!eval(p, r->pc, i->b, &v, &e)) break;
#ifdef REDE_GMP285
            if(big_kind285(v.kind)){r->pc=big_truth285(&v)?i->b:i->a;continue;}
#endif
            if (v.kind != VAL_INT) { raise_type(&e, i->line, DB_TYPE_ERROR, "IF requires numeric condition"); break; }
            r->pc = v.number ? i->b : i->a;
            continue;
        }
        case OP_JUMP:
            r->pc = i->a;
            continue;
        case OP_RETURN:
            if (r->pc != i->b && !eval(p,r->pc,i->b,&r->result,&e)) break;
            finish_transfer(p,r->stop); continue;
        case OP_BREAK:
            if(r->depth==r->base_depth || (i->a>r->frames[r->depth-1].instruction && i->a<DB_INS262(p, r->frames[r->depth-1].instruction).c)) { r->pc=i->a; continue; }
            finish_transfer(p,i->a); continue;
        case OP_DO:
        {
            db_value *args=r->eval_stack+r->eval_base;
            if (!eval_many(p,r->pc,i->c,args,i->d,&e)) break;
            r->pc=i->c;
            if (enter_do248(p,at,args,&e)) continue;
            break;
        }
        case OP_PROC_CALL:
        {
            db_value *args=r->eval_stack+r->eval_base;
            if (!eval_many(p,r->pc,i->c,args,i->d,&e)) break;
            r->pc=i->c;
            if (invoke(p,i->a,0,i->d,args,0,&e,i->line)) continue;
            break;
        }
        case OP_NEW:
        {
            int cls = i->b > NEW275 && i->b < NEW275 + TYPES275 ?
                      class275((int)i->b - NEW275) : (int)i->b - DB_CLASS_BIAS;
            int button = db_button_class(p, cls);
            int string=is_a(p,cls,DB_BASE_STRING);
            int printer=is_a(p,cls,DB_BASE_PRINTER);
            if(printer && i->c) {raise_at(&e,i->line,"PRINTER takes no constructor arguments");break;}
            db_value *args=r->eval_stack+r->eval_base;
            if(!eval_many(p,r->pc,i->d,args,i->c,&e)) break;
            r->pc=i->d;
            int owner=-1;
            if(!string && i->c) {
                if(args[0].kind==VAL_OBJECT) owner=args[0].number;
                if(!valid_object(p,owner)) { raise_at(&e,i->line,"Invalid component owner"); break; }
            }
            if(button && (owner<0 || !form_class(p,p->objects[owner].class_id))) {
                raise_at(&e,i->line,"PUSHBUTTON requires a FORM owner"); break;
            }
            db_value label={.kind=VAL_STRING};
            int has_label=string?i->c==1:i->c==2;
            if(has_label) {
                label=args[string?0:1];
                if(label.kind!=VAL_STRING) { raise_type(&e,i->line,DB_TYPE_ERROR,"Constructor argument must be a string"); break; }
            }
            const char *path = DB_STR262(p, i->a);
            int member = qualified(path);
            db_variable *v = member ? 0 : var(p, i->a, 1);
            if (!member && !v)
            {
                raise_at(&e, i->line, var_error(p, i->a));
                break;
            }
            if (v && v->object >= 0)
            {
                raise_at(&e, i->line, "Object variable already assigned");
                break;
            }
            int j = alloc_object(p, cls, owner);
            if (j < 0)
            {
                raise_at(&e, i->line, "Object limit reached");
                break;
            }
            if (v) { v->kind = VAL_NONE; v->object = j; }
            if (has_label) copy(p->objects[j].text, label.text);
            else if(string) p->objects[j].text[0]=0;
            if (!init_object(p, j, &e))
            {
                release_object(p, j);
                break;
            }
            if (!valid_object(p, j))
            {
                raise_at(&e, i->line, "Object freed during initialization");
                break;
            }
            if (member)
            {
                db_value value = {.kind = VAL_OBJECT, .number = j};
                if (!store_member(p, i->a, &value, &e, i->line))
                {
                    release_object(p, j);
                    break;
                }
            }
            continue;
        }
        case OP_BIND:
        {
            char name[DB_NAME_CAP];
            int button = split_member(p, DB_STR262(p, i->a), name);
            int parent = button < 0 ? -1 : p->objects[button].owner;
#ifdef REDE_DBASEW262
            if (button >= 0 && form_class(p, p->objects[button].class_id))
                parent = button;
            int global = valid_object(p,parent) && p->objects[parent].class_id == DB_BASE_FORM &&
                         r->self < 0 && r->scope < 0;
#else
            int global = 0;
#endif
            if (button < 0 || !valid_object(p,parent) || !equal(name, "ONCLICK") ||
                (!global && parent != r->self) ||
                (parent != button && !db_button_class(p, p->objects[button].class_id)))
            {
                raise_at(&e, i->line, "OnClick requires a form or an owned control");
                break;
            }
            int method = -1;
            if (global)
            {
                for (unsigned j = 0; j < p->method_count; ++j)
                {
                    db_method *m = &DB_METHOD293(p,j);
                    if (m->declaring < 0 && m->argc <= 1 &&
                        equal(DB_STR262(p,m->name), DB_STR262(p,i->b)))
                    {
                        method = (int)j;
                        break;
                    }
                }
            }
            else
            {
                int cls = p->objects[parent].class_id;
                method = method_find(p, cls, DB_STR262(p,i->b), r->scope,1);
                if (method == -1) method = method_find(p, cls, DB_STR262(p,i->b), r->scope,0);
            }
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
            if (!i->d && r->pc != i->b)
            {
                db_value v;
                if (!eval(p, r->pc, i->b, &v, &e))
                    break;
                m=member_local(p,r->self,r->scope,i->a);
                if (!m) {raise_at(&e,i->line,"Member removed during initialization");break;}
                assign_member(m, &v);
            }
            r->pc = i->b;
            continue;
        }
        case OP_CALL:
        {
            const char *b = DB_STR262(p, i->b);
            const char *path = DB_STR262(p, i->a);
            int object = object_path(p, path);
            char root[DB_NAME_CAP];
            if (object < 0 && part(&path, root) &&
                !local_var(p, root) && !global_var(p, root) &&
                local_declared(p, root, r->lex, 0))
            {
                raise_at(&e, i->line, "LOCAL variable is outside its scope or not declared yet");
                break;
            }
            db_value *args=r->eval_stack+r->eval_base;
            unsigned has = i->d;
            if (!eval_many(p, r->pc, i->c, args, has, &e)) break;
            r->pc = i->c;
            if (has && (equal(b, "FREE") || equal(b, "OPEN") || equal(b, "READMODAL")))
            { raise_at(&e, i->line, "Method takes no parameter"); break; }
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
                if (modal && r->call_depth != p->do_depth)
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
            int cls=equal(DB_STR262(p, i->a),"$SUPER")?parent_type(p,r->scope):o->class_id;
            int method = method_find(p, cls, b, r->scope,(int)has);
            if(method==-1) { int builtin=printer_call(p,object,b,has,args,0,&e,i->line); if(builtin>0) continue; if(!builtin) break; }
            if(method==-1) { int builtin=string_call(p,object,b,has,args,0,&e,i->line); if(builtin>0) continue; if(!builtin) break; }
            if(method==-1 && method_find(p,cls,b,r->scope,-1)>=0) { raise_at(&e,i->line,"Method parameter mismatch"); break; }
            if (method >= 0)
            {
                db_method *m = &DB_METHOD293(p,method);
                if (has != m->argc)
                {
                    raise_at(&e, i->line, "Method parameter mismatch");
                    break;
                }
                if (run_range(p, object, m->declaring, -1, m, m->start, m->end, args, 0, &e))
                    continue;
                break;
            }
            raise_at(&e, i->line,
                     method == -2 ? "Method is not accessible" : "Unknown object method");
            break;
        }
        case OP_PRINTER:
#ifdef REDE_PRINT207
            if(printer_set(p,i->a))continue;
            raise_at(&e,i->line,"Cannot open or finish local print spool");break;
#else
            raise_at(&e,i->line,"Printer service unavailable in this build");break;
#endif
        case OP_PRINT:
        case OP_PRINT_MORE:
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
                if (!local_var(p, DB_STR262(p, i->a)) &&
                    !local_declared(p, DB_STR262(p, i->a), r->lex, 1) && valid_object(p, r->self))
                {
                    int denied;
                    db_member *m = member_find(p, r->self, DB_STR262(p, i->a), &denied);
                    if (m)
                    {
                        if(write_member(p,m,&value,&e,i->line)) continue;
                        break;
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
                    raise_at(&e, i->line, var_error(p, i->a));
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
#ifdef REDE_GMP285
                else if(big_kind285(value.kind))v->big=value.big;
#endif
                else if (value.kind == VAL_INT)
                    v->number = value.number;
                else
                    copy(v->text, value.text);
                continue;
            }
#ifdef REDE_GMP285
            if(big_kind285(value.kind)&&(i->op==OP_PRINT||i->op==OP_PRINT_MORE)){
#ifdef REDE_PRINT207
                if(p->print_handle){char *s=big_text285(&value);int ok=s&&printer_output(p,s,i->op==OP_PRINT);gmp285_free(s);if(ok)continue;raise_at(&e,i->line,"Print spool write failed");break;}
#endif
                if(big_log285(p,&value,i->op==OP_PRINT_MORE,&e,i->line))continue;
                break;
            }
#endif
            if(value.kind==VAL_OBJECT && valid_object(p,value.number) && is_a(p,p->objects[value.number].class_id,DB_BASE_STRING)) copy(text,p->objects[value.number].text);
            else if(!value_text(&value,text)){raise_at(&e,i->line,"Numeric output too long");break;}
            if (i->op == OP_THROW)
            {
                raise_type(&e, i->line, i->a ? (int)i->d - DB_CLASS_BIAS : DB_BASE_EXCEPTION, text);
                break;
            }
#ifdef REDE_PRINT207
            if(p->print_handle){if(printer_output(p,text,i->op==OP_PRINT))continue;raise_at(&e,i->line,"Print spool write failed");break;}
#endif
            if (i->op==OP_PRINT_MORE && p->output_count) {
                char *dest=p->output[p->output_count-1]; unsigned n=length(dest);
                if(length(text)>=DB_TEXT_CAP-n) { raise_at(&e,i->line,"Output text limit reached"); break; }
                copy(dest+n,text); continue;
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
            f->handler = 0; f->transfer=0; f->target=0;
            f->pending.line = 0;
            f->pending.message[0] = 0;
            continue;
        }
        default:
            raise_at(&e, i->line, "Invalid interpreter instruction");
            break;
        }
#ifdef REDE_DBASEW262
        /* A DO may have been interrupted while loading or compiling. */
        if (i->op == OP_DO && !p->exited && db_break263()) p->exited = 1;
#endif
        if(p->exited) continue;
        if (!propagate(p, &e))
            return DB_FAILED;
    }
}
void db_cancel(db_program *p)
{
#ifdef REDE_GMP285
    big_clear285(p);
#endif
#ifdef REDE_PRINT207
    if(p->print_handle)ClosePrinter((void*)(uintptr_t)p->print_handle);
    p->print_handle=p->print_started=0;
    for(unsigned k=0;k<p->object_count;k++)if(p->objects[k].printer_handle){ClosePrinter((void*)(uintptr_t)p->objects[k].printer_handle);p->objects[k].printer_handle=0;}
#endif
    db_runtime *r = &p->exec;
    r->status = DB_FAILED;
    r->modal_object = r->self = r->scope = r->sender = -1;
    r->pc = r->depth = r->var_count = r->generation = r->param = r->call_depth = r->base_depth = 0;
    r->local_count = r->lex = r->steps = r->eval_base = 0;
    r->result = (db_value){0};
    p->do_depth = 0;
    r->stop = p->modules[0].end;
}
int db_execute(db_program *p)
{
    db_cancel(p);
    p->exited=0; p->exit_code=0; p->last_child_exit=0xffffffffu; db_set_error218(p,0);
    p->object_count = p->member_count = p->output_count = p->runtime_line = 0;
    p->runtime_error = 0;
    p->runtime_type = DB_BASE_EXCEPTION;
    p->runtime_message[0] = 0;
    if (p->error)
        return DB_FAILED;
    unsigned at = p->entry267;
    while (at < p->exec.stop && (DB_INS262(p, at).op == OP_CLASS ||
                                DB_INS262(p, at).op == OP_PROC))
        at = DB_INS262(p, at).a;
    p->exec.pc = at;
    if (at == p->exec.stop)
    { /* Legacy declaration-only preview. */
        db_exception e;
#ifdef REDE_DBASEW262
        if (!room_objects293(p,p->count)) {
            p->runtime_error="Not enough memory for form objects";
            return DB_FAILED;
        }
#endif
        p->object_count = p->count;
        for (unsigned i = 0; i < p->count; i++)
        {
            p->objects[i] = (db_object){.class_id = (int)i,
                                        .active = 1,
                                        .open = p->classes[i].form,
                                        .generation = ++p->exec.generation,
                                        .owner = -1,
                                        .handler = -1};
            default_geometry272(p, &p->objects[i], i, 0);
            copy(p->objects[i].text, p->classes[i].name);
        }
        for (unsigned i = 0; i < p->count; i++)
            if (p->classes[i].form && !init_object(p, (int)i, &e))
            {
                if(p->exited) return execute(p);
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
    p->exec.steps = 0;
    return execute(p);
}
int db_click(db_program *p, int button)
{
    if (!valid_object(p, button))
        return 0;
    db_object *o = &p->objects[button];
    int owner = form_class(p,o->class_id) ? button : o->owner;
    if ((owner != button && !db_button_class(p,o->class_id)) ||
        !valid_object(p,owner) || !p->objects[owner].open)
        return 0;
    int kind = kind275(o->class_id);
    if (kind == CHECK275)
        o->state275 = !o->state275;
    if (kind == RADIO275)
        for (unsigned j = 0; j < p->object_count; j++)
            if (p->objects[j].owner == owner && kind275(p->objects[j].class_id) == RADIO275)
                p->objects[j].state275 = (int)j == button;
    if (o->handler < 0)
        return kind != 0;
    db_method *m = &DB_METHOD293(p,o->handler);
    db_exception e;
    db_value sender_value = {.kind=VAL_OBJECT, .number=button};
    p->exec.steps = 0;
    if (m->argc > 1) raise_at(&e,DB_INS262(p, m->start).line,"Event method accepts at most one parameter");
    else if (run_range(p, owner, m->declaring, button, m, m->start, m->end, &sender_value, 0, &e))
    {
        if (p->exec.status == DB_WAIT_MODAL && p->exec.modal_object == owner &&
            !p->objects[owner].open)
            db_resume_modal(p, owner);
        return 1;
    } /* An event failure is delivered to the suspended ReadModal TRY, if any. */
    if(p->exited) {execute(p); return 1;}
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

#ifdef REDE_BC267
#include "bytecode267.inc"
#endif
