/* EDIT.EXE owns its UTF-8 document and selection; clipboard is copied via ABI. */
static struct
{
    char path[GUI_PATH];
    u32 drive, media, last_tick;
    int saved_len, has_name, needs_create, attempted, saving;
#ifdef REDE_DYNAMIC_EDITOR
    uint64_t saved_revision;
#else
    u8 saved[CAP];
#endif
} document142;
static void edit_snapshot142(void)
{
    document142.saved_len = ed->len;
#ifdef REDE_DYNAMIC_EDITOR
    document142.saved_revision = ed->large.revision;
#else
    for (int i = 0; i < ed->len; i++)
        document142.saved[i] = ed->doc[i];
#endif
}
static int edit_changed142(void)
{
#ifdef REDE_DYNAMIC_EDITOR
    return document142.needs_create || ed->large.revision != document142.saved_revision;
#else
    return document142.needs_create || ed->len != document142.saved_len ||
           !fmt_equal(ed->doc, (const char *)document142.saved, ed->len);
#endif
}
static u8 *edit_buffer143(u32 n)
{
#ifdef REDE_DYNAMIC_EDITOR
    if (n > TEXT143_MAX || !text_reserve143(&ed->large, (int)n))
        return 0;
    return ed->large.data;
#else
    return n <= CAP ? ed->doc : 0;
#endif
}
static void edit_loaded143(u32 n)
{
    ed->len = (int)n;
#ifdef REDE_DYNAMIC_EDITOR
    ed->large.len = ed->large.gap = (int)n;
    text_index143(&ed->large, 0, 0, 0, UTF59_CUSTOM);
#endif
}
static u8 *edit_flat143(void)
{
#ifdef REDE_DYNAMIC_EDITOR
    return text_flat143(&ed->large);
#else
    return ed->doc;
#endif
}
static void edit_name142(rede_gui *r)
{
    document142.drive = r->drive;
    document142.media = r->media;
    dos_copy(document142.path, r->path);
    document142.has_name = !!r->path[0];
    edit_snapshot142();
}
struct edit_lookup142
{
    const char *name;
    int found;
};
static void edit_lookup142(void *ctx, const char *name, u8 attr, u16 created, u16 modified,
                           u32 size)
{
    (void)attr;
    (void)created;
    (void)modified;
    (void)size;
    struct edit_lookup142 *q = ctx;
    if (fmt_equal((const u8 *)name, q->name, 11))
        q->found = 1;
}
static int edit_open141(rede_gui *r)
{
    int n = length(r->path);
    if (n && n < 3)
        return 0;
    if (n && !dos_eq(r->path + n - 3, "PRG") && !dos_eq(r->path + n - 3, "WFM") && !dos_eq(r->path + n - 3, "TXT") && !dos_eq(r->path + n - 3, "RPT"))
        return 0;
    new_doc();
    if (!ed->open)
        return 0;
    ed->prg = !n || dos_eq(r->path + n - 3, "PRG") || dos_eq(r->path + n - 3, "WFM");
#ifdef REDE_DYNAMIC_EDITOR
    if (ed->prg)
    {
        root266(&ed->large.sources,r->drive,r->media,r->path);
        if (!n && r->cwd_c[0])
        {
            unsigned pos=3;
            char *root=ed->large.sources.root;
            if (pp_fat_display218(root,&pos,r->cwd_c))
                pp_cat218(root,&pos,"/<editor>",9);
        }
    }
#endif
    ed->x = 6 + (int)((r->id - 1) % 5) * 3;
    ed->y = 2 + (int)((r->id - 1) % 5);
    ed->w = 65;
    ed->h = 19;
    if (!n)
    {
        edit_loaded143(0);
        edit_name142(r);
        return 1;
    }
    if (r->drive == 'D')
    {
        rede_cd56 q;
        if (!cd_request56(&q, r->path) || RedeCdStat(&q) || (q.attr & 16))
            return 0;
        u8 *buf = edit_buffer143(q.size);
        if (q.size && !buf)
        {
            r->search_result = -1;
            return 0;
        }
        for (u32 at = 0; at < q.size;)
        {
            q.offset = at;
            q.length = (u32)min((int)(q.size - at), 4096);
            q.buffer = (u32)(uintptr_t)(buf + at);
            if (RedeCdRead(&q) || q.result != q.length)
                return 0;
            at += q.result;
        }
        edit_loaded143(q.size);
        edit_name142(r);
        return 1;
    }
    fat32 *fs = &dos_fs;
    if (r->drive == 'E')
    {
        if (shell_mount_drive69(&dos_usb69, &dos.capacity, 'E') || dos_usb69.fat != r->media)
            return 0;
        fs = &dos_usb69;
    }
    else if (r->drive != 'C' || dos_mount())
        return 0;
    fatfile f;
    u32 got = 0;
    if (fat_open(fs, r->path, &f))
    {
        /* EDIT new.prg from DOS: only create on Save, and only if a successful
   * parent listing proves there is no existing file (not a read error). */
        if (n < 11 || !fs->write)
            return 0;
        char parent[DOS_LINE];
        dos_copy(parent, r->path);
        parent[n > 11 ? n - 12 : 0] = 0;
        struct edit_lookup142 q = {r->path + n - 11, 0};
        if (fat_list130(fs, parent, edit_lookup142, &q) || q.found)
            return 0;
        edit_name142(r);
        document142.needs_create = 1;
        return 1;
    }
    u8 *buf = edit_buffer143(f.size);
    if (f.size && !buf)
    {
        r->search_result = -1;
        return 0;
    }
    if (f.size && (fat_read(&f, buf, f.size, &got) || got != f.size))
        return 0;
    edit_loaded143(got);
    edit_name142(r);
    return 1;
}
/* A same-directory temporary file preserves the original on write failure.
 * FAT rename is not power-failure atomic; retain temp on uncertain commit. */
