#include "editor158.h"
/* Slots 4..12. Never perform disk I/O during painting. */
static editor158 editors[9];
static char incoming[ED158_CAP * 2];
static char outgoing[ED158_CAP * 2];
static void strcopy(char *d, const char *s, u32 cap)
{
    u32 i = 0;
    while (i + 1 < cap && s[i])
    {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
static u32 length(const char *s)
{
    u32 n = 0;
    while (s[n])
        n++;
    return n;
}
static int same(const char *a, const char *b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}
static void clear(void *p, u32 n)
{
    u8 *b = p;
    while (n--)
        *b++ = 0;
}
static void status(editor158 *e, const char *s)
{
    strcopy(e->status, s, sizeof e->status);
}
/* FAT paths use bounded 8.3 components. No relative traversal or device names. */
static int shortpath(const char *in, char *out)
{
    u32 at = 0;
    if (!*in)
    {
        *out = 0;
        return 1;
    }
    while (*in)
    {
        u32 n = 0, x = 0;
        int ext = 0;
        if (at + 12 > 128)
            return 0;
        for (u32 k = 0; k < 11; k++)
            out[at + k] = ' ';
        while (*in && *in != '/')
        {
            char c = *in++;
            if (c == '.' && !ext && n)
            {
                ext = 1;
                continue;
            }
            if (c >= 'a' && c <= 'z')
                c -= 32;
            if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'))
                return 0;
            if (ext)
            {
                if (x == 3)
                    return 0;
                out[at + 8 + x++] = c;
            }
            else
            {
                if (n == 8)
                    return 0;
                out[at + n++] = c;
            }
        }
        if (!n || (ext && !x))
            return 0;
        at += 11;
        if (*in)
        {
            in++;
            if (!*in)
                return 0;
            out[at++] = '/';
        }
    }
    out[at] = 0;
    return 1;
}
static void pretty(char *out, const char *raw)
{
    u32 n = 0;
    for (u32 i = 0; i < 8 && raw[i] != ' '; i++)
        out[n++] = raw[i];
    if (raw[8] != ' ')
    {
        out[n++] = '.';
        for (u32 i = 8; i < 11 && raw[i] != ' '; i++)
            out[n++] = raw[i];
    }
    out[n] = 0;
}
static int join(char *out, const char *dir, const char *name)
{
    u32 n = length(dir), m = length(name);
    if (!m || n + m + 2 > 128)
        return 0;
    strcopy(out, dir, 128);
    if (n)
        out[n++] = '/';
    strcopy(out + n, name, 128 - n);
    return 1;
}
static void list(editor158 *e, fat32 *fs)
{
    char path[128], raw[12];
    u8 attr;
    u32 cursor = 0, d = 0, f = 0;
    e->nd = e->nf = 0;
    clear(e->dirs, sizeof e->dirs);
    clear(e->files, sizeof e->files);
    if (!fs || !shortpath(e->dir, path))
    {
        status(e, "Drive C: unavailable");
        return;
    }
    int r;
    while ((r = fat_enum(fs, path, &cursor, raw, &attr)) > 0)
    {
        if (attr & 16)
        {
            if (d++ >= e->dp && e->nd < ED158_ROWS)
                pretty(e->dirs[e->nd++], raw);
        }
        else
        {
            if (f++ >= e->fp && e->nf < ED158_ROWS)
                pretty(e->files[e->nf++], raw);
        }
        if (e->nd == ED158_ROWS && e->nf == ED158_ROWS)
            break;
    }
    if (r < 0)
        status(e, "Directory read failed");
}
static void dialog(editor158 *e, fat32 *fs, u32 mode)
{
    e->mode = mode;
    e->dp = e->fp = 0;
    e->dir[0] = e->name[0] = 0;
    if (e->path[0])
    {
        u32 n = length(e->path);
        while (n && e->path[n - 1] != '/')
            n--;
        if (n)
        {
            strcopy(e->dir, e->path, n);
            strcopy(e->name, e->path + n, sizeof e->name);
        }
        else
            strcopy(e->name, e->path, sizeof e->name);
    }
    status(e, mode == 1 ? "Select a file or type a name" : "Enter a file name");
    list(e, fs);
}
static void after(editor158 *e, fat32 *fs)
{
    u32 p = e->pending;
    e->pending = 0;
    e->mode = 0;
    if (p == 1)
    {
        e->len = e->cursor = e->dirty = 0;
        e->data[0] = e->path[0] = 0;
        status(e, "New document");
    }
    else if (p == 2)
        dialog(e, fs, 1);
    else if (p == 5)
        e->closed = 1;
}
static int writable(fat32 *fs, const char *path)
{
    char dir[128], name[12];
    u32 n = length(path), at = n - 11, cursor = 0;
    u8 attr;
    for (u32 i = 0; i < at; i++)
        dir[i] = path[i];
    dir[at ? at - 1 : 0] = 0;
    int r;
    while ((r = fat_enum(fs, dir, &cursor, name, &attr)) > 0)
    {
        if (same(name, path + at))
            return !(attr & 23);
    }
    return r == 0;
}
static int save(editor158 *e, fat32 *fs, const char *path)
{
    char raw[128];
    fatfile file;
    u32 got = 0;
    if (!fs || !fs->write || !shortpath(path, raw) || !raw[0] || same(raw, "HIVEA   DAT") ||
        same(raw, "HIVEB   DAT") || same(raw, "PAGEFILESYS") || same(raw, "WIN32      /HIVESA  R32") || same(raw, "WIN32      /HIVESB  R32") || !writable(fs, raw))
        goto fail;
    if (fat_open(fs, raw, &file) && fat_create(fs, raw, &file))
        goto fail;
    u32 bytes = 0;
    for (u32 i = 0; i < e->len; i++)
    {
        if (e->data[i] == '\n')
            outgoing[bytes++] = '\r';
        outgoing[bytes++] = e->data[i];
    }
    if (fat_write_extend(&file, outgoing, bytes, &got) || got != bytes ||
        fat_truncate(&file, bytes))
        goto fail;
    strcopy(e->path, path, sizeof e->path);
    e->dirty = 0;
    status(e, "Saved");
    after(e, fs);
    return 1;
fail:
    status(e, "WARNING: Save failed; document retained");
    return 0;
}
static int load(editor158 *e, fat32 *fs, const char *path)
{
    char raw[128];
    fatfile file;
    u32 got = 0;
    if (!fs || !shortpath(path, raw) || !raw[0] || fat_open(fs, raw, &file) ||
        file.size >= sizeof incoming || fat_read(&file, incoming, file.size, &got) ||
        got != file.size)
        goto fail;
    u32 n = 0;
    for (u32 i = 0; i < got; i++)
    {
        if (!incoming[i])
            goto fail;
        if (incoming[i] == '\r' && i + 1 < got && incoming[i + 1] == '\n')
            continue;
        if (n + 1 >= ED158_CAP)
            goto fail;
        outgoing[n++] = incoming[i];
    }
    for (u32 i = 0; i < n; i++)
        e->data[i] = outgoing[i];
    e->data[n] = 0;
    e->len = n;
    e->cursor = 0;
    e->dirty = 0;
    strcopy(e->path, path, sizeof e->path);
    e->mode = e->pending = 0;
    status(e, "File loaded");
    return 1;
fail:
    status(e, "WARNING: Open failed or file too large");
    return 0;
}
static void request(editor158 *e, fat32 *fs, u32 cmd)
{
    if (e->mode)
        return;
    switch (cmd)
    {
    case 1:
    case 2:
    case 5:
        e->pending = cmd;
        if (e->dirty)
        {
            e->mode = 3;
            status(e, "Save changes? Yes / No / Cancel");
        }
        else
            after(e, fs);
        break;
    case 3:
        if (!e->dirty && e->path[0])
        {
            status(e, "Unchanged - save skipped");
            break;
        }
        if (e->path[0])
            save(e, fs, e->path);
        else
            dialog(e, fs, 2);
        break;
    case 4:
        dialog(e, fs, 2);
        break;
    default:
        break;
    }
}
static void click(editor158 *e, fat32 *fs, u32 id)
{
    if (e->mode == 4)
    {
        if (id == 1)
        {
            char path[128];
            if (join(path, e->dir, e->name) && !save(e, fs, path))
                e->mode = 2;
        }
        else if (id == 2)
        {
            e->mode = 2;
            status(e, "Choose another file name");
        }
        else if (id == 3)
        {
            e->mode = e->pending = 0;
            status(e, "Canceled");
        }
        return;
    }
    if (e->mode == 3)
    {
        if (id == 1)
        {
            if (e->path[0])
            {
                if (!save(e, fs, e->path))
                    e->mode = 3;
            }
            else
                dialog(e, fs, 2);
        }
        else if (id == 2)
            after(e, fs);
        else if (id == 3)
        {
            e->mode = e->pending = 0;
            status(e, "Canceled");
        }
        return;
    }
    if (e->mode != 1 && e->mode != 2)
        return;
    if (id == 3)
    {
        e->mode = e->pending = 0;
        status(e, "Canceled");
        return;
    }
    if (id == 1)
    {
        char path[128];
        if (!join(path, e->dir, e->name))
        {
            status(e, "Enter a valid file name");
            return;
        }
        if (e->mode == 1)
            load(e, fs, path);
        else
        {
            char raw[128];
            fatfile file;
            if (fs && shortpath(path, raw) && !fat_open(fs, raw, &file))
            {
                e->mode = 4;
                status(e, "Overwrite existing file?");
            }
            else
                save(e, fs, path);
        }
        return;
    }
    if (id == 4)
    {
        u32 n = length(e->dir);
        while (n && e->dir[n - 1] != '/')
            n--;
        e->dir[n ? n - 1 : 0] = 0;
        e->dp = e->fp = 0;
        list(e, fs);
        return;
    }
    if (id >= 10 && id < 10 + e->nd)
    {
        char path[128];
        if (join(path, e->dir, e->dirs[id - 10]))
        {
            strcopy(e->dir, path, sizeof e->dir);
            e->name[0] = 0;
            e->dp = e->fp = 0;
            list(e, fs);
        }
        return;
    }
    if (id >= 20 && id < 20 + e->nf)
    {
        strcopy(e->name, e->files[id - 20], sizeof e->name);
        return;
    }
    if (id == 30 && e->dp >= ED158_ROWS)
        e->dp -= ED158_ROWS;
    else if (id == 31 && e->nd == ED158_ROWS)
        e->dp += ED158_ROWS;
    else if (id == 32 && e->fp >= ED158_ROWS)
        e->fp -= ED158_ROWS;
    else if (id == 33 && e->nf == ED158_ROWS)
        e->fp += ED158_ROWS;
    else
        return;
    list(e, fs);
}
static void key(editor158 *e, fat32 *fs, u32 ch, u32 scan)
{
    if (e->mode)
    {
        if (ch == 27)
        {
            click(e, fs, 3);
            return;
        }
        if (e->mode == 3 || e->mode == 4)
        {
            if (ch == 'y' || ch == 'Y')
                click(e, fs, 1);
            else if (ch == 'n' || ch == 'N')
                click(e, fs, 2);
            return;
        }
        if (ch == 13)
        {
            click(e, fs, 1);
            return;
        }
        u32 n = length(e->name);
        if (ch == 8 && n)
            e->name[n - 1] = 0;
        else if (ch >= 32 && ch <= 126 && n + 1 < sizeof e->name)
        {
            e->name[n] = (char)ch;
            e->name[n + 1] = 0;
        }
        return;
    }
    if (ch == 15)
    {
        request(e, fs, 2);
        return;
    }
    if (ch == 19)
    {
        request(e, fs, 3);
        return;
    }
    if (ch == 14)
    {
        request(e, fs, 1);
        return;
    }
    if (!ch)
    {
        if (scan == 0x4b && e->cursor)
            e->cursor--;
        else if (scan == 0x4d && e->cursor < e->len)
            e->cursor++;
        else if (scan == 0x48 || scan == 0x50)
        {
            u32 start = e->cursor, end = e->cursor;
            while (start && e->data[start - 1] != '\n')
                start--;
            u32 col = e->cursor - start;
            while (end < e->len && e->data[end] != '\n')
                end++;
            if (scan == 0x48 && start)
            {
                end = start - 1;
                start = end;
                while (start && e->data[start - 1] != '\n')
                    start--;
                e->cursor = start + (col < end - start ? col : end - start);
            }
            else if (scan == 0x50 && end < e->len)
            {
                start = end + 1;
                end = start;
                while (end < e->len && e->data[end] != '\n')
                    end++;
                e->cursor = start + (col < end - start ? col : end - start);
            }
        }
        else if (scan == 0x47)
        {
            while (e->cursor && e->data[e->cursor - 1] != '\n')
                e->cursor--;
        }
        else if (scan == 0x4f)
        {
            while (e->cursor < e->len && e->data[e->cursor] != '\n')
                e->cursor++;
        }
        else if (scan == 0x53 && e->cursor < e->len)
        {
            for (u32 i = e->cursor; i < e->len; i++)
                e->data[i] = e->data[i + 1];
            e->len--;
            e->dirty = 1;
            status(e, "Modified");
        }
        return;
    }
    if (ch == 8)
    {
        if (!e->cursor)
            return;
        e->cursor--;
        for (u32 i = e->cursor; i < e->len; i++)
            e->data[i] = e->data[i + 1];
        e->len--;
        e->dirty = 1;
        status(e, "Modified");
        return;
    }
    if (ch == 13)
        ch = 10;
    if (ch != 10 && ch != 9 && (ch < 32 || ch > 255))
        return;
    if (e->len + 1 >= ED158_CAP)
    {
        status(e, "Document buffer full (4095 bytes)");
        return;
    }
    for (u32 i = e->len + 1; i > e->cursor; i--)
        e->data[i] = e->data[i - 1];
    e->data[e->cursor++] = (char)ch;
    e->len++;
    e->dirty = 1;
    status(e, "Modified");
}
/* Word-independent fixed-cell wrap. Keep the insertion cursor visible. */
static void layout(editor158 *e, u32 cols, u32 rows)
{
    if (!cols || !rows)
        return;
    u32 row = 0, col = 0;
    for (u32 i = 0; i < e->cursor; i++)
    {
        if (e->data[i] == '\n')
        {
            row++;
            col = 0;
        }
        else if (++col == cols)
        {
            row++;
            col = 0;
        }
    }
    u32 first = row >= rows ? row - rows + 1 : 0, at = 0, r = 0, c = 0;
    while (at < e->len && r < first)
    {
        if (e->data[at++] == '\n')
        {
            r++;
            c = 0;
        }
        else if (++c == cols)
        {
            r++;
            c = 0;
        }
    }
    e->view = at;
    e->row = row - first;
    e->col = col;
}
editor158 *editor158_dispatch(fat32 *fs, u32 op, u32 slot, u32 a, u32 b)
{
    if (slot < 4 || slot > 12)
        return 0;
    editor158 *e = &editors[slot - 4];
    switch (op)
    {
    case 0:
        clear(e, sizeof *e);
        status(e, "New document");
        break;
    case 2:
        key(e, fs, a, b);
        break;
    case 3:
        request(e, fs, a);
        break;
    case 4:
        click(e, fs, a);
        break;
    case 5:
        layout(e, a, b);
        break;
    default:
        break;
    }
    return e;
}
