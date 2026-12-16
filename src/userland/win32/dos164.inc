/* Private GUI CMD state. FAT and ISO requests go through KERNEL32 only.
 * A directory or TYPE job publishes at most one logical row per idle slice. */
static unsigned dos_drive164, dos_cols164 = 47, dos_rows164 = 12;
static char dos_cd164[CON_PATH] = "D:/";
static struct
{
    unsigned kind, drive, offset, count, pos, used, eof;
    char path[256], pattern[CON_LINE];
    rede_dirent54 entries[REDE54_LIST];
    unsigned char block[512];
} dos_job164;
static void dos_reset164(void)
{
    dos_drive164 = 'C';
    cp(dos_cd164, sizeof dos_cd164, "D:/");
    dos_cols164 = 47;
    dos_rows164 = 12;
    zero160(&dos_job164, sizeof dos_job164);
}
static char *gui_prompt164(con_state *s, char *b)
{
    (void)s;
    cp(b, CON_PATH, dos_cd164);
    unsigned n = len(b);
    for (unsigned i = 2; i < n; i++)
        if (b[i] == '/')
            b[i] = '\\';
    b[n++] = '>';
    b[n] = 0;
    return b + n;
}
static int cdpath164(const char *arg, char *out)
{
    if ((arg[0] == 'D' || arg[0] == 'd') && arg[1] == ':')
        arg += 2;
    cp(out, 256, dos_cd164);
    unsigned n = len(out);
    if (separator(*arg))
    {
        n = 3;
        out[n] = 0;
        while (separator(*arg))
            arg++;
    }
    while (*arg)
    {
        const char *p = arg;
        while (*arg && !separator(*arg))
            arg++;
        unsigned k = (unsigned)(arg - p);
        while (separator(*arg))
            arg++;
        if (k == 1 && p[0] == '.')
            continue;
        if (k == 2 && p[0] == '.' && p[1] == '.')
        {
            while (n > 3 && out[n - 1] != '/')
                n--;
            if (n > 3)
                n--;
            out[n] = 0;
            continue;
        }
        if (n + (n > 3) + k >= CON_PATH)
            return 0;
        if (n > 3)
            out[n++] = '/';
        for (unsigned i = 0; i < k; i++)
            out[n++] = p[i];
        out[n] = 0;
    }
    return 1;
}
#include "../../common/dbarg268.h"
static int gui_dbrun268(con_state *s, const char *arg)
{
    char input[CON_LINE], path[256] = "C:/";
    if (!db_argument268(arg, input, sizeof input))
    {
        line(s, "Usage: DBRUN file.pro | DBRUN file.wfo");
        return 0;
    }
    if ((input[1] == ':' ? (unsigned)upper(input[0]) : dos_drive164) == 'D')
    {
        if (!cdpath164(input, path))
            goto bad;
    }
    else
    {
        char packed[CON_PATH], *dest = path + 3;
        if (resolve(s, input, packed))
            goto bad;
        for (const char *p = packed; *p; p += 12)
        {
            dest = shortname(dest, p);
            if (!p[11])
                break;
            *dest++ = '/';
        }
    }
    /* Mode 2 transfers one NUL-terminated command in panel.status. */
    if (len(path) + 6 >= sizeof(((panel159_wire *)0)->status))
        goto bad;
    copystr(s->draft, "DBRUN ");
    copystr(s->draft + 6, path);
    return 5;
bad:
    line(s, "DBRUN: invalid or too long path.");
    return 0;
}
static int cdreq164(rede_cd56 *r, unsigned op, const char *p)
{
    zero160(r, sizeof *r);
    r->version = REDE54_ABI;
    r->op = op;
    cp(r->path, 256, p);
    return op == R56_STAT ? !RedeCdStat(r) : op == R56_NEXT ? !RedeCdNext(r) : 0;
}
static void dos_stop164(con_state *s)
{
    dos_job164.kind = 0;
    s->job.phase = 0;
}
/* DIR accepts a single filename mask in the final path component. Resolve
 * only its parent, never send a wildcard to the FAT/ISO path lookup. */
static int wildcard165(const char *p)
{
    for (; *p; p++)
        if (*p == '*' || *p == '?')
            return 1;
    return 0;
}
static int split_mask165(const char *arg, char *parent, char *mask)
{
    unsigned n = len(arg);
    if (n >= CON_LINE)
        return 0;
    cp(parent, CON_LINE, arg);
    cp(mask, CON_LINE, "*");
    if (!wildcard165(arg))
        return 1;
    const char *last = arg;
    if (arg[0] && arg[1] == ':')
        last += 2;
    for (const char *p = last; *p; p++)
        if (separator(*p))
            last = p + 1;
    if (!*last || !wildcard165(last))
        return 0;
    parent[last - arg] = 0;
    if (wildcard165(parent))
        return 0;
    cp(mask, CON_LINE, last);
    return 1;
}
/* Iterative matching, ASCII case-insensitive, bounded by the filename and
 * mask lengths. A question mark matches one non-dot byte. A final .* also
 * accepts a missing extension, including the DOS idiom *.*. */
