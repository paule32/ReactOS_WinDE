#ifndef REDE_LAUNCH160_H
#define REDE_LAUNCH160_H
/* Area selectors shared by the launch catalog and DOS32 path lookup. */
enum { LAUNCH_ANY, LAUNCH_WIN32, LAUNCH_DBASE, LAUNCH_DBASE_GUI, LAUNCH_DBASE_TUI };
static int launch_eq160(const char *a, const char *b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}
static int launch_name160(const char *name, char file[16], unsigned *area)
{
    char path[64];
    unsigned n = 0;
    *area = 0;
    if (!name)
        return 0;
    while (name[n] && n < sizeof path - 1)
    {
        char c = name[n];
        if (c >= 'a' && c <= 'z')
            c -= 32;
        if (c == '\\')
            c = '/';
        path[n++] = c;
    }
    if (name[n] || !n)
        return 0;
    path[n] = 0;
    const char *p = path;
    if (p[0] == 'D' && p[1] == ':')
        p += 2;
    if (*p == '/')
        p++;
    const char *q = p;
    while (*q && *q != '/')
        q++;
    if (*q)
    {
        if (q - p == 5 && p[0] == 'D' && p[1] == 'B' && p[2] == 'A' && p[3] == 'S' && p[4] == 'E')
        {
            *area = LAUNCH_DBASE;
            p = q + 1;
            if (path + n - p >= 4 && p[3] == '/')
            {
                if (p[0] == 'G' && p[1] == 'U' && p[2] == 'I')
                    *area = LAUNCH_DBASE_GUI;
                else if (p[0] == 'T' && p[1] == 'U' && p[2] == 'I')
                    *area = LAUNCH_DBASE_TUI;
                if (*area != LAUNCH_DBASE)
                    p += 4;
            }
        }
        else if (q - p == 5 && p[0] == 'W' && p[1] == 'I' && p[2] == 'N' && p[3] == '3' &&
                 p[4] == '2' && (unsigned)(path + n - q) >= 6 && q[1] == 'A' && q[2] == 'P' &&
                 q[3] == 'P' && q[4] == 'S' && q[5] == '/')
        {
            *area = LAUNCH_WIN32;
            p = q + 6;
        }
        else
            return 0;
    }
    unsigned i = 0, base = 0, ext = 0, dot = 0;
    while (*p)
    {
        char c = *p++;
        if (c == '.' && !dot)
        {
            dot = 1;
            file[i++] = c;
            continue;
        }
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return 0;
        if (dot)
        {
            if (++ext > 3)
                return 0;
        }
        else if (++base > 8)
            return 0;
        file[i++] = c;
    }
    if (!base)
        return 0;
    if (!dot)
    {
        file[i++] = '.';
        file[i++] = 'E';
        file[i++] = 'X';
        file[i++] = 'E';
    }
    file[i] = 0;
    return launch_eq160(file + base, ".EXE");
}
/* Read-only C: diagnostics use the existing packed FAT32 namespace. */
static int launch_fat_path160(const char *name, char packed[256])
{
    if (!name || (name[0] != 'C' && name[0] != 'c') || name[1] != ':' ||
        (name[2] != '/' && name[2] != '\\'))
        return 0;
    const char *p = name + 3;
    unsigned used = 0;
    while (*p)
    {
        if (used > 240)
            return 0;
        char part[11];
        for (unsigned i = 0; i < 11; i++)
            part[i] = ' ';
        unsigned base = 0, ext = 0, dot = 0;
        while (*p && *p != '/' && *p != '\\')
        {
            char c = *p++;
            if (c >= 'a' && c <= 'z')
                c -= 32;
            if (c == '.' && !dot)
            {
                dot = 1;
                continue;
            }
            if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' ||
                  c == '~' || c == '$'))
                return 0;
            if (dot)
            {
                if (ext >= 3)
                    return 0;
                part[8 + ext++] = c;
            }
            else
            {
                if (base >= 8)
                    return 0;
                part[base++] = c;
            }
        }
        if (!base)
            return 0;
        if (!*p)
        {
            if (!dot)
            {
                part[8] = 'E';
                part[9] = 'X';
                part[10] = 'E';
            }
            if (part[8] != 'E' || part[9] != 'X' || part[10] != 'E')
                return 0;
        }
        if (used)
            packed[used++] = '/';
        for (unsigned i = 0; i < 11; i++)
            packed[used++] = part[i];
        if (*p)
        {
            p++;
            if (!*p)
                return 0;
        }
    }
    packed[used] = 0;
    return used != 0;
}
/* Bounded PE32 subsystem probe. No executable mapping or entry call. */
static unsigned launch_u16_160(const unsigned char *p)
{
    return (unsigned)p[0] | (unsigned)p[1] << 8;
}
static unsigned launch_u32_160(const unsigned char *p)
{
    return launch_u16_160(p) | launch_u16_160(p + 2) << 16;
}
static unsigned launch_pe160(const unsigned char *dos, const unsigned char *pe)
{
    if (dos[0] != 'M' || dos[1] != 'Z' || pe[0] != 'P' || pe[1] != 'E' || pe[2] || pe[3] ||
        launch_u16_160(pe + 4) != 0x14c || launch_u16_160(pe + 20) < 70 ||
        !(launch_u16_160(pe + 22) & 2) || launch_u16_160(pe + 22) & 0x2000 ||
        launch_u16_160(pe + 24) != 0x10b)
        return 0;
    return launch_u16_160(pe + 92);
}
#endif
