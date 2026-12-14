/* Precedence, high to low: arithmetic, comparison, NOT, AND, XOR, OR.
   Logical values use the same integer convention as IF and WHILE. */
static int logical248(parser *q, unsigned depth, int level)
{
    if (level == TK_NOT)
    {
        if (q->t.kind != TK_NOT)
            return expr_relation(q, depth);
        if (depth >= DB_EXPR_LIMIT)
            return fail(q, q->t.line, "Expression nesting limit reached");
        unsigned line = q->t.line;
        step(q);
        return logical248(q, depth + 1, level) && emit(q, OP_NOT, line);
    }
    if (!logical248(q, depth, level - 1))
        return 0;
    while (q->t.kind == level)
    {
        unsigned line = q->t.line;
        step(q);
        if (!logical248(q, depth, level - 1) || !emit(q, OP_NOT + level - TK_NOT, line))
            return 0;
    }
    return 1;
}
static int expr_compare(parser *q, unsigned depth)
{
    return logical248(q, depth, TK_OR);
}
/* Consume a literal file specification, not a member access or an expression. */
static int do_statement248(parser *q)
{
    token file = q->t;
    lexer *l = &q->l;
    while (peek(l, 0) == ' ' || peek(l, 0) == '\t')
        advance(l);
    if (peek(l, 0) == '"' || peek(l, 0) == '\'')
    {
        file = next(l);
        if (file.kind != STRING)
            return fail(q, file.line, "Expected quoted DO filename");
    }
    else
    {
        unsigned n = 0;
        for (;;)
        {
            unsigned c = peek(l, 0);
            if (!alnum(c) && c != '-' && c != '.' && c != '/' && c != '\\' && c != ':')
                break;
            if (n + 1 == DB_TEXT_CAP)
                return fail(q, file.line, "DO filename too long");
            file.name[n++] = (char)c;
            advance(l);
        }
        file.name[n] = 0;
    }
    unsigned n = length(file.name), leaf = 0;
    for (unsigned k = 0; k < n; k++)
        if (file.name[k] == '/' || file.name[k] == '\\')
            leaf = k + 1;
    if (n == leaf || file.name[leaf] == '.')
        return fail(q, file.line, "Expected DO program filename");
    if (!qualified(file.name + leaf))
    {
        if (n + 5 > DB_TEXT_CAP)
            return fail(q, file.line, "DO filename too long");
        copy(file.name + n, ".prg");
    }
    else if (n - leaf < 5 || !equal(file.name + n - 4, ".prg"))
        return fail(q, file.line, "DO requires a .PRG file");
    db_instruction *i = emit(q, OP_DO, file.line);
    if (!i || !save(q, file, &i->a))
        return 0;
    step(q);
    if (q->t.line == file.line && keyword(q->t, "WITH"))
    {
        do
        {
            step(q);
            if (i->d == DB_PARAM_LIMIT)
                return fail(q, file.line, "Parameter limit reached");
            if (!expr_compare(q, 0))
                return 0;
            ++i->d;
        } while (q->t.kind == ',');
    }
    i->c = q->p->code_count;
    return 1;
}
