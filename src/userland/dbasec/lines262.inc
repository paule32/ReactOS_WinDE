/* Each run maps consecutive lexer lines to consecutive physical lines.
   A million consecutive statements need just one record. */
static int record_line262(pp218 *p)
{
    unsigned next = ++p->lines;
    if (p->run_count)
    {
        pp_run262 last = p->runs[p->run_count - 1];
        if (p->where.file == last.pos.file &&
            p->where.line - last.pos.line == next - last.first)
            return 1;
    }
    if (p->run_count == p->run_capacity)
    {
        unsigned capacity = p->run_capacity ? 2 * p->run_capacity : 128;
        if (capacity > 0x7fffffffu / sizeof(pp_run262))
            return pp266_fail(p, "Line index exceeds address space");
        pp_run262 *runs = allocate262(capacity * sizeof *runs);
        if (!runs) return pp266_fail(p, "Not enough memory for source locations");
        for (unsigned i = 0; i < p->run_count; ++i) runs[i] = p->runs[i];
        release262(p->runs);
        p->runs = runs;
        p->run_capacity = capacity;
    }
    p->runs[p->run_count++] = (pp_run262){next, p->where};
    return 1;
}
pp218_pos pp218_location(const pp218 *p, unsigned line)
{
    if (!line || line > p->lines || !p->run_count) return p->where;
    unsigned low = 0, high = p->run_count;
    while (low + 1 < high)
    {
        unsigned mid = low + (high - low) / 2;
        if (p->runs[mid].first <= line) low = mid;
        else high = mid;
    }
    pp_run262 run = p->runs[low];
    return (pp218_pos){run.pos.file, run.pos.line + (line - run.first)};
}
void pp_dispose262(pp218 *p)
{
    pp218_abort(p);
    release262(p->runs);
    p->runs = 0;
    p->run_count = p->run_capacity = 0;
}
/* Skip blank lines and whole-line comments without copying them. Preserve
   backslash continuation, NUL diagnostics and the physical __LINE__ count. */
static int skip_plain262(pp218 *p, pp218_frame *v)
{
    const unsigned char *s = v->src;
    unsigned n = v->size, at = v->at;
    while (at < n && pp266_sp(s[at])) ++at;
    /* A large block that occupies whole lines needs no line buffer. */
    if (!v->block && at + 1 < n && s[at] == '/' && s[at+1] == '*')
    {
        unsigned end = at + 2, row = v->physical;
        while (end + 1 < n && !(s[end] == '*' && s[end+1] == '/'))
        {
            if (!(end & 65535u) && db_break263()) return -1;
            if (!s[end])
            {
                p->where = (pp218_pos){v->file, row};
                pp266_fail(p, "NUL in source");
                return -1;
            }
            if (s[end] == '\n' || (s[end] == '\r' && s[end+1] != '\n')) ++row;
            ++end;
        }
        if (end + 1 >= n)
        {
            p->where = (pp218_pos){v->file, v->physical};
            pp266_fail(p, "Unterminated block comment");
            return -1;
        }
        end += 2;
        while (end < n && pp266_sp(s[end])) ++end;
        if (end == n || s[end] == '\r' || s[end] == '\n')
        {
            v->physical = row;
            at = end;
        }
    }
    if (at < n && s[at] != '\r' && s[at] != '\n')
    {
        if (v->block || at+1 >= n || s[at] != s[at+1] ||
            (s[at] != '/' && s[at] != '&' && s[at] != '*'))
        {
            v->at = at;
            return 0;
        }
        for (;;)
        {
            unsigned char tail = 0;
            while (at < n && s[at] != '\r' && s[at] != '\n')
            {
                if (!(at & 65535u) && db_break263()) return -1;
                if (!s[at])
                {
                    p->where = (pp218_pos){v->file,v->physical};
                    pp266_fail(p, "NUL in source");
                    return -1;
                }
                if (!pp266_sp(s[at])) tail = s[at];
                ++at;
            }
            if (at == n || tail != '\\') break;
            if (s[at++] == '\r' && at < n && s[at] == '\n') ++at;
            ++v->physical;
        }
    }
    if (at < n)
    {
        if (s[at++] == '\r' && at < n && s[at] == '\n') ++at;
        ++v->physical;
    }
    v->at = at;
    return 1;
}
