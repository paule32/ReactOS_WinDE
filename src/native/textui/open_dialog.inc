/* File dialog and bounded, paged classic DBF browser. */
#define OF_MAX 256
static struct
{
    int open, save, confirm, cfocus, focus, x, y, drag, dx, dy, button, sel[2], top[2], left[2],
        scroll, count[2];
    char path[DOS_LINE], input[DOS_LINE], names[2][OF_MAX][13];
    const char *msg;
} of;
static struct
{
    u16 created, modified;
    u32 size;
} of_meta130[OF_MAX];
static int of_ctx130, of_ctxx130, of_ctxy130;
static char of_target130[DOS_LINE], of_target_name130[13];
#ifndef REDE_GUI_EXTERNAL
static struct
{
    int open, fields, head, rec, row, col, top, left, pos, dirty, readonly, x, y, w, h, drag, dx,
        dy;
    u32 count;
    fatfile file;
    char path[DOS_LINE];
    const char *msg;
    struct
    {
        char name[12];
        u16 off;
        u8 width, type, dec;
    } f[128];
    u8 data[4000], scratch[4000];
} db;
#endif
#ifdef REDE_SHELL54
static int of_cd, of_selected;
#ifndef REDE_GUI_EXTERNAL
static int db_cd;
#endif
static int of_usb69;
static u32 of_list_generation69;
static fat32 of_usbfs69;
static char of_otherpath69[DOS_LINE];
static char of_cd_names[2][OF_MAX][256];
static char of_cd_path[256];
static int of_cd_resolve(char *out)
{
    if (of_selected)
    {
        int n = length(of_cd_path), k = length(of_cd_names[1][of.sel[1]]);
        if (n + k + (n > 3) >= 256)
            return 0;
        cd_copy56(out, of_cd_path);
        if (n > 3)
            out[n++] = '/';
        cd_copy56(out + n, of_cd_names[1][of.sel[1]]);
        return 1;
    }
    char saved[256];
    cd_copy56(saved, cd_cwd56);
    cd_copy56(cd_cwd56, of_cd_path);
    int ok = cd_path56(of.input, out, 0);
    cd_copy56(cd_cwd56, saved);
    return ok;
}
#endif
static void new_doc(void);
static void help_show(void);
static char *of_copy(char *d, const char *s)
{
    while ((*d++ = *s++) != '\0')
    { /* Copy through NUL. */
    }
    return d - 1;
}
static void of_name(char *out, const char *n)
{
    for (int i = 0; i < 8 && n[i] != ' '; i++)
        *out++ = n[i];
    if (n[8] != ' ')
    {
        *out++ = '.';
        for (int i = 8; i < 11 && n[i] != ' '; i++)
            *out++ = n[i];
    }
    *out = 0;
}
static void of_visit(void *ctx, const char *n, u8 a, u16 created, u16 date, u32 size)
{
    (void)ctx;
    if (n[0] == '.')
        return;
    int c = !(a & 16);
#if defined(REDE_GUI_CHILD) && GUI_ROLE==6
    if (c && (n[8] != 'D' || n[9] != 'B' || n[10] != 'F'))
        return;
#endif
    if (of.count[c] < OF_MAX)
    {
        int i = of.count[c]++;
        of_name(of.names[c][i], n);
        if (c)
        {
            of_meta130[i].created = created;
            of_meta130[i].modified = date;
            of_meta130[i].size = size;
        }
    }
    else
        of.msg = "Directory list limited to 256 entries per column.";
}
static fat32 *of_fs69(void)
{
#ifdef REDE_SHELL54
    if (of_usb69)
        return &of_usbfs69;
#endif
    return &dos_fs;
}
static int of_mount69(void)
{
#ifdef REDE_SHELL54
    if (of_usb69)
    {
        u32 capacity;
        return shell_mount_drive69(&of_usbfs69, &capacity, 'E');
    }
#endif
    return dos_mount();
}
static int of_check_mount69(void)
{
#ifdef REDE_SHELL54
    if (of_usb69)
    {
        u32 old = of_list_generation69;
        if (of_mount69() || !old || of_usbfs69.fat != old)
        {
            of.msg = "E: Media changed. F5 refresh before retry.";
            return -1;
        }
        return 0;
    }
#endif
    if (of_mount69())
    {
        of.msg = "C: Drive unavailable.";
        return -1;
    }
    return 0;
}
static const char *of_disk_error69(void)
{
#ifdef REDE_SHELL54
    if (of_usb69)
        return "E: USB unavailable or directory read error.";
#endif
    return "C: Drive unavailable or directory read error.";
}
static void of_refresh(void)
{
    of.count[0] = of.count[1] = of.top[0] = of.top[1] = of.sel[0] = of.sel[1] = 0;
    of.msg = 0;
    of_ctx130 = 0;
    of.left[0] = of.left[1] = 0;
    of.scroll = 0;
#ifdef REDE_SHELL54
    if (of_cd)
    {
        of_selected = 0;
        for (unsigned attempt = 0; attempt < 2; attempt++)
        {
            rede_cd56 r;
            of.count[0] = of.count[1] = 0;
            of.msg = 0;
            if (length(of_cd_path) > 3)
                cd_copy56(of_cd_names[0][of.count[0]++], "..");
            if (!cd_request56(&r, of_cd_path) || RedeCdStat(&r) || !(r.attr & 16))
            {
                of.msg = "D: CD-ROM unavailable or directory read error.";
                continue;
            }
            r.offset = 0;
            int failed = 0;
            for (;;)
            {
                u32 prev = r.offset;
                if (RedeCdNext(&r))
                {
                    failed = 1;
                    break;
                }
                if (!r.result)
                    break;
                if (r.offset <= prev)
                {
                    failed = 1;
                    break;
                }
                int c = !(r.attr & 16);
#if defined(REDE_GUI_CHILD) && GUI_ROLE==6
                int n = length(r.name);
                if (c && (n < 5 || !dos_eq(r.name + n - 4, ".DBF")))
                    continue;
#endif
                if (of.count[c] < OF_MAX)
                {
                    int i = of.count[c]++;
                    cd_copy56(of_cd_names[c][i], r.name);
                    if (c)
                    {
                        of_meta130[i].created = of_meta130[i].modified = 0;
                        of_meta130[i].size = r.size;
                    }
                }
                else
                    of.msg = "Directory list limited to 256 entries per column.";
            }
            if (!failed)
                return;
            of.count[0] = length(of_cd_path) > 3 ? 1 : 0;
            of.count[1] = 0;
            of.msg = "D: Directory read error. F5 retry.";
        }
        return;
    }
#endif
    int failed = of_mount69();
#ifdef REDE_SHELL54
    if (of_usb69)
    {
        if (!failed && of_list_generation69 != of_usbfs69.fat)
        {
            of.path[0] = 0;
            if (!of.save)
                of.input[0] = 0;
        }
        of_list_generation69 = failed ? 0 : of_usbfs69.fat;
    }
#endif
    if (of.path[0])
        of_copy(of.names[0][of.count[0]++], "..");
    if (failed || fat_list130(of_fs69(), of.path, of_visit, 0))
    {
        of.count[0] = of.path[0] ? 1 : 0;
        of.count[1] = 0;
        of.msg = of_disk_error69();
#ifdef REDE_SHELL54
        if (of_usb69)
            of_list_generation69 = 0;
#endif
    }
}
static void of_show(void)
{
    of.open = 1;
    of.x = 5;
    of.y = 2;
    of.drag = 0;
    of.button = of.scroll = 0;
    of.save = of.confirm = 0;
    of.focus = 0;
    of.input[0] = 0;
    of_copy(of.path, dos.cwd);
#ifdef REDE_SHELL54
    of_cd = cd_active56;
    of_selected = 0;
    of_usb69 = dos_usb_active69;
    of_otherpath69[0] = 0;
    of_list_generation69 = 0;
    if (of_usb69)
    {
        of_copy(of_otherpath69, dos.cwd);
        of_copy(of.path, dos_usb_cwd69);
        of_list_generation69 = dos_usb69.fat;
    }
    cd_copy56(of_cd_path, cd_cwd56);
#endif
    of_refresh();
}
static int of_resolve(const char *p, char *out, int root)
{
#ifdef REDE_SHELL54
    if (of_usb69)
    {
        if (usb_prefix69(p))
            p += 2;
        else if (p[0] && p[1] == ':')
            return -1;
    }
#endif
    char saved[DOS_LINE];
    of_copy(saved, dos.cwd);
    of_copy(dos.cwd, of.path);
    int r = dos_path(p, out, root);
    of_copy(dos.cwd, saved);
    return r;
}
#ifndef REDE_GUI_EXTERNAL
static void of_save_show(void)
{
    of_show();
    of.save = 1;
    if (td.file[0])
    {
        char *p = of_copy(of.input, td.file);
        of_copy(p, ".DBF");
    }
}
struct of_collision
{
    const char *name, *memo, *sort;
    int a, b, c;
};
static void of_check(void *ctx, const char *n, u8 a, u16 date, u32 size)
{
    struct of_collision *c = ctx;
    (void)date;
    (void)size;
    if (fmt_equal((const u8 *)n, c->name, 11))
        c->a = 256 | a;
    if (c->memo && fmt_equal((const u8 *)n, c->memo, 11))
        c->b = 256 | a;
    if (c->sort && fmt_equal((const u8 *)n, c->sort, 11))
        c->c = 256 | a;
}
static void of_save_accept(int confirmed)
{
#ifdef REDE_SHELL54
    if (of_cd)
    {
        of.msg = "D: CD-ROM is read-only. Select C: to save.";
        return;
    }
#endif
    char path[DOS_LINE], mpath[DOS_LINE], spath[DOS_LINE], name[13];
    int n = length(of.input), h, r, m, old = td.row;
    const char *err = td_validate(&h, &r, &m);
    td.row = old;
    if (err)
    {
        of.msg = err;
        return;
    }
    if (!n || n > 12)
    {
        of.msg = "Invalid filename (8.3).";
        return;
    }
    int dot = 0;
    for (int i = 0; i < n; i++)
    {
        if (of.input[i] == '/' || of.input[i] == '\\' || of.input[i] == ':')
        {
            of.msg = "Choose directory in list.";
            return;
        }
        if (of.input[i] == '.')
            dot = 1;
    }
    of_copy(name, of.input);
    if (!dot)
    {
        if (n > 8)
        {
            of.msg = "Invalid filename (8.3).";
            return;
        }
        of_copy(name + n, ".DBF");
    }
    if (of_resolve(name, path, 0) || length(path) < 11 || !dos_eq(path + length(path) - 3, "DBF"))
    {
        of.msg = "Use a DBF filename.";
        return;
    }
    of_copy(mpath, path);
    mpath[length(mpath) - 1] = 'T';
    if (of_check_mount69())
        return;
    if (!of_fs69()->write)
    {
        of.msg = "Drive not writable.";
        return;
    }
    of_copy(spath, path);
    of_copy(spath + length(spath) - 3, "SRT");
    struct of_collision c = {path + length(path) - 11,
                             m ? mpath + length(mpath) - 11 : 0,
                             spath + length(spath) - 11,
                             0,
                             0,
                             0};
    if (fat_dos_list(of_fs69(), of.path, of_check, &c))
    {
        of.msg = "Directory read error.";
        return;
    }
    if ((c.a | c.b | c.c) & 0x19)
    {
        of.msg = "Target is read-only or not a file.";
        return;
    }
    if ((c.a || c.b || c.c) && !confirmed)
    {
        of.confirm = 1;
        of.cfocus = 1;
        return;
    }
    td_target69 = of_fs69();
    int saved69 = td_save_path(path, mpath, spath, c.a != 0, c.b != 0, c.c != 0);
    td_target69 = &dos_fs;
    if (saved69)
    {
        of.msg = td.msg;
        return;
    }
    of.open = of.confirm = 0;
}
#else
static u32 of_editor_id142;
static int of_editor_slot142(void)
{
    for (unsigned i = 0; i < GUI_LIMIT; i++)
        if (gui_views[i].id && gui_views[i].id == of_editor_id142 && gui_views[i].kind == GUI_EDIT)
            return (int)i;
    return NONE;
}
static void of_editor_save_show142(int slot)
{
    struct gui_view *v = &gui_views[slot];
    of_show();
    of.save = 2;
    of_editor_id142 = v->id;
    if (v->path[0])
    {
        int n = length(v->path);
        if (v->drive == 'C' || v->drive == 'E')
        {
            of_cd = 0;
            of_usb69 = v->drive == 'E';
            of_list_generation69 = v->media;
            of_copy(of.path, v->path);
            of.path[n > 11 ? n - 12 : 0] = 0;
            of_name(of.input, v->path + n - 11);
            of_refresh();
        }
        else
        {
            const char *p = v->path;
            for (const char *q = p; *q; q++)
                if (*q == '/' || *q == '\\')
                    p = q + 1;
            of_copy(of.input, p);
        }
    }
}
static void of_save_accept(int confirmed)
{
    if (of.save != 2)
    {
        of.msg = "Use the Table Designer program to save a DBF.";
        return;
    }
    int slot = of_editor_slot142();
    if (slot < 0)
    {
        of.msg = "Editor is no longer open.";
        return;
    }
    if (of_cd)
    {
        of.msg = "D: CD-ROM is read-only. Select C: or E:.";
        return;
    }
    char path[DOS_LINE];
    if (!of.input[0] || of_resolve(of.input, path, 0) || length(path) < 11)
    {
        of.msg = "Invalid filename.";
        return;
    }
    int n = length(path);
    if (!dos_eq(path + n - 3, "TXT") && !dos_eq(path + n - 3, "PRG") && !dos_eq(path + n - 3, "WFM") && !dos_eq(path + n - 3, "RPT"))
    {
        of.msg = "Use TXT, PRG or RPT extension.";
        return;
    }
    if (of_check_mount69() || !of_fs69()->write)
    {
        of.msg = "Drive not writable.";
        return;
    }
    u32 drive = of_usb69 ? 'E' : 'C', media = of_usb69 ? of_usbfs69.fat : 0;
    for (unsigned i = 0; i < GUI_LIMIT; i++)
        if ((int)i != slot && gui_views[i].id && gui_views[i].kind == GUI_EDIT &&
            gui_views[i].drive == drive && gui_views[i].media == media &&
            dos_eq(gui_views[i].path, path))
        {
            of.msg = "File is open in another editor.";
            return;
        }
    u8 attr = 0;
    int exists = !fat_dos_attr(of_fs69(), path, 0, 0, &attr);
    if (exists && (attr & 0x19))
    {
        of.msg = "Target is read-only or not a file.";
        return;
    }
    if (exists && !confirmed)
    {
        of.confirm = 1;
        of.cfocus = 1;
        return;
    }
    int rc = gui_save142(slot, GUI_SAVE_AS, drive, media, path, confirmed);
    if (rc != 1)
    {
        of.msg = "Save failed; original may be unchanged. Check disk.";
        return;
    }
    of.open = of.confirm = 0;
    gui_raise(slot);
}
#endif
static void of_dir_confirm130(int i);
static void of_help130(void);
static void of_confirm_action(int i)
{
    if (of.confirm == 2)
    {
        of_dir_confirm130(i);
        return;
    }
    if (i == 2)
    {
        help_show();
        return;
    }
    of.confirm = 0;
    if (i == 1)
    {
        if (of.save != 2)
            of.open = 0;
        return;
    }
    of_save_accept(1);
}
#ifndef REDE_GUI_EXTERNAL
static int db_read(u32 at, void *p, u32 n)
{
#ifdef REDE_SHELL54
    if (db_cd)
    {
        rede_cd56 r;
        if (!cd_request56(&r, db.path))
            return -1;
        r.offset = at;
        r.length = n;
        r.buffer = (u32)(uintptr_t)p;
        return RedeCdRead(&r) || r.result != n;
    }
#endif
    u32 done;
    return fat_seek(&db.file, at) || fat_read(&db.file, p, n, &done) || done != n;
}
static int db_load(int row)
{
    if (!db.count)
        return 0;
    if (db_read(db.head + (u32)row * db.rec, db.scratch, db.rec))
    {
        db.msg = "Record read error.";
        return -1;
    }
    for (int i = 0; i < db.rec; i++)
        db.data[i] = db.scratch[i];
    db.row = row;
    db.dirty = 0;
    return 0;
}
static int db_open(const char *path, fatfile f)
{
    u8 h[32];
    db.file = f;
    db.msg = 0;
    if (db_read(0, h, 32) || (h[0] != 3 && h[0] != 0x8b))
        return -1;
    db.count = fmtget(h + 4);
    db.head = h[8] + 256 * h[9];
    db.rec = h[10] + 256 * h[11];
    if (db.head < 65 || (db.head - 33) % 32 || db.head > 4129 || db.rec < 2 || db.rec > 4000 ||
        (u32)db.head > f.size || db.count > (f.size - db.head) / (u32)db.rec ||
        db.count > 0x7fffffe0u)
        return -1;
    db.fields = (db.head - 33) / 32;
    db.readonly = 0;
#ifdef REDE_SHELL54
    if (db_cd)
        db.readonly = 1;
    else
#endif
    {
        u8 attr = 0;
        if (fat_dos_attr(f.fs, path, 0, 0, &attr) || attr & 1 || !f.fs->write || h[28])
            db.readonly = 1;
        char mdx[DOS_LINE];
        of_copy(mdx, path);
        int len = length(mdx);
        if (len >= 3)
        {
            of_copy(mdx + len - 3, "MDX");
            fatfile ix;
            if (!fat_open(f.fs, mdx, &ix))
                db.readonly = 1;
        }
    }
    int off = 1;
    for (int i = 0; i < db.fields; i++)
    {
        if (db_read(32 + i * 32, h, 32) || !h[16] || off + h[16] > db.rec)
            return -1;
        for (int j = 0; j < 11; j++)
            db.f[i].name[j] = h[j];
        db.f[i].name[11] = 0;
        db.f[i].off = off;
        db.f[i].width = h[16];
        db.f[i].type = h[11];
        db.f[i].dec = h[17];
        off += h[16];
    }
    if (off != db.rec || db_read(db.head - 1, h, 1) || h[0] != 13)
        return -1;
    db.row = db.col = db.top = db.left = db.pos = db.dirty = 0;
    if (db_load(0))
        return -1;
    of_copy(db.path, path);
    db.x = db.y = 1;
    db.w = 78;
    db.h = 23;
    db.drag = 0;
    db.open = 1;
#if defined(REDE_SHELL54) && defined(REDE_NETWORK70)
    s.float_focus123 = 6;
#endif
    return 0;
}
#endif
static void of_accept(void)
{
    if (of.save)
    {
        of_save_accept(0);
        return;
    }
#if defined(REDE_GUI_CHILD) && GUI_ROLE==5
    of.msg = "Use Save file to save the table.";
#else
#ifdef REDE_SHELL54
    if (of_cd)
    {
        char path[256];
        rede_cd56 r;
        if (!of.input[0] || !of_cd_resolve(path) || !cd_request56(&r, path) || RedeCdStat(&r))
        {
            of.msg = "D: File not found or cannot be read.";
            return;
        }
        if (r.attr & 16)
        {
            cd_copy56(of_cd_path, path);
            of.input[0] = 0;
            of_refresh();
            return;
        }
        int n = length(path);
#if defined(REDE_GUI_CHILD) && GUI_ROLE==6
        if (n < 5 || !dos_eq(path + n - 4, ".DBF"))
        {
            of.msg = "Select a DBF table.";
            return;
        }
#endif
        if (n < 4 || path[n - 4] != '.')
        {
            of.msg = "Unsupported extension (TXT / PRG / RPT / DBF).";
            return;
        }
        if (dos_eq(path + n - 3, "DBF"))
        {
#ifdef REDE_GUI_EXTERNAL
            if (!gui_launch(GUI_TABLE, 'D', 0, path))
            {
                of.msg = "Cannot start TBLEDIT.EXE or invalid DBF.";
                return;
            }
#else
            if (db.open)
            {
                of.msg = "Close the open DBF first.";
                return;
            }
            fatfile f = {0};
            f.size = r.size;
            db_cd = 1;
            cd_copy56(db.path, path);
            if (db_open(path, f))
            {
                db_cd = 0;
                of.msg = "Invalid or unreadable DBF file.";
                return;
            }
#endif
        }
        else if ((dos_eq(path + n - 3, "TXT") || dos_eq(path + n - 3, "PRG") || dos_eq(path + n - 3, "WFM") || dos_eq(path + n - 3, "RPT")))
        {
#ifdef REDE_EDIT_EXTERNAL
            if (!gui_launch(GUI_EDIT, 'D', 0, path))
            {
                of.msg = gui_open_oom143() ? "Not enough memory to open file."
                                           : "Cannot start EDIT.EXE or read file.";
                return;
            }
#else
            static u8 buf[CAP];
            u32 size = r.size;
            if (size > CAP || s.count >= MAX_WINDOWS)
            {
                of.msg = "File too large or no editor slot.";
                return;
            }
            for (u32 at = 0; at < size;)
            {
                r.offset = at;
                r.length = min((int)(size - at), 4096);
                r.buffer = (u32)(uintptr_t)(buf + at);
                if (RedeCdRead(&r) || r.result != r.length)
                {
                    of.msg = "D: File read error.";
                    return;
                }
                at += r.result;
            }
            new_doc();
            ed->prg = dos_eq(path + n - 3, "PRG") || dos_eq(path + n - 3, "WFM");
            for (u32 i = 0; i < size; i++)
                ed->doc[ed->len++] = buf[i];
#endif
        }
        else
        {
            of.msg = "Unsupported extension (TXT / PRG / RPT / DBF).";
            return;
        }
        of.open = 0;
        return;
    }
#endif
    char path[DOS_LINE];
    if (!of.input[0] || of_resolve(of.input, path, 0))
    {
        of.msg = "Invalid filename.";
        return;
    }
    if (of_check_mount69())
    {
        if (!of.msg)
            of.msg = "Drive unavailable.";
        return;
    }
    if (!fat_dos_directory(of_fs69(), path))
    {
        of_copy(of.path, path);
        of.input[0] = 0;
        of_refresh();
        return;
    }
    fatfile f;
    if (fat_open(of_fs69(), path, &f))
    {
        of.msg = "File not found or cannot be opened.";
        return;
    }
    if (length(path) < 3)
    {
        of.msg = "Unsupported extension (TXT / PRG / RPT / DBF).";
        return;
    }
    const char *ext = path + length(path) - 3;
#if defined(REDE_GUI_CHILD) && GUI_ROLE==6
    if (!dos_eq(ext, "DBF"))
    {
        of.msg = "Select a DBF table.";
        return;
    }
#endif
    if (dos_eq(ext, "DBF"))
    {

#ifdef REDE_GUI_EXTERNAL
        if (!gui_launch(GUI_TABLE, of_usb69 ? 'E' : 'C', of_usb69 ? of_usbfs69.fat : 0, path))
        {
            of.msg = "Cannot start TBLEDIT.EXE or invalid DBF.";
            return;
        }
#else
        if (db.open)
        {
            of.msg = "Close the open DBF first.";
            return;
        }
#ifdef REDE_SHELL54
        db_cd = 0;
#endif
        if (db_open(path, f))
        {
            of.msg = "Invalid or unsupported DBF file.";
            return;
        }
#endif
    }
    else if ((dos_eq(ext, "TXT") || dos_eq(ext, "PRG") || dos_eq(ext, "WFM") || dos_eq(ext, "RPT")))
    {
#ifdef REDE_EDIT_EXTERNAL
        if (!gui_launch(GUI_EDIT, of_usb69 ? 'E' : 'C', of_usb69 ? of_usbfs69.fat : 0, path))
        {
            of.msg = gui_open_oom143() ? "Not enough memory to open file."
                                       : "Cannot start EDIT.EXE or read file.";
            return;
        }
#else
        if (f.size > CAP || s.count >= MAX_WINDOWS)
        {
            of.msg = "File too large or no editor slot.";
            return;
        }
        static u8 buf[CAP];
        u32 n;
        if (fat_read(&f, buf, f.size, &n) || n != f.size)
        {
            of.msg = "File read error.";
            return;
        }
        new_doc();
        ed->prg = dos_eq(ext, "PRG") || dos_eq(ext, "WFM");
        for (u32 i = 0; i < n; i++)
            ed->doc[ed->len++] = buf[i];
#endif
    }
    else
    {
        of.msg = "Unsupported extension (TXT / PRG / RPT / DBF).";
        return;
    }
    of.open = 0;
#endif
}
static void of_pick(int c)
{
    if (!of.count[c])
        return;
#ifdef REDE_SHELL54
    if (of_cd)
    {
        const char *name = of_cd_names[c][of.sel[c]];
        if (c)
        {
            cd_display56(of.input, name);
            of_selected = 1;
            return;
        }
        int n = length(of_cd_path);
        if (dos_eq(name, ".."))
        {
            while (n > 3 && of_cd_path[n - 1] != '/')
                n--;
            if (n > 3)
                n--;
            of_cd_path[n] = 0;
        }
        else
        {
            int k = length(name);
            if (n + k + (n > 3) >= 256)
            {
                of.msg = "CD path too long.";
                return;
            }
            if (n > 3)
                of_cd_path[n++] = '/';
            cd_copy56(of_cd_path + n, name);
        }
        if (!of.save)
            of.input[0] = 0;
        of_refresh();
        return;
    }
#endif
    if (c)
    {
        of_copy(of.input, of.names[c][of.sel[c]]);
        return;
    }
    char p[DOS_LINE];
    if (!of_resolve(of.names[0][of.sel[0]], p, 1))
    {
        of_copy(of.path, p);
        if (!of.save)
            of.input[0] = 0;
        of_refresh();
    }
}
static void of_create_folder(void)
{
#ifdef REDE_SHELL54
    if (of_cd)
    {
        of.msg = "D: CD-ROM is read-only.";
        return;
    }
#endif
    char path[DOS_LINE];
    int n = length(of.input);
    if (!n || n > 12 || dos_eq(of.input, ".") || dos_eq(of.input, ".."))
    {
        of.msg = "Invalid folder name (8.3).";
        return;
    }
    for (int i = 0; i < n; i++)
        if (of.input[i] == '/' || of.input[i] == 92 || of.input[i] == ':')
        {
            of.msg = "Enter a single folder name.";
            return;
        }
    if (of_resolve(of.input, path, 0))
    {
        of.msg = "Invalid folder name (8.3).";
        return;
    }
    if (of_check_mount69())
        return;
    if (!of_fs69()->write)
    {
        of.msg = "Drive not writable.";
        return;
    }
    u8 a;
    if (!fat_dos_attr(of_fs69(), path, 0, 0, &a))
    {
        of.msg = "Folder or file already exists.";
        return;
    }
    fat_dos_date(dos_today());
    if (fat_mkdir(of_fs69(), path))
    {
        if (of_fs69() == &dos_fs && !dos_fs.write)
            dos.write_locked = 1;
        of.msg = "Cannot create folder.";
        return;
    }
    of_refresh();
    if (!of.msg)
        of.msg = "Folder created.";
}
static int of_child130(const char *name, char *path)
{
    int n = length(name);
    if (!n || n > 12 || dos_eq(name, ".") || dos_eq(name, ".."))
        return 0;
    for (int i = 0; i < n; i++)
        if (name[i] == '/' || name[i] == 92 || name[i] == ':')
            return 0;
    return !of_resolve(name, path, 0);
}
static int of_target_ok130(void)
{
#ifdef REDE_SHELL54
    if (of_cd)
    {
        of.msg = "D: CD-ROM is read-only.";
        return 0;
    }
#endif
    if (of_check_mount69() || !of_fs69()->write)
    {
        of.msg = "Drive not writable or unavailable.";
        return 0;
    }
    const char *cwd = dos.cwd;
#ifdef REDE_SHELL54
    if (of_usb69)
        cwd = dos_usb_cwd69;
#endif
    int n = length(of_target130);
    if (n <= length(cwd) && fmt_equal((const u8 *)of_target130, cwd, n) &&
        (!cwd[n] || cwd[n] == '/'))
    {
        of.msg = "Cannot change current directory or its parent.";
        return 0;
    }
 #ifdef REDE_GUI_EXTERNAL
    if (gui_has_table(of_usb69 ? 'E' : 'C', of_usb69 ? of_usbfs69.fat : 0, of_target130))
    {
        of.msg = "Close open documents in this directory first.";
        return 0;
    }
#else
    if (db.open && db.file.fs == of_fs69() && n <= length(db.path) &&
        fmt_equal((const u8 *)of_target130, db.path, n) && (!db.path[n] || db.path[n] == '/'))
    {
        of.msg = "Close open documents in this directory first.";
        return 0;
    }
#endif
    u8 a;
    if (fat_dos_attr(of_fs69(), of_target130, 0, 0, &a) || !(a & 16) || (a & 1))
    {
        of.msg = "Directory missing or read-only.";
        return 0;
    }
    return 1;
}
static void of_dir_confirm130(int i)
{
    if (i == 2)
    {
        of_help130();
        return;
    }
    of.confirm = 0;
    if (i == 1)
        return;
    if (!of_target_ok130())
        return;
    if (fat_remove_dir130(of_fs69(), of_target130))
    {
        of.msg = "Cannot delete (not empty, FTP active or disk error).";
        return;
    }
    of_refresh();
    if (!of.msg)
        of.msg = "Directory deleted.";
}
static void of_context_action130(int i)
{
    of_ctx130 = 0;
    if (i == 0)
    {
        of_create_folder();
        return;
    }
#ifdef REDE_SHELL54
    if (of_cd)
    {
        of.msg = "D: CD-ROM is read-only.";
        return;
    }
#endif
    if (!of.count[0] || of.sel[0] < 0 || !of_child130(of.names[0][of.sel[0]], of_target130))
    {
        of.msg = "Select a directory other than '..'.";
        return;
    }
    of_copy(of_target_name130, of.names[0][of.sel[0]]);
    if (!of_target_ok130())
        return;
    if (i == 1)
    {
        of.confirm = 2;
        of.cfocus = 1;
        return;
    }
    char dest[DOS_LINE];
    if (!of_child130(of.input, dest))
    {
        of.msg = "Enter new directory name in Filename (8.3).";
        return;
    }
    if (fat_rename_dir130(of_fs69(), of_target130, dest))
    {
        of.msg = "Rename failed (name exists, FTP active or disk error).";
        return;
    }
    of_refresh();
    if (!of.msg)
        of.msg = "Directory renamed.";
}
#ifdef REDE_SHELL54
static void of_switch(int cd)
{
    if (cd != 1)
    {
        int usb = cd == 2;
        if (usb != of_usb69)
        {
            char tmp[DOS_LINE];
            of_copy(tmp, of.path);
            of_copy(of.path, of_otherpath69);
            of_copy(of_otherpath69, tmp);
            of_usb69 = usb;
        }
    }
    of_cd = cd == 1;
    of_selected = 0;
    if (!of.save)
        of.input[0] = 0;
    of_refresh();
}
#endif
#define OF_ROWS 10
#define OF_COLS 30
static int of_x130(int c)
{
    return of.save == 1 ? 7 + c * 33 : c ? 26 : 7;
}
static int of_w130(int c)
{
    return of.save == 1 ? OF_COLS : c ? 45 : 17;
}
static const char *of_label114(int c, int i, char display[256])
{
#ifdef REDE_SHELL54
    if (of_cd)
    {
        cd_display56(display, of_cd_names[c][i]);
        return display;
    }
#else
    (void)display;
#endif
    return of.names[c][i];
}
static void of_date130(char *p, u16 date)
{
    u32 y = 1980 + (date >> 9), m = (date >> 5) & 15, d = date & 31;
    if (!dos_valid_date(y, m, d))
    {
        for (int i = 0; i < 10; i++)
            p[i] = '-';
        return;
    }
    p[0] = '0' + y / 1000;
    p[1] = '0' + y / 100 % 10;
    p[2] = '0' + y / 10 % 10;
    p[3] = '0' + y % 10;
    p[4] = '-';
    p[5] = '0' + m / 10;
    p[6] = '0' + m % 10;
    p[7] = '-';
    p[8] = '0' + d / 10;
    p[9] = '0' + d % 10;
}
static void of_file_row130(int i, const char *name, char *out)
{
    for (int j = 0; j < 45; j++)
        out[j] = ' ';
    out[45] = 0;
    int n = length(name);
    int cd = 0;
#ifdef REDE_SHELL54
    cd = of_cd;
#endif
    if (cd)
    {
        for (int j = 0; j < min(n, 12); j++)
            out[j] = name[j];
    }
    else
    {
        int j = 0;
        while (j < 8 && name[j] && name[j] != '.')
        {
            out[j] = name[j];
            j++;
        }
        if (name[j] == '.')
            for (int k = 0; k < 4 && name[j + k]; k++)
                out[8 + k] = name[j + k];
    }
    of_date130(out + 13, of_meta130[i].created);
    of_date130(out + 24, of_meta130[i].modified);
    u32 v = of_meta130[i].size;
    int pos = 44;
    do
    {
        out[pos--] = '0' + v % 10;
        v /= 10;
    } while (v);
}
static int of_limit114(int c, int vertical)
{
    if (vertical)
        return max(0, of.count[c] - OF_ROWS);
    if (of.save != 1 && c)
    {
#ifdef REDE_SHELL54
        if (!of_cd)
            return 0;
#else
        return 0;
#endif
    }
#ifdef REDE_SHELL54
    if (of_cd)
    {
        int n = 0;
        char b[256];
        for (int i = 0; i < of.count[c]; i++)
            n = max(n, length(of_label114(c, i, b)));
        return max(0, n - (of.save != 1 && c ? 12 : of_w130(c)));
    }
#endif
    return 0; /* The existing FAT driver exposes only 8.3 names. */
}
static void of_scroll114(int c, int vertical, int value)
{
    int *p = vertical ? &of.top[c] : &of.left[c];
    *p = clamp(value, 0, of_limit114(c, vertical));
}
static void of_bar114(int c, int vertical, int dx, int dy)
{
    int x = of_x130(c), lim = of_limit114(c, vertical), pos = vertical ? of.top[c] : of.left[c],
        n = vertical ? OF_ROWS : of_w130(c), thumb = lim ? pos * (n - 3) / lim : 0;
    for (int i = 0; i < n; i++)
    {
        int ch = i == 0                  ? (vertical ? 30 : 17)
                 : i == n - 1            ? (vertical ? 31 : 16)
                 : lim && i == thumb + 1 ? 219
                                         : 176;
        cell(x + dx + (vertical ? of_w130(c) : i), 7 + dy + (vertical ? i : OF_ROWS), ch,
             lim ? 0x70 : 0x78);
    }
}
static void of_bar_event114(int c, int vertical, int at, int dragging)
{
    int n = vertical ? OF_ROWS : of_w130(c), lim = of_limit114(c, vertical),
        old = vertical ? of.top[c] : of.left[c];
    if (!dragging && at == 0)
        of_scroll114(c, vertical, old - 1);
    else if (!dragging && at == n - 1)
        of_scroll114(c, vertical, old + 1);
    else if (lim && (dragging || at != 1 + old * (n - 3) / lim))
        of_scroll114(c, vertical, ((clamp(at, 1, n - 2) - 1) * lim + (n - 3) / 2) / (n - 3));
}
static void of_key(u32 scan, u32 ch)
{
    of.button = of.scroll = 0;
    if (of_ctx130)
    {
        of_ctx130 = 0;
        if (of.sel[0] < 0)
            of.sel[0] = 0;
        return;
    }
    if (of.confirm)
    {
        if (ch == 27)
            of_confirm_action(1);
        else if (scan == 0x3b)
        {
            if (of.confirm == 2)
                of_help130();
            else
                help_show();
        }
        else if (ch == 9 || scan == 0x4d)
            of.cfocus = (of.cfocus + 1) % 3;
        else if (scan == 0x4b)
            of.cfocus = (of.cfocus + 2) % 3;
        else if (ch == 13 || ch == 32)
            of_confirm_action(of.cfocus);
        return;
    }
    if (ch == 27)
    {
        of.open = 0;
        return;
    }
    if (scan == 0x3b)
    {
        help_show();
        return;
    }
    if (scan == 0x3f)
    {
        of_refresh();
        return;
    }
    if (ch == 9)
    {
#ifdef REDE_SHELL54
        of.focus = of.focus == 9                        ? 0
                   : of.focus == 8                      ? 9
                   : of.focus == 7                      ? 8
                   : of.focus == (of.save == 1 ? 6 : 5) ? 7
                                                        : of.focus + 1;
#else
        of.focus = (of.focus + 1) % (of.save == 1 ? 7 : 6);
#endif
        return;
    }
    if (ch == 13)
    {
#ifdef REDE_SHELL54
        if (of.focus >= 7)
        {
            of_switch(of.focus == 9 ? 2 : of.focus == 8);
            return;
        }
#endif
        if (of.focus == 4)
            of.open = 0;
        else if (of.focus == 5)
            help_show();
        else if (of.focus == 6)
            of_create_folder();
        else if (of.focus == 1)
            of_pick(0);
        else
        {
            if (of.focus == 2)
                of_pick(1);
            of_accept();
        }
        return;
    }
    if (of.focus == 1 || of.focus == 2)
    {
        int c = of.focus - 1;
        if (scan == 0x4b || scan == 0x4d)
        {
            of_scroll114(c, 0, of.left[c] + (scan == 0x4b ? -1 : 1));
        }
        else if (scan == 0x48 || scan == 0x50 || scan == 0x49 || scan == 0x51 || scan == 0x47 ||
                 scan == 0x4f)
        {
            int delta = scan == 0x48   ? -1
                        : scan == 0x50 ? 1
                        : scan == 0x49 ? -OF_ROWS
                        : scan == 0x51 ? OF_ROWS
                        : scan == 0x47 ? -OF_MAX
                                       : OF_MAX;
            of.sel[c] = clamp(of.sel[c] + delta, 0, max(0, of.count[c] - 1));
            of.top[c] = clamp(of.top[c], max(0, of.sel[c] - OF_ROWS + 1), of.sel[c]);
            if (c)
                of_pick(c);
        }
        return;
    }
    if (of.focus == 0)
    {
#ifdef REDE_SHELL54
        if (ch == 8 || printable(ch))
            of_selected = 0;
#endif
        int n = length(of.input);
        if (ch == 8 && n)
            of.input[n - 1] = 0;
        else if (printable(ch) && n < DOS_LINE - 1)
        {
            of.input[n] = (char)ch;
            of.input[n + 1] = 0;
        }
    }
}
static void of_button(int x, int y, const char *label, int focus, int id)
{
    int w = length(label);
    if (of.button == id)
        x++;
    else
    {
        cell(x + w, y, 0xdc, 0x70);
        for (int i = 1; i <= w; i++)
            cell(x + i, y + 1, 0xdf, 0x70);
    }
    text(x, y, label, focus ? 0x2f : 0x20, x + w);
}
static void of_draw(void)
{
    int dx = of.x - 5, dy = of.y - 2;
    u16 status[W];
    for (int i = 0; i < W; i++)
        status[i] = s.frame[(H - 1) * W + i];
    rectangle_shadow(5 + dx, 2 + dy, 70, 21);
    box_frame(5 + dx, 2 + dy, 70, 21, 0x70);
    text(7 + dx, 2 + dy, "[x]", 0x70, 10 + dx);
#if defined(REDE_GUI_CHILD) && GUI_ROLE==6
    text(31 + dx, 2 + dy, " Open DBF table ", 0x70, 70 + dx);
#else
    text(31 + dx, 2 + dy,
         of.save == 2 ? " Save As ... "
         : of.save    ? " Save file "
                      : " Open file ",
         0x70, 70 + dx);
#endif
    if (of.save == 1)
        of_button(7 + dx, 3 + dy, "[ Create Folder ]", of.focus == 6, 4);
#ifdef REDE_SHELL54
    text(50 + dx, 3 + dy, "Drives:", 0x70, 58 + dx);
    text(58 + dx, 3 + dy, "[C:]", (!of_cd && !of_usb69) || of.focus == 7 ? 0x2f : 0x20, 62 + dx);
    text(64 + dx, 3 + dy, "[D:]", of_cd || of.focus == 8 ? 0x2f : 0x20, 68 + dx);
    text(70 + dx, 3 + dy, "[E:]", (!of_cd && of_usb69) || of.focus == 9 ? 0x2f : 0x20, 74 + dx);
#endif
    text(7 + dx, 4 + dy + (of.save == 1), "Filename:", 0x70, 74 + dx);
    fill(17 + dx, 4 + dy + (of.save == 1), 56, 1, ' ', 0x17);
    int n = length(of.input), start = max(0, n - 55);
    text(17 + dx, 4 + dy + (of.save == 1), of.input + start, 0x1f, 73 + dx);
    text(7 + dx, 6 + dy, "Directories", 0x70, of_x130(1) + dx);
    text(of_x130(1) + dx, 6 + dy,
         of.save == 1 ? "Files" : "Files        Created    Modified        Bytes", 0x70, 73 + dx);
    for (int c = 0; c < 2; c++)
    {
        int x = of_x130(c), w = of_w130(c);
        of_scroll114(c, 1, of.top[c]);
        of_scroll114(c, 0, of.left[c]);
        fill(x + dx, 7 + dy, w, OF_ROWS, ' ', 0x17);
        for (int j = 0; j < OF_ROWS && j + of.top[c] < of.count[c]; j++)
        {
            int i = j + of.top[c], attr = of.focus == c + 1 && i == of.sel[c] ? 0x2f : 0x17;
            char display[256];
            const char *label = of_label114(c, i, display);
            fill(x + dx, 7 + j + dy, w, 1, ' ', attr);
            if (of.save != 1 && c)
            {
                char row[46];
                of_file_row130(i, label + min(length(label), of.left[c]), row);
                text(x + dx, 7 + j + dy, row, attr, x + w + dx);
                cell(x + 12 + dx, 7 + j + dy, 179, attr);
            }
            else
                text(x + dx, 7 + j + dy, label + min(length(label), of.left[c]), attr, x + w + dx);
        }
        of_bar114(c, 1, dx, dy);
        of_bar114(c, 0, dx, dy);
        cell(x + w + dx, 7 + OF_ROWS + dy, 217, 0x70);
    }
#ifdef REDE_SHELL54
    if (of_cd)
    {
        char display[256];
        cd_display56(display, of_cd_path);
        text(7 + dx, 18 + dy, display, 0x70, 74 + dx);
    }
    else
#endif
    {
#ifdef REDE_SHELL54
        text(7 + dx, 18 + dy, of_usb69 ? "E:\\" : "C:\\", 0x70, 74 + dx);
#else
        text(7 + dx, 18 + dy, "C:\\", 0x70, 74 + dx);
#endif
        int px = 10;
        for (int i = 0; of.path[i] && px < 73; i += 12)
        {
            char part[13];
            of_name(part, of.path + i);
            text(px + dx, 18 + dy, part, 0x70, 73 + dx);
            px += length(part);
            if (of.path[i + 11] && px < 73)
                cell((px++) + dx, 18 + dy, 92, 0x70);
            if (!of.path[i + 11])
                break;
        }
    }
    text(7 + dx, 19 + dy,
         of.msg ? of.msg
                : (of.save ? "Enter: save  Tab: next control" : "Enter: open  Tab: next control"),
         of.msg ? 0x4f : 0x70, 74 + dx);
    of_button(20 + dx, 20 + dy,
              of.save == 2   ? "[Save]"
              : of.save == 1 ? "[ OK ]"
                             : "[Open]",
              of.focus == 3, 1);
    of_button(35 + dx, 20 + dy, "[ Cancel ]", of.focus == 4, 2);
    of_button(53 + dx, 20 + dy, "[ Help ]", of.focus == 5, 3);
    int cx = 17 + n - start + dx, cy = 4 + dy + (of.save == 1);
    s.caret = of.focus == 0 && cx >= 0 && cx < W && cy >= 1 && cy < H - 1 ? cy * W + cx : NONE;
    for (int i = 0; i < W; i++)
        s.frame[(H - 1) * W + i] = status[i];
    if (of_ctx130)
    {
        int x = of_ctxx130, y = of_ctxy130;
        rectangle_shadow(x, y, 22, 6);
        box_frame(x, y, 22, 6, 0x70);
        text(x + 1, y + 1, "Create Directory", 0x70, x + 21);
        text(x + 1, y + 2, "Delete Directory", 0x70, x + 21);
        for (int j = 1; j < 21; j++)
            cell(x + j, y + 3, 196, 0x70);
        text(x + 1, y + 4, "Rename", 0x70, x + 21);
        s.caret = NONE;
    }
    if (of.confirm)
    {
        rectangle_shadow(15, 8, 50, 8);
        box_frame(15, 8, 50, 8, 0x70);
        text(17, 8, "[x]", 0x70, 20);
        text(22, 8, of.confirm == 2 ? " Delete directory? " : " Overwrite file? ", 0x70, 64);
        text(17, 10,
             of.confirm == 2 ? "Delete selected empty directory?"
             : of.save == 2  ? "File exists. Replace file?"
                             : "File exists. Replace DBF / DBT / SRT?",
             0x70, 64);
        if (of.confirm == 2)
            text(17, 11, of_target_name130, 0x70, 64);
        of_button(20, 13, "[ OK ]", of.cfocus == 0, 5);
        of_button(33, 13, "[ Cancel ]", of.cfocus == 1, 6);
        of_button(50, 13, "[ Help ]", of.cfocus == 2, 7);
        s.caret = NONE;
    }
}
static int of_hit(int x, int y)
{
    if (y < 1 || y >= H - 1)
        return 0;
    if (of.confirm)
    {
        if (y == 8 && x >= 17 && x < 20)
            return 6;
        if (y != 13)
            return 0;
        return x >= 20 && x < 26 ? 5 : x >= 33 && x < 43 ? 6 : x >= 50 && x < 58 ? 7 : 0;
    }
    x -= of.x - 5;
    y -= of.y - 2;
    if (of.save == 1 && y == 3 && x >= 7 && x < 24)
        return 4;
    if (y == 2 && x >= 7 && x < 10)
        return 8;
    if (y == 20)
        return x >= 20 && x < 26 ? 1 : x >= 35 && x < 45 ? 2 : x >= 53 && x < 61 ? 3 : 0;
    return 0;
}
static void of_right130(int x, int y)
{
    if (of.confirm)
        return;
    int a = x - of.x + 5, b = y - of.y + 2;
    if (y < 1 || y >= H - 1 || a < 7 || a >= 7 + of_w130(0) || b < 7 || b >= 7 + OF_ROWS)
    {
        of_ctx130 = 0;
        if (of.sel[0] < 0)
            of.sel[0] = 0;
        return;
    }
    int i = b - 7 + of.top[0];
    of.focus = 1;
    of.sel[0] = i < of.count[0] ? i : -1;
    of_ctx130 = 1;
    of_ctxx130 = clamp(x, 0, W - 22);
    of_ctxy130 = clamp(y, 1, H - 7);
}
static void of_mouse(int x, int y, int pressed, int held, int wheel)
{
    if (of_ctx130)
    {
        if (pressed)
        {
            int a = x - of_ctxx130, b = y - of_ctxy130;
            of_ctx130 = 0;
            if (a > 0 && a < 21 && (b == 1 || b == 2 || b == 4))
                of_context_action130(b == 1 ? 0 : b == 2 ? 1 : 2);
            if (of.sel[0] < 0)
                of.sel[0] = 0;
        }
        return;
    }
    int hit = of_hit(x, y);
    if (of.button)
    {
        int id = of.button;
        if (hit != id)
        {
            of.button = 0;
            return;
        }
        if (!held)
        {
            of.button = 0;
            if (id == 8)
            {
                of.open = of.confirm = 0;
            }
            else if (id >= 5)
                of_confirm_action(id - 5);
            else if (id == 1)
                of_accept();
            else if (id == 2)
                of.open = 0;
            else if (id == 3)
                help_show();
            else
            {
                of.focus = 6;
                of_create_folder();
            }
        }
        return;
    }
    if (pressed && hit)
    {
        of.button = hit;
        return;
    }
    if (of.confirm)
        return;
    if (of.scroll)
    {
        if (!held)
        {
            of.scroll = 0;
            return;
        }
        int c = (of.scroll - 1) / 2, v = (of.scroll - 1) % 2;
        of_bar_event114(c, v, v ? y - of.y - 5 : x - of.x + 5 - of_x130(c), 1);
        return;
    }
    if (of.drag)
    {
        if (!held)
        {
            of.drag = 0;
            return;
        }
        of.x = clamp(x - of.dx, 0, W - 2);
        of.y = clamp(y - of.dy, 1, H - 2);
        return;
    }
    if (pressed && y == of.y && x >= of.x && x < of.x + 70)
    {
        of.drag = 1;
        of.dx = x - of.x;
        of.dy = y - of.y;
        return;
    }
    if (y < 1 || y >= H - 1 || x < of.x || x >= of.x + 70 || y < of.y || y >= of.y + 21)
        return;
    x -= of.x - 5;
    y -= of.y - 2;
    if (wheel && y >= 7 && y < 7 + OF_ROWS)
        for (int c = 0; c < 2; c++)
            if (x >= of_x130(c) && x <= of_x130(c) + of_w130(c))
                of_scroll114(c, 1, of.top[c] - wheel);
    if (!pressed)
        return;
    for (int c = 0; c < 2; c++)
    {
        int xx = of_x130(c), w = of_w130(c);
        if (x == xx + w && y >= 7 && y < 7 + OF_ROWS)
        {
            int at = y - 7;
            of.focus = c + 1;
            of_bar_event114(c, 1, at, 0);
            if (at > 0 && at < OF_ROWS - 1)
                of.scroll = 1 + c * 2 + 1;
            return;
        }
        if (y == 7 + OF_ROWS && x >= xx && x < xx + w)
        {
            int at = x - xx;
            of.focus = c + 1;
            of_bar_event114(c, 0, at, 0);
            if (at > 0 && at < w - 1)
                of.scroll = 1 + c * 2;
            return;
        }
    }
#ifdef REDE_SHELL54
    if (y == 3 && ((x >= 58 && x < 62) || (x >= 64 && x < 68) || (x >= 70 && x < 74)))
    {
        of.focus = x >= 70 ? 9 : x >= 64 ? 8 : 7;
        of_switch(of.focus - 7);
        return;
    }
#endif
    if (y == 4 || (of.save == 1 && y == 5))
        of.focus = 0;
    else if (y >= 7 && y < 7 + OF_ROWS)
    {
        int c = x >= of_x130(1);
        if (x < of_x130(c) || x >= of_x130(c) + of_w130(c))
            return;
        int i = y - 7 + of.top[c];
        if (i < of.count[c])
        {
            of.focus = c + 1;
            of.sel[c] = i;
            of_pick(c);
        }
    }
}
#ifndef REDE_GUI_EXTERNAL
static int db_width(int c)
{
    return max(length(db.f[c].name), db.f[c].width) + 1;
}
static int db_x(int c)
{
    int x = 0;
    for (int i = 0; i < c; i++)
        x += db_width(i);
    return x;
}
static int db_rows(void)
{
    return db.h - 6;
}
static int db_cols(void)
{
    return db.w - 11;
}
static void db_visible(void)
{
    if (db.row < db.top)
        db.top = db.row;
    if (db.row >= db.top + db_rows())
        db.top = db.row - db_rows() + 1;
    int x = db_x(db.col) + db.pos;
    if (x < db.left)
        db.left = x;
    if (x >= db.left + db_cols())
        db.left = x - db_cols() + 1;
}
static int db_valid(void)
{
    for (int c = 0; c < db.fields; c++)
    {
        int t = db.f[c].type, n = db.f[c].width;
        u8 *p = db.data + db.f[c].off;
        int a = 0, b = n;
        while (a < b && p[a] == ' ')
            a++;
        while (b > a && p[b - 1] == ' ')
            b--;
        if (a == b)
            continue;
        if (t == 'N' || t == 'F')
        {
            int digits = 0, frac = 0, dot = 0;
            if (p[a] == '-' || p[a] == '+')
                a++;
            for (; a < b; a++)
            {
                if (p[a] == '.' && !dot)
                {
                    dot = 1;
                    continue;
                }
                if (p[a] < '0' || p[a] > '9')
                    return 0;
                digits++;
                frac += dot;
            }
            if (!digits || frac > db.f[c].dec)
                return 0;
        }
        else if (t == 'D')
        {
            if (n != 8 || a || b != 8)
                return 0;
            int v = 0;
            for (int j = 0; j < 8; j++)
            {
                if (p[j] < '0' || p[j] > '9')
                    return 0;
                v = v * 10 + p[j] - '0';
            }
            int y = v / 10000, m = v / 100 % 100, d = v % 100;
            if (!y || m < 1 || m > 12 || d < 1 ||
                d > (m == 2 ? 28 + (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0))
                            : 30 + ((m + (m > 7)) % 2)))
                return 0;
        }
        else if (t == 'L' && (n != 1 || (p[0] != 'T' && p[0] != 'F' && p[0] != 'Y' && p[0] != 'N' &&
                                         p[0] != '?')))
            return 0;
    }
    return 1;
}
static int db_save(void)
{
    if (!db.dirty)
        return 0;
    if (!db_valid())
    {
        db.msg = "Invalid field value.";
        return -1;
    }
    u32 done;
    u8 attr = 0;
    if (db.readonly || !db.file.fs || fat_dos_attr(db.file.fs, db.path, 0, 0, &attr) || attr & 1)
    {
        db.msg = "File read-only.";
        return -1;
    }
    if (!db.file.fs->write || db.data[0] != ' ' ||
        fat_seek(&db.file, db.head + (u32)db.row * db.rec) ||
        fat_write(&db.file, db.data, db.rec, &done) || done != (u32)db.rec)
    {
        db.msg = "Write failed; record may be incomplete.";
        if (db.file.fs == &dos_fs)
            dos.write_locked = 1;
        db.file.fs->write = 0;
        return -1;
    }
    db.dirty = 0;
    return 0;
}
/* Append only to a conventional DBF ending at the record boundary or EOF marker.
 * Commit the record count last. Media failure is not transactional. */
