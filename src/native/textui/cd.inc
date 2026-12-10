/* D: is a separate, read-only UTF-8 CD namespace. The VGA UI is CP1252/CP437;
 * retain the UTF-8 path internally, convert only when displaying it. */
static int cd_active56;
static char cd_cwd56[DOS_LINE] = "D:/";
static int cd_prefix56(const char *p)
{
    if (*p == '"')
        p++;
    return (p[0] == 'D' || p[0] == 'd') && p[1] == ':';
}
static int c_prefix56(const char *p)
{
    if (*p == '"')
        p++;
    return (p[0] == 'C' || p[0] == 'c') && p[1] == ':';
}
static void cd_copy56(char *d, const char *s)
{
    while ((*d++ = *s++) != 0)
    {
    }
}
static const char *cd_char56(const char *p, int *ch)
{
    unsigned c = (u8)*p++;
    if (c < 128)
    {
        *ch = (int)c;
        return p;
    }
    unsigned n = (c & 0xe0) == 0xc0 ? 1 : (c & 0xf0) == 0xe0 ? 2 : (c & 0xf8) == 0xf0 ? 3 : 0;
    unsigned u = c & (n == 1 ? 31 : n == 2 ? 15 : 7);
    if (!n)
    {
        *ch = '?';
        return p;
    }
    for (unsigned i = 0; i < n; i++)
    {
        unsigned b = (u8)*p;
        if ((b & 0xc0) != 0x80)
        {
            *ch = '?';
            return p;
        }
        p++;
        u = (u << 6) | (b & 63);
    }
    *ch = u <= 255 ? (int)u : '?';
    return p;
}
static void cd_display56(char *d, const char *p)
{
    while (*p)
    {
        int c;
        p = cd_char56(p, &c);
        *d++ = (char)(c == '/' ? '\\' : printable((u8)c) ? c : '?');
    }
    *d = 0;
}
static int cd_path56(const char *input, char *out, char *mask)
{
    int end = length(input), i = 0, n = 0;
    if (mask)
        mask[0] = 0;
    if (end && input[0] == '"')
    {
        if (end < 2 || input[end - 1] != '"')
            return 0;
        i++;
        end--;
    }
    if (i + 1 < end && input[i + 1] == ':')
    {
        if (dos_upper((u8)input[i]) != 'D')
            return 0;
        i += 2;
    }
    if (i < end && (input[i] == '/' || input[i] == '\\'))
    {
        cd_copy56(out, "D:/");
        n = 3;
    }
    else
    {
        cd_copy56(out, cd_cwd56);
        n = length(out);
    }
    while (i < end)
    {
        while (i < end && (input[i] == '/' || input[i] == '\\'))
            i++;
        if (i == end)
            break;
        char part[256];
        int k = 0, wild = 0;
        while (i < end && input[i] != '/' && input[i] != '\\')
        {
            unsigned c = (u8)input[i++];
            if (c == '"' || c == ':' || c < 32)
                return 0;
            if (c == '*' || c == '?')
                wild = 1;
            if (c < 128)
            {
                if (k >= 255)
                    return 0;
                part[k++] = (char)c;
            }
            else
            {
                if (k >= 254 || !printable(c))
                    return 0;
                part[k++] = (char)(0xc0 | (c >> 6));
                part[k++] = (char)(0x80 | (c & 63));
            }
        }
        part[k] = 0;
        if (wild)
        {
            if (!mask || i != end)
                return 0;
            cd_copy56(mask, part);
            return 1;
        }
        if (dos_eq(part, "."))
            continue;
        if (dos_eq(part, ".."))
        {
            while (n > 3 && out[n - 1] != '/')
                n--;
            if (n > 3)
                n--;
            out[n] = 0;
            continue;
        }
        if (!k || n + k + (n > 3) >= 256)
            return 0;
        if (n > 3)
            out[n++] = '/';
        for (int j = 0; j < k; j++)
            out[n++] = part[j];
        out[n] = 0;
    }
    return 1;
}
static int cd_request56(rede_cd56 *r, const char *path)
{
    int n = length(path);
    if (n >= 256)
        return 0;
    *r = (rede_cd56){0};
    cd_copy56(r->path, path);
    return 1;
}
/* Case-insensitive ASCII, exact non-ASCII UTF-8; '?' advances one code point. */
static const char *cd_step56(const char *s)
{
    if (*s)
        s++;
    while (((u8)*s & 0xc0) == 0x80)
        s++;
    return s;
}
static int cd_glob56(const char *p, const char *n)
{
    if (dos_eq(p, "*.*"))
        return 1;
    const char *star = 0, *retry = 0;
    while (*n)
    {
        if (*p == '?')
        {
            p++;
            n = cd_step56(n);
            continue;
        }
        if (*p == '*')
        {
            star = ++p;
            retry = n;
            continue;
        }
        const char *a = p, *b = n;
        while (*a && *b && dos_upper((u8)*a) == dos_upper((u8)*b))
        {
            a++;
            b++;
            if (((u8)*b & 0xc0) != 0x80)
                break;
        }
        if (b == cd_step56(n) && a == cd_step56(p) && a != p)
        {
            p = a;
            n = b;
            continue;
        }
        if (!star)
            return 0;
        p = star;
        n = retry = cd_step56(retry);
    }
    while (*p == '*')
        p++;
    return !*p;
}
static int cd_command56(const char *cmd, const char *arg, int show_hidden)
{
    if (dos_eq(cmd, "C:") && !*arg)
    {
        cd_active56 = 0;
        return 1;
    }
    if (dos_eq(cmd, "D:") && !*arg)
    {
        rede_cd56 r;
        if (!cd_request56(&r, cd_cwd56) || RedeCdStat(&r))
        {
            dos_line("D: CD-ROM unavailable.");
            return 1;
        }
        cd_active56 = 1;
        return 1;
    }
    int dir = dos_eq(cmd, "DIR"), cd = dos_eq(cmd, "CD") || dos_eq(cmd, "CHDIR"),
        type = dos_eq(cmd, "TYPE"), attr = dos_eq(cmd, "ATTRIB");
    int mut = dos_eq(cmd, "MKDIR") || dos_eq(cmd, "RMDIR") || dos_eq(cmd, "DEL");
    if (!(dir || cd || type || attr || mut) || c_prefix56(arg) ||
        (!cd_active56 && !cd_prefix56(arg)))
        return 0;
    if (mut || (attr && (*arg == '+' || *arg == '-')))
    {
        dos_line("D: CD-ROM is read-only.");
        return 1;
    }
    char path[DOS_LINE], mask[DOS_LINE];
    rede_cd56 r;
    if (!cd_path56(arg, path, dir ? mask : 0) || !cd_request56(&r, path) || RedeCdStat(&r))
    {
        dos_line("D: file or directory not found.");
        return 1;
    }
    if (cd)
    {
        if (!(r.attr & 16))
        {
            dos_line("Not a directory.");
            return 1;
        }
        cd_copy56(cd_cwd56, path);
        cd_active56 = 1;
        if (!*arg)
        {
            char display[DOS_LINE];
            cd_display56(display, path);
            dos_line(display);
        }
        return 1;
    }
    if (type)
    {
        if (r.attr & 16)
        {
            dos_line("Not a file.");
            return 1;
        }
        u8 data[512];
        u32 end = r.size;
        if (end > 65536)
            end = 65536;
        r.offset = 0;
        r.buffer = (u32)(uintptr_t)data;
        while (r.offset < end)
        {
            r.length = end - r.offset;
            if (r.length > sizeof data)
                r.length = sizeof data;
            if (RedeCdRead(&r) || !r.result || r.result > r.length)
            {
                dos_line("CD-ROM read error.");
                return 1;
            }
            for (u32 i = 0; i < r.result; i++)
                dos_put(data[i]);
            r.offset += r.result;
        }
        dos_nl();
        if (r.size > end)
            dos_line("TYPE output limited to 64 KiB.");
        return 1;
    }
    if (!(r.attr & 16))
    {
        if (attr)
        {
            dos_attr_print((u8)r.attr);
            char display[DOS_LINE];
            cd_display56(display, path);
            dos_line(display);
            return 1;
        }
        dos_line("Not a directory.");
        return 1;
    }
    r.offset = 0;
    u32 count = 0;
    uint64_t used = 0;
    for (;;)
    {
        if (RedeCdNext(&r))
        {
            dos_line("CD-ROM directory read error.");
            return 1;
        }
        if (!r.result)
            break;
        if (dir && ((!show_hidden && (r.attr & 2)) || (*mask && !cd_glob56(mask, r.name))))
            continue;
        if (attr && (r.attr & 16))
            continue;
        char display[DOS_LINE];
        cd_display56(display, r.name);
        dos_attr_print((u8)r.attr);
        dos_print(display);
        if (dir)
        {
            dos_put(' ');
            if (r.attr & 16)
                dos_print("<DIR>");
            else
            {
                dos_bytes(r.size);
                used += r.size;
            }
        }
        dos_nl();
        count++;
    }
    if (!count)
        dos_line("No matching entries.");
    if (dir)
    {
        dos_print("Directory used: ");
        dos_bytes(used);
        dos_nl();
        dos_line("Disk free: 0 Bytes (read-only CD-ROM)");
    }
    return 1;
}
