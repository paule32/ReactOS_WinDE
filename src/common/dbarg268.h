#ifndef REDE_DBARG268_H
#define REDE_DBARG268_H
/* Shared DOS command syntax. Paths are resolved by the owning console. */
static inline unsigned db_kind268(const char *path)
{
    unsigned n = 0;
    while (path[n])
        n++;
    if (n < 5 || path[n-4] != '.' || path[n-5] == '/' || path[n-5] == '\\' || path[n-5] == ':')
        return 0;
    const char *s = path + n - 3;
    if ((s[2] | 32) != 'o')
        return 0;
    if ((s[0] | 32) == 'p' && (s[1] | 32) == 'r')
        return 1;
    return (s[0] | 32) == 'w' && (s[1] | 32) == 'f' ? 2 : 0;
}
static inline int db_argument268(const char *arg, char *out, unsigned capacity)
{
    unsigned n = 0;
    while (*arg == ' ')
        arg++;
    int quoted = *arg == '"';
    if (quoted)
        arg++;
    while (*arg && *arg != '"' && (quoted || *arg != ' '))
    {
        if ((unsigned char)*arg < 32 || *arg == '*' || *arg == '?' || n + 1 >= capacity)
            return 0;
        out[n++] = *arg++;
    }
    if (quoted)
    {
        if (*arg != '"')
            return 0;
        arg++;
    }
    while (*arg == ' ')
        arg++;
    if (*arg || !n)
        return 0;
    out[n] = 0;
    return db_kind268(out) != 0;
}
#endif