static void db_append(void)
{
    u32 done, end;
    u8 a, mark = 26, head[4];
    if (db_save())
        return;
    if (db.readonly || !db.file.fs || !db.file.fs->write ||
        fat_dos_attr(db.file.fs, db.path, 0, 0, &a) || (a & 1))
    {
        db.msg = "File read-only (FAT or index).";
        return;
    }
    end = db.head + db.count * (u32)db.rec;
    if (db.count >= 0x7fffffe0u || end > 0xffffffffu - (u32)db.rec - 1 || db.file.size < end ||
        db.file.size - end > 1 || (db.file.size > end && (db_read(end, &a, 1) || a != 26)))
    {
        db.msg = "Cannot append to this DBF.";
        return;
    }
    for (int i = 0; i < db.rec; i++)
        db.scratch[i] = ' ';
    if (fat_seek(&db.file, end) || fat_write_extend(&db.file, db.scratch, db.rec, &done) ||
        done != (u32)db.rec || fat_write_extend(&db.file, &mark, 1, &done) || done != 1)
        goto fail;
    for (int i = 0; i < 4; i++)
        head[i] = (u8)((db.count + 1) >> (8 * i));
    if (fat_seek(&db.file, 4) || fat_write(&db.file, head, 4, &done) || done != 4)
        goto fail;
    db.count++;
    db_load((int)db.count - 1);
    db.col = db.pos = 0;
    db_visible();
    db.msg = "Record added.";
    return;
fail:
    db.msg = "Append failed; check DBF file.";
    if (db.file.fs == &dos_fs)
        dos.write_locked = 1;
    db.file.fs->write = 0;
}
static void db_key(u32 scan, u32 ch)
{
    if (ch == 27 || scan == 0x3e)
    {
        if (!db_save())
            db.open = 0;
        return;
    }
    if (scan == 0x3c)
    {
        if (!db_save())
            db.msg = "Saved.";
        return;
    }
    if (scan == 0x52)
    {
        db_append();
        return;
    }
    if (!db.count)
        return;
    if (scan == 0x48 || scan == 0x50 || scan == 0x49 || scan == 0x51)
    {
        int r = clamp(db.row + (scan == 0x48   ? -1
                                : scan == 0x50 ? 1
                                : scan == 0x49 ? -db_rows()
                                               : db_rows()),
                      0, (int)db.count - 1);
        if (!db_save())
            db_load(r);
    }
    else if (ch == 9)
    {
        db.col = (db.col + 1) % db.fields;
        db.pos = 0;
    }
    else if (scan == 0x4b)
        db.pos = max(0, db.pos - 1);
    else if (scan == 0x4d)
        db.pos = min(db.f[db.col].width - 1, db.pos + 1);
    else if (!db.readonly &&
             (db.f[db.col].type == 'C' || db.f[db.col].type == 'N' || db.f[db.col].type == 'F' ||
              db.f[db.col].type == 'D' || db.f[db.col].type == 'L') &&
             db.data[0] == ' ' && (printable(ch) || ch == 8 || scan == 0x53))
    {
        int t = db.f[db.col].type;
        if (printable(ch) && t != 'C')
        {
            if (t == 'L')
            {
                if (ch >= 'a' && ch <= 'z')
                    ch -= 32;
                if (ch != 'T' && ch != 'F' && ch != 'Y' && ch != 'N' && ch != '?' && ch != ' ')
                    return;
            }
            else if ((ch < '0' || ch > '9') && ch != ' ' &&
                     (t == 'D' || (ch != '-' && ch != '.' && ch != '+')))
                return;
        }
        if (ch == 8)
            db.pos = max(0, db.pos - 1);
        db.data[db.f[db.col].off + db.pos] = (u8)(printable(ch) ? ch : ' ');
        db.dirty = 1;
        if (printable(ch))
            db.pos = min(db.pos + 1, db.f[db.col].width - 1);
    }
    db_visible();
}
static void db_draw(void)
{
    int x = db.x, y = db.y, w = db.w, h = db.h, end = x + w - 1;
    rectangle_shadow(x, y, w, h);
    box_frame(x, y, w, h, 0x1f);
    text(x + 1, y, "[X] DBF Browser", 0x1f, end);
    fill(x + 1, y + 1, w - 2, h - 2, ' ', 0x17);
    for (int c = 0; c < db.fields; c++)
    {
        int xx = db_x(c) - db.left + x + 9;
        for (int j = 0; j < length(db.f[c].name); j++)
            if (xx + j >= x + 9 && xx + j < end)
                cell(xx + j, y + 1, db.f[c].name[j], 0x70);
    }
    for (int j = 0; j < db_rows() && (u32)(db.top + j) < db.count; j++)
    {
        int r = db.top + j;
        char b[16];
        *number(b, r + 1) = 0;
        text(x + 1, y + 2 + j, b, 0x1f, x + 9);
        u8 *p = db.data;
        if (r != db.row)
        {
            if (db_read(db.head + (u32)r * db.rec, db.scratch, db.rec))
            {
                db.msg = "Record read error.";
                continue;
            }
            p = db.scratch;
        }
        for (int c = 0; c < db.fields; c++)
        {
            int xx = db_x(c) - db.left + x + 9;
            for (int k = 0; k < db.f[c].width; k++)
                if (xx + k >= x + 9 && xx + k < end)
                    cell(xx + k, y + 2 + j, vga_char(p[db.f[c].off + k]),
                         r == db.row && c == db.col ? 0x70 : 0x17);
        }
    }
    char b[32], *p = number(b, db.count ? db.row + 1 : 0);
    *p++ = ' ';
    *p++ = '/';
    *p++ = ' ';
    *number(p, (int)db.count) = 0;
    text(x + 1, y + h - 2, b, 0x1f, end);
    text(x + 29, y + h - 2,
         db.msg        ? db.msg
         : db.readonly ? "Read-only (attributes or index)"
                       : "F2 Save  Ins Add  Tab Field",
         0x1f, end);
    for (int j = 1; j < h - 1; j++)
        cell(end, y + j, j == 1 ? 24 : j == h - 2 ? 25 : 176, 0x1f);
    for (int j = 9; j < w - 1; j++)
        cell(x + j, y + h - 1, j == 9 ? 27 : j == w - 2 ? 26 : 176, 0x1f);
    int cx = x + 9 + db_x(db.col) + db.pos - db.left, cy = y + 2 + db.row - db.top;
    s.caret = db.count && cx >= x + 9 && cx < end && cx < W && cy < H - 1 && db.row >= db.top &&
                      db.row < db.top + db_rows()
                  ? cy * W + cx
                  : NONE;
}
static void db_mouse(int x, int y, int pressed, int held, int wheel)
{
    if (db.drag)
    {
        if (!held)
        {
            db.drag = 0;
            return;
        }
        if (db.drag == 1)
        {
            db.x = clamp(x - db.dx, 0, W - 2);
            db.y = clamp(y - db.dy, 1, H - 2);
        }
        else
        {
            db.w = clamp(x - db.x + 1, 32, W);
            db.h = clamp(y - db.y + 1, 9, H - 2);
            db_visible();
        }
        return;
    }
    int a = x - db.x, b = y - db.y;
    if (y < 1 || y >= H - 1 || a < 0 || b < 0 || a >= db.w || b >= db.h)
        return;
    if (wheel)
        db.top = clamp(db.top - wheel, 0, max(0, (int)db.count - db_rows()));
    if (!pressed)
        return;
    if (!b)
    {
        if (a >= 1 && a <= 3)
        {
            if (!db_save())
                db.open = 0;
        }
        else
        {
            db.drag = 1;
            db.dx = a;
            db.dy = b;
        }
    }
    else if (a == db.w - 1 && b == db.h - 1)
        db.drag = 2;
    else if (a == db.w - 1)
        db.top = clamp(db.top + (b < db.h / 2 ? -1 : 1), 0, max(0, (int)db.count - db_rows()));
    else if (b == db.h - 1)
        db.left = clamp(db.left + (a < db.w / 2 ? -8 : 8), 0, max(0, db_x(db.fields) - db_cols()));
    else if (b >= 2 && b < 2 + db_rows() && (u32)(db.top + b - 2) < db.count && !db_save())
    {
        db_load(db.top + b - 2);
        for (int i = 0; i < db.fields; i++)
            if (a - 9 + db.left >= db_x(i) && a - 9 + db.left < db_x(i + 1))
            {
                db.col = i;
                db.pos = clamp(a - 9 + db.left - db_x(i), 0, db.f[i].width - 1);
                break;
            }
    }
}

#endif /* embedded or child DBF editor */