static int edit_save142(rede_gui *r)
{
    int as = r->op == GUI_SAVE_AS;
    const char *path = as ? r->path : document142.path;
    u32 drive = as ? r->drive : document142.drive, media = as ? r->media : document142.media;
    if (!as && (!document142.has_name || drive == 'D'))
        return 2;
    if (!as && !edit_changed142())
        return 0;
    if (document142.saving)
        return -1;
    if (s.modal)
        return as ? -1 : 3;
    /* Coalesce key repeats without sleeping. A changed document within the
  * cooldown is queued by the shell and retried on periodic events. */
    if (!as && r->field != GUI_SAVE_SWITCH220 && document142.attempted && (u32)(r->tick - document142.last_tick) < 35u)
        return 3;
    int n = length(path);
    if (n < 11 || n >= DOS_LINE || (drive != 'C' && drive != 'E'))
        return -1;
    if (!dos_eq(path + n - 3, "PRG") && !dos_eq(path + n - 3, "WFM") && !dos_eq(path + n - 3, "TXT") && !dos_eq(path + n - 3, "RPT"))
        return -1;
    fat32 *fs = &dos_fs;
    if (drive == 'E')
    {
        if (shell_mount_drive69(&dos_usb69, &dos.capacity, 'E') || dos_usb69.fat != media)
            return -1;
        fs = &dos_usb69;
    }
    else if (dos_mount())
        return -1;
    if (!fs->write)
        return -1;
    u8 attr = 0;
    int exists = !fat_dos_attr(fs, path, 0, 0, &attr);
    if (exists && !as && document142.needs_create)
        return 2;
    if (exists && ((attr & 0x19) || (as && !r->field)))
        return -1;
    char temp[DOS_LINE];
    dos_copy(temp, path);
    char *name = temp + n - 11;
    document142.saving = 1;
    document142.attempted = 1;
    document142.last_tick = r->tick;
    fatfile f;
    int created = 0;
    for (unsigned i = 0; i < 256; i++)
    {
        static const char hex[] = "0123456789ABCDEF";
        for (int j = 0; j < 11; j++)
            name[j] = "EDTMP000TMP"[j];
        name[6] = hex[i >> 4];
        name[7] = hex[i & 15];
        if (!fat_create(fs, temp, &f))
        {
            created = 1;
            break;
        }
        if (!fs->write)
            break;
    }
    if (!created)
    {
        document142.saving = 0;
        return -1;
    }
    u32 done = 0;
    if (fat_write_extend(&f, edit_flat143(), (u32)ed->len, &done) || done != (u32)ed->len)
    {
        (void)fat_delete(fs, temp);
        document142.saving = 0;
        return -1;
    }
    if (fat_rename117(fs, temp, path, exists))
    {
        document142.saving = 0;
        return -1;
    }
    if (as)
    {
        dos_copy(document142.path, path);
        document142.drive = drive;
        document142.media = media;
        document142.has_name = 1;
        ed->prg = dos_eq(path + n - 3, "PRG") || dos_eq(path + n - 3, "WFM");
#ifdef REDE_DYNAMIC_EDITOR
        root266(&ed->large.sources,drive,media,ed->prg ? path : "");
        if (!ed->prg) ed->large.sources.root[0]=0;
        text_index143(&ed->large,0,0,0,UTF59_CUSTOM);
#endif
    }
    document142.needs_create = 0;
    edit_snapshot142();
    document142.saving = 0;
    r->drive = drive;
    r->media = media;
    dos_copy(r->path, document142.path);
    return 1;
}
static int edit_find141(const char *term)
{
    int n = length(term);
    if (!n || n > 127)
        return -1;
    u8 encoded[127 * 4];
    int k = 0;
    for (int i = 0; i < n; i++)
        k += utf59_encode((u8)term[i], encoded + k);
    if (!k)
        return -1;
    int start = ed->pos;
    for (int pass = 0; pass < 2; pass++)
    {
        int lo = pass ? 0 : start, hi = pass ? start : ed->len;

#ifdef REDE_DYNAMIC_EDITOR
        int prefix[127 * 4];
        prefix[0] = 0;
        for (int i = 1, j = 0; i < k; i++)
        {
            while (j && encoded[i] != encoded[j])
                j = prefix[j - 1];
            if (encoded[i] == encoded[j])
                j++;
            prefix[i] = j;
        }
        for (int i = lo, j = 0; i < ed->len && (i < hi || i - hi < k - 1); i++)
        {
            u8 c = doc_byte143(i);
            while (j && encoded[j] != c)
                j = prefix[j - 1];
            if (encoded[j] == c)
                j++;
            if (j == k)
            {
                int a = i - k + 1;
                if (a < hi)
                {
                    ed->anchor = a;
                    ed->pos = i + 1;
                    visible();
                    return 1;
                }
                break;
            }
        }
#else
        for (int i = lo; i < hi && i + k <= ed->len; i++)
            if (fmt_equal(ed->doc + i, (const char *)encoded, k))
            {
                ed->anchor = i;
                ed->pos = i + k;
                visible();
                return 1;
            }
#endif
    }
    return 0;
}
/* Per EDIT.EXE instance, preserving exact pre-zoom bounds. */
static struct
{
    int maximized, x, y, w, h, tracking, moved, candidate, px, py;
    u32 tick, serial;
} edit_zoom151;
static void edit_zoom_toggle151(void)
{
    if (edit_zoom151.maximized)
    {
        geometry(edit_zoom151.x, edit_zoom151.y, edit_zoom151.w, edit_zoom151.h);
        edit_zoom151.maximized = 0;
    }
    else
    {
        edit_zoom151.x = ed->x;
        edit_zoom151.y = ed->y;
        edit_zoom151.w = ed->w;
        edit_zoom151.h = ed->h;
        geometry(0, 1, W, H - 2);
        edit_zoom151.maximized = 1;
    }
}
static void edit_action141(int op)
{
    if (s.modal)
        return;
    s.context = 0;
    s.focus = F_EDITOR;
    switch (op)
    {
    case GUI_ED_CLOSE:
        if (edit_changed142())
            open_modal(M_CLOSE);
        else
            close_doc();
        break;
    case GUI_ED_CUT:
    case GUI_ED_COPY:
        if (selection())
        {
#ifdef REDE_DYNAMIC_EDITOR
            if (!RedeClipboardSet(edit_flat143() + lo(), (u32)(hi() - lo())))
            {
                open_modal(M_MEMORY143);
                break;
            }
            if (op == GUI_ED_CUT)
                erase();
#else
            s.cliplen = hi() - lo();
            for (int i = 0; i < s.cliplen; i++)
                s.clip[i] = ed->doc[lo() + i];
            if (op == GUI_ED_CUT)
                erase();
#endif
        }
        break;
    case GUI_ED_PASTE:
#ifdef REDE_DYNAMIC_EDITOR
    {
        u32 n = RedeClipboardSize();
        if (!n)
            break;
        u8 *p = n <= TEXT143_MAX ? TEXT143_ALLOC(n) : 0;
        if (!p)
        {
            open_modal(M_MEMORY143);
            break;
        }
        if (RedeClipboardGet(p, n))
            insert(p, (int)n);
        else
            open_modal(M_MEMORY143);
        TEXT143_FREE(p);
    }
    break;
    case GUI_ED_UNDO:
        undo143(0);
        break;
    case GUI_ED_REDO:
        undo143(1);
        break;
#else
        if (s.cliplen)
            insert(s.clip, s.cliplen);
        break;
#endif
    case GUI_ED_ALL:
        ed->anchor = 0;
        ed->pos = ed->len;
        visible();
        break;
    case GUI_ED_MOVE:
        if (!edit_zoom151.maximized)
            s.kmode = DR_MOVE;
        break;
    case GUI_ED_SIZE:
        if (!edit_zoom151.maximized)
            s.kmode = DR_SIZE;
        break;
    default:
        break;
    }
}
static void edit_context_action141(int row)
{
    static const int ops[] = {GUI_ED_CUT, GUI_ED_COPY, GUI_ED_PASTE, GUI_ED_ALL};
    if (row >= 0 && row < 4)
        edit_action141(ops[row]);
}
static void edit_key141(u32 scan, u32 ch, u32 flags)
{
    edit_zoom151.candidate = 0;
    if (s.modal)
    {
        if (s.modal != M_CLOSE)
        {
            if (ch == 27 || ch == 13 || ch == ' ')
                modal_accept(0);
            return;
        }
        if (ch == 27 || ch == 'n' || ch == 'N')
            modal_accept(1);
        else if (ch == 'y' || ch == 'Y' || ch == 'j' || ch == 'J')
            modal_accept(0);
        else if (ch == 9 || scan == 0x4b || scan == 0x4d)
            s.modalbutton ^= 1;
        else if (ch == 13 || ch == ' ')
            modal_accept(s.modalbutton);
        return;
    }
    if (s.context)
    {
        if (ch == 27 || scan == 0x44)
        {
            s.context = 0;
            return;
        }
        if (scan == 0x48 || scan == 0x50)
        {
            s.ctxrow = (s.ctxrow + (scan == 0x48 ? 3 : 1)) % 4;
            return;
        }
        if (ch == 13 || ch == ' ')
        {
            edit_context_action141(s.ctxrow);
            return;
        }
    }
    if (s.kmode)
    {
        if (ch == 27 || ch == 13)
        {
            s.kmode = 0;
            return;
        }
        int dx = (scan == 0x4d) - (scan == 0x4b), dy = (scan == 0x50) - (scan == 0x48);
        if (!ch && (dx || dy))
        {
            if (s.kmode == DR_MOVE)
                geometry(ed->x + dx, ed->y + dy, ed->w, ed->h);
            else
                geometry(ed->x, ed->y, ed->w + dx, ed->h + dy);
        }
        return;
    }
#ifdef REDE_DYNAMIC_EDITOR
    if (ed->prg && (ch==18 || ((flags&32u) && scan==0x13)))
    {
        clear_includes266(&ed->large.sources);
        text_index143(&ed->large,0,0,0,UTF59_CUSTOM);
        return;
    }
#endif
    if (scan == 0x3b)
    {
        gui_child_topic = 5;
        return;
    }
    if (scan == 0x3e)
    {
        edit_action141(GUI_ED_CLOSE);
        return;
    }
    if (scan == 0x3f)
    {
        edit_action141(GUI_ED_MOVE);
        return;
    }
    if (scan == 0x40)
    {
        edit_action141(GUI_ED_SIZE);
        return;
    }
    if (scan == 0x57)
    {
        ed->show_eol = !ed->show_eol;
        clamp_scroll();
        return;
    }
 #ifdef REDE_DYNAMIC_EDITOR
    if (ch == 26 || ch == 25)
    {
        edit_action141(ch == 26 ? GUI_ED_UNDO : GUI_ED_REDO);
        return;
    }
#endif
    if (!s.context && scan == 0x52 && (flags & (0x20u | 8u)))
    {
        edit_action141(flags & 0x20u ? GUI_ED_COPY : GUI_ED_PASTE);
        return;
    }
    if (ch == 1 || ch == 3 || ch == 24 || ch == 22)
    {
        edit_action141(ch == 1    ? GUI_ED_ALL
                       : ch == 3  ? GUI_ED_COPY
                       : ch == 24 ? GUI_ED_CUT
                                  : GUI_ED_PASTE);
        return;
    }
    if (s.context)
        return;
    if (ch == 27)
    {
        ed->anchor = ed->pos;
        return;
    }
    if (ch == 8)
    {
        if (selection())
            erase();
        else if (ed->pos > 0)
            remove_range(doc_prev(ed->pos), ed->pos);
        return;
    }
    if (ch == 13 || ch == 10)
    {
        insert_char('\n');
        return;
    }
    if (ch == 9)
    {
        static const u8 spaces[4] = {' ', ' ', ' ', ' '};
        insert(spaces, 4);
        return;
    }
    if (ch >= 32 && ch != 127 && ch <= 0x10ffffu)
    {
        unsigned u = utf59_key(ch);
        if (u >= 32 && !(u >= 127 && u < 160))
        {
            insert_char(u);
            return;
        }
    }
    if (scan == 0x53)
    {
        if (selection())
            erase();
        else if (ed->pos < ed->len)
            remove_range(ed->pos, doc_next(ed->pos));
    }
    else if (scan == 0x4b)
        setpos(!(flags & 8u) && selection() ? lo() : doc_prev(ed->pos), (flags & 8u) != 0);
    else if (scan == 0x4d)
        setpos(!(flags & 8u) && selection() ? hi() : doc_next(ed->pos), (flags & 8u) != 0);
    else if (scan == 0x47)
        setpos(line_start(ed->pos), (flags & 8u) != 0);
    else if (scan == 0x4f)
        setpos(line_end(ed->pos), (flags & 8u) != 0);
    else if (scan == 0x48)
        vertical(-1, (flags & 8u) != 0);
    else if (scan == 0x50)
        vertical(1, (flags & 8u) != 0);
    else if (scan == 0x49)
        vertical(-(ed->h - 2), (flags & 8u) != 0);
    else if (scan == 0x51)
        vertical(ed->h - 2, (flags & 8u) != 0);
}
static void edit_mouse141(rede_gui *r)
{
    int x = r->x, y = r->y, pressed = r->pressed, held = r->held, wheel = r->wheel,
        right = r->right;
    int dx = x * 8 - s.mx, dy = y * 16 - s.my;
    s.mx = x * 8;
    s.my = y * 16;
    if (s.modal || s.context || right || wheel)
    {
        edit_zoom151.candidate = 0;
        edit_zoom151.tracking = 0;
    }
    if (edit_zoom151.tracking)
    {
        if (x != edit_zoom151.px || y != edit_zoom151.py)
            edit_zoom151.moved = 1;
        if (!held)
        {
            edit_zoom151.candidate =
                !edit_zoom151.moved && (u32)(r->tick - edit_zoom151.tick) <= 50u;
            edit_zoom151.tracking = 0;
        }
    }

    if (s.modal)
    {
        if (s.drag == DR_DIALOG)
        {
            if (!held)
            {
                s.drag = DR_NONE;
                return;
            }
            s.dragx = clamp(s.dragx + dx, 0, (W - DIALOG_W) * 8);
            s.dragy = clamp(s.dragy + dy, 16, (H - 1 - DIALOG_H) * 16);
            s.modalx = s.dragx / 8;
            s.modaly = s.dragy / 16;
            return;
        }
        int result = button_mouse(modal_hit(x, y), pressed, held);
        if (result >= 0)
        {
            modal_accept(result);
            return;
        }
        if (pressed && y == s.modaly && x >= s.modalx && x < s.modalx + DIALOG_W)
        {
            s.drag = DR_DIALOG;
            s.dragx = s.modalx * 8;
            s.dragy = s.modaly * 16;
        }
        return;
    }
    if (s.context)
    {
        int rx = x - s.ctxx, ry = y - s.ctxy;
        if (rx >= 1 && rx < CTX_W - 1 && ry >= 1 && ry <= 4)
        {
            s.ctxrow = ry - 1;
            if (pressed)
                edit_context_action141(s.ctxrow);
            if (!right)
                return;
        }
        if (pressed || right)
        {
            s.context = 0;
            if (!right)
                return;
        }
        else
            return;
    }
    if (wheel && !s.drag && !pressed && !right)
    {
        TScrollBar b = scrollbar(1);
        scroll_to(&b, b.offset - clamp(wheel, -127, 127) * WHEEL_LINES);
        return;
    }
    if (s.drag)
    {
        if (!held)
        {
            s.drag = 0;
            return;
        }
        if (s.drag == DR_VSCROLL || s.drag == DR_HSCROLL)
        {
            scrollbar_drag(x, y);
            return;
        }
        if (s.drag == DR_MOVE)
        {
            if (edit_zoom151.maximized)
                return;
            s.dragx = clamp(s.dragx + dx, 0, (W-2) * 8);
            s.dragy = clamp(s.dragy + dy, 16, (H-2) * 16);
            geometry(s.dragx / 8, s.dragy / 16, ed->w, ed->h);
        }
        else if (s.drag == DR_SIZE)
        {
            s.dragx = clamp(s.dragx + dx, MINW * 8, W * 8);
            s.dragy = clamp(s.dragy + dy, MINH * 16, (H-2) * 16);
            geometry(ed->x, ed->y, s.dragx / 8, s.dragy / 16);
        }
        else if (s.drag == DR_SELECT)
        {
            if (y <= ed->y && ed->top > 0)
                ed->top--;
            if (y >= ed->y + ed->h - 1 && line_index(ed->top + ed->h - 2) >= 0)
                ed->top++;
            if (x <= ed->x && ed->left > 0)
                ed->left--;
            if (x >= ed->x + ed->w - 1 && ed->left < ed->len)
                ed->left++;
            setpos(mouse_pos(x, y), 1);
        }
        return;
    }
    if (y < 1 || y >= H - 1 || x < ed->x || x >= ed->x + ed->w || y < ed->y || y >= ed->y + ed->h)
        return;
    if (right)
    {
        context_open(x, y);
        return;
    }
    if (!pressed)
        return;
    s.kmode = 0;
    s.focus = F_EDITOR;
    if (y != ed->y)
        edit_zoom151.candidate = 0;
    if (y == ed->y)
    {
        if (x >= ed->x + 1 && x <= ed->x + 3)
        {
            edit_zoom151.candidate = 0;
            edit_action141(GUI_ED_CLOSE);
        }
        else
        {
            if (edit_zoom151.candidate && x == edit_zoom151.px && y == edit_zoom151.py &&
                (u32)((u32)r->field - edit_zoom151.serial) == 1u &&
                (u32)(r->tick - edit_zoom151.tick) <= 50u)
            {
                edit_zoom151.candidate = 0;
                edit_zoom_toggle151();
                return;
            }
            edit_zoom151.candidate = 0;
            edit_zoom151.tracking = 1;
            edit_zoom151.moved = 0;
            edit_zoom151.px = x;
            edit_zoom151.py = y;
            edit_zoom151.tick = r->tick;
            edit_zoom151.serial = (u32)r->field;
            s.drag = DR_MOVE;
            s.dragx = ed->x * 8;
            s.dragy = ed->y * 16;
        }
    }
    else if (x == ed->x + ed->w - 1 && y == ed->y + ed->h - 1)
    {
        if (edit_zoom151.maximized)
            return;
        s.drag = DR_SIZE;
        s.dragx = ed->w * 8;
        s.dragy = ed->h * 16;
    }
    else if (scrollbar_press(x, y, 1) || scrollbar_press(x, y, 0))
        return;
    else if (x > ed->x && x < ed->x + ed->w - 1 && y > ed->y && y < ed->y + ed->h - 1)
    {
        setpos(mouse_pos(x, y), 0);
        s.drag = DR_SELECT;
    }
}

static void edit_title142(void)
{
    char title[48] = " Editor - ";
    char name[32] = "Untitled";
    if (document142.has_name)
    {
        int n = length(document142.path);
        if (document142.drive == 'D')
        {
            const char *p = document142.path;
            for (const char *q = p; *q; q++)
                if (*q == '/' || *q == '\\')
                    p = q + 1;
            int j = 0;
            while (p[j] && j < 24)
            {
                name[j] = p[j];
                j++;
            }
            name[j] = 0;
        }
        else if (n >= 11)
            of_name(name, document142.path + n - 11);
    }
    char *p = of_copy(title + length(title), name);
    if (edit_changed142())
        *p++ = '*';
    *p++ = ' ';
    *p = 0;
    int start = ed->x + max(5, (ed->w - length(title)) / 2);
    text(start, ed->y, title, 0x1f, ed->x + ed->w - 1);
}
