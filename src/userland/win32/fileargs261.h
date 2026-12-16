/* CMD owns each drive's working directory. Send up to two bounded,
   NUL-separated paths to the console PE. C: carries packed 8.3 components,
   D: carries the absolute ISO name. No ambiguous truncation or expansion. */
static int fileArguments261(panel159_wire *w, unsigned program, const char *args)
{
    char *packet = (char *)w->lines;
    unsigned used = 0, count = 0;
    zero160(packet, APP70_IN);
    while (*args)
    {
        while (*args == ' ')
            args++;
        if (!*args)
            break;
        if (++count > 2)
            return 0;
        char word[CON_LINE], path[256];
        unsigned n = 0;
        int quoted = *args == '"';
        if (quoted)
            args++;
        while (*args && *args != (quoted ? '"' : ' '))
        {
            if (n + 1 >= sizeof word || *args == '"' || *args == '*' || *args == '?')
                return 0;
            word[n++] = *args++;
        }
        if (quoted && (*args++ != '"' || (*args && *args != ' ')))
            return 0;
        word[n] = 0;
        if (!n)
            return 0;
        int drive = word[1] == ':' ? upper(word[0]) : (int)dos_drive164;
        const char *part = word + (word[1] == ':' ? 2 : 0);
        const char *leaf = part;
        for (const char *p = part; *p; p++)
            if (separator(*p))
                leaf = p + 1;
        if (count == 1 && (!*leaf || eq(leaf, ".") || eq(leaf, "..")) &&
            !(program <= FIRST_FILE261 + 1 && *part))
            return 0;
        if (drive == 'D')
        {
            if (!cdpath164(word, path))
                return 0;
        }
        else
        {
            if (drive != 'C' || resolve(&state, word, path + 2))
                return 0;
            path[0] = 'C';
            path[1] = ':';
        }
        if (count == 2 && drive == 'C' && (!*leaf || eq(leaf, ".") || eq(leaf, "..")))
            path[0] = 'F'; /* explicit target folder, never create a file here */
        unsigned size = len(path) + 1;
        if (size >= APP70_IN - used)
            return 0;
        cp(packet + used, size, path);
        used += size;
    }
    return 1;
}