static int match_mask165(const char *p, const char *n)
{
    const char *star = 0, *retry = 0;
    while (*n)
    {
        if (*p == '*')
        {
            star = ++p;
            retry = n;
            continue;
        }
        if ((*p == '?' && *n != '.') || (*p && *p != '?' && upper(*p) == upper(*n)))
        {
            p++;
            n++;
            continue;
        }
        if (!star)
            return 0;
        p = star;
        n = ++retry;
    }
    while (*p == '*')
        p++;
    return !*p || (p[0] == '.' && p[1] == '*' && !p[2]);
}
static int gui_command164(con_state *s, fat32 *f, const char *c, const char *arg)
{
    if (eq(c, "C:") || eq(c, "D:"))
    {
        if (upper(*c) == 'D')
        {
            rede_cd56 r;
            if (!cdreq164(&r, R56_STAT, dos_cd164) || !(r.attr & 16))
            {
                line(s, "D: drive not available");
                return 1;
            }
        }
        dos_drive164 = (unsigned)upper(*c);
        return 1;
    }
    unsigned cd_cmd = eq(c, "CD"), dir_cmd = eq(c, "DIR"), type_cmd = eq(c, "TYPE");
    if (!cd_cmd && !dir_cmd && !type_cmd)
        return 0;
    unsigned drive = dos_drive164;
    if (arg[0] && arg[1] == ':')
    {
        drive = (unsigned)upper(arg[0]);
        if (drive != 'C' && drive != 'D')
        {
            line(s, "Invalid drive");
            return 1;
        }
    }
    if (cd_cmd && !*arg)
    {
        char b[CON_PATH + 4];
        char *p = prompt(s, b);
        p[-1] = 0;
        line(s, b);
        return 1;
    }
    if (type_cmd && !*arg)
    {
        line(s, "Usage: TYPE filename");
        return 1;
    }
    char parent[CON_LINE], mask[CON_LINE];
    if (dir_cmd)
    {
        if (!split_mask165(arg, parent, mask))
        {
            line(s, "Wildcards allowed only in final DIR component");
            return 1;
        }
        arg = parent;
    }
    else if (wildcard165(arg))
    {
        line(s, "Wildcards supported only by DIR");
        return 1;
    }
    char path[256];
    if (drive == 'D')
    {
        if (!cdpath164(arg, path))
        {
            line(s, "Invalid D: path");
            return 1;
        }
        rede_cd56 r;
        if (!cdreq164(&r, R56_STAT, path) || ((r.attr & 16) != 0) == (type_cmd != 0))
        {
            line(s, type_cmd ? "File not found" : "Directory not found");
            return 1;
        }
        if (cd_cmd)
        {
            cp(dos_cd164, sizeof dos_cd164, path);
            return 1;
        }
    }
    else
    {
        u32 capacity;
        if (!f || shell_mount54(f, &capacity))
        {
            static const char *const errors[] = {
                "Filesystem service failed", "ATA IDENTIFY failed (IDE primary slave)",
                "Boot sector read failed", "Unknown volume signature", "Unsupported partition offset",
                "Volume capacity mismatch", "Invalid FAT32 geometry", "FAT mirror mismatch",
                "FAT metadata read failed", "Invalid root cluster", "Invalid FAT allocation entry",
                "Format confirmation pending", "Invalid root directory chain", "Blank boot sector"};
            unsigned reason = shell_mount_error115();
            line(s, "C: not mounted");
            line(s, reason < sizeof errors / sizeof errors[0] ? errors[reason] : errors[0]);
            line(s, "Run DISKINFO C: for read-only diagnostics.");
            return 1;
        }
        if (resolve(s, arg, path))
        {
            line(s, "Invalid C: path (8.3 names)");
            return 1;
        }
        if (cd_cmd)
        {
            cd(s, f, arg);
            return 1;
        }
        if (type_cmd)
        {
            fatfile file;
            if (fat_open(f, path, &file))
            {
                line(s, "File not found");
                return 1;
            }
        }
    }
    zero160(&dos_job164, sizeof dos_job164);
    dos_job164.kind = dir_cmd ? 1 : 2;
    dos_job164.drive = drive;
    cp(dos_job164.path, 256, path);
    if (dir_cmd)
        cp(dos_job164.pattern, CON_LINE, mask);
    s->job.phase = 1;
    return 1;
}
static void dos_dirline164(con_state *s, const char *name, unsigned attr, unsigned size)
{
    char b[CON_LINE];
    cp(b, sizeof b - 18, name);
    unsigned n = len(b);
    while (n < 16)
        b[n++] = ' ';
    b[n++] = ' ';
    b[n] = 0;
    if (attr & 16)
        cp(b + n, sizeof b - n, "<DIR>");
    else
        dec(b + n, size);
    line(s, b);
    dos_job164.count++;
}
static void dos_step164(con_state *s)
{
    if (dos_job164.kind == 1)
    {
        if (dos_job164.drive == 'D')
        {
            rede_cd56 r = {0};
            r.version = REDE54_ABI;
            r.op = R56_NEXT;
            r.offset = dos_job164.offset;
            cp(r.path, 256, dos_job164.path);
            if (RedeCdNext(&r))
            {
                line(s, "Directory read error");
                dos_stop164(s);
                return;
            }
            if (r.result)
            {
                if (r.offset <= dos_job164.offset)
                {
                    line(s, "Invalid directory cursor");
                    dos_stop164(s);
                    return;
                }
                dos_job164.offset = r.offset;
                r.name[255] = 0;
                if (match_mask165(dos_job164.pattern, r.name))
                    dos_dirline164(s, r.name, r.attr, r.size);
                return;
            }
        }
        else
        {
            if (dos_job164.pos == dos_job164.used && !dos_job164.eof)
            {
                rede_request54 r = {0};
                r.version = REDE54_ABI;
                r.op = R54_LIST;
                r.offset = dos_job164.offset;
                r.length = REDE54_LIST;
                r.buffer = (u32)(uintptr_t)dos_job164.entries;
                cp(r.path, 256, dos_job164.path);
                if (RedeFsCall(&r) || r.result > REDE54_LIST)
                {
                    line(s, "Directory read error");
                    dos_stop164(s);
                    return;
                }
                dos_job164.pos = 0;
                dos_job164.used = r.result;
                dos_job164.offset += r.result;
                dos_job164.eof = r.result < REDE54_LIST;
            }
            if (dos_job164.pos < dos_job164.used)
            {
                rede_dirent54 *e = &dos_job164.entries[dos_job164.pos++];
                char name[16];
                shortname(name, e->name);
                if (match_mask165(dos_job164.pattern, name))
                    dos_dirline164(s, name, e->attr, e->size);
                return;
            }
        }
        char b[32];
        dec(b, dos_job164.count);
        add(b, sizeof b, " entries");
        line(s, b);
        dos_stop164(s);
        return;
    }
    if (dos_job164.kind == 2)
    {
        char b[CON_LINE];
        unsigned n = 0, work = 0;
        while (n < CON_LINE - 1 && work++ < 512)
        {
            if (dos_job164.pos == dos_job164.used)
            {
                if (dos_job164.eof)
                {
                    if (n)
                        push(s, b, n);
                    dos_stop164(s);
                    return;
                }
                unsigned got;
                if (dos_job164.drive == 'D')
                {
                    rede_cd56 r = {0};
                    r.version = REDE54_ABI;
                    r.op = R56_READ;
                    r.offset = dos_job164.offset;
                    r.length = sizeof dos_job164.block;
                    r.buffer = (u32)(uintptr_t)dos_job164.block;
                    cp(r.path, 256, dos_job164.path);
                    if (RedeCdRead(&r) || r.result > sizeof dos_job164.block)
                        goto read_error;
                    got = r.result;
                }
                else
                {
                    rede_request54 r = {0};
                    r.version = REDE54_ABI;
                    r.op = R54_READ;
                    r.offset = dos_job164.offset;
                    r.length = sizeof dos_job164.block;
                    r.buffer = (u32)(uintptr_t)dos_job164.block;
                    cp(r.path, 256, dos_job164.path);
                    if (RedeReadFile(&r) || r.result > sizeof dos_job164.block)
                        goto read_error;
                    got = r.result;
                }
                dos_job164.pos = 0;
                dos_job164.used = got;
                dos_job164.offset += got;
                dos_job164.eof = got < sizeof dos_job164.block;
                if (!got)
                {
                    if (n)
                        push(s, b, n);
                    dos_stop164(s);
                    return;
                }
            }
            unsigned ch = dos_job164.block[dos_job164.pos++];
            if (ch == 13)
                continue;
            if (ch == 10)
            {
                push(s, b, n);
                return;
            }
            b[n++] = ch == 9 ? ' ' : printable(ch) ? (char)ch : '.';
        }
        if (n)
            push(s, b, n);
        return;
    read_error:
        line(s, "File read error");
        dos_stop164(s);
    }
}
