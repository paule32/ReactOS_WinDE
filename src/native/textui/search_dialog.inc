/* Stage 140: modeless search UI. A target is a window generation or a GUI
 * process ID, never a pointer crossing an address-space boundary. */
#define SEARCH_W 52
#define SEARCH_H 9
static struct
{
    int open, focus, x, y, drag, dx, dy, field, nfields, editor, pending, drop, top, pos, capture;
    u32 generation, id;
    char term[128], fields[128][12];
} search140;
static u32 editor_generation140[MAX_WINDOWS];
static void open_modal(int kind);
static void button(int, int, int, const char *, int, int);
static void raise_editor(int slot);
static void search_cancel140(void);
static void search_close140(void)
{
    search_cancel140();
    search140.open = search140.focus = search140.drag = search140.drop = 0;
    search140.capture = NONE;
}
static int search_slot140(void)
{
    for (unsigned i = 0; i < GUI_LIMIT; i++)
        if (gui_views[i].id && gui_views[i].id == search140.id &&
            (gui_views[i].kind == GUI_TABLE || gui_views[i].kind == GUI_EDIT))
            return (int)i;
    return NONE;
}
static void search_cancel140(void)
{
    if (search140.pending)
    {
        int slot = search_slot140();
        search140.pending = 0;
        if (slot >= 0)
        {
            gui_begin(slot, GUI_FIND_CANCEL);
            (void)gui_reply(slot);
        }
    }
}
static void search_show140(u32 target)
{
    search_cancel140();
    search140.drop = 0;
    int slot = NONE;
    for (unsigned i = 0; i < GUI_LIMIT; i++)
        if (target && gui_views[i].id == target &&
            (gui_views[i].kind == GUI_TABLE || gui_views[i].kind == GUI_EDIT))
            slot = (int)i;
    if (target && slot < 0)
    {
        open_modal(M_SEARCH_TARGET);
        return;
    }
 #ifdef REDE_EDIT_EXTERNAL
    if (slot < 0)
    {
        open_modal(M_SEARCH_TARGET);
        return;
    }
#else
    if (slot < 0 && !ed->open)
    {
        open_modal(M_SEARCH_TARGET);
        return;
    }
#endif
    search140.open = search140.focus = 1;
    search140.drag = 0;
    search140.capture = NONE;
    search140.pos = length(search140.term);
    search140.x = 14;
    search140.y = 7;
    search140.id = 0;
    search140.nfields = 0;
    search140.field = 0;
    search140.editor = s.active;
    search140.generation = s.active >= 0 ? editor_generation140[s.active] : 0;
    if (slot >= 0)
    {
        search140.id = target;
        if (gui_views[slot].kind == GUI_EDIT)
        {
            gui_raise(slot);
            return;
        }
        gui_begin(slot, GUI_FIELDS);
        if (!gui_reply(slot) || gui_request.field_count < 1 || gui_request.field_count > 128)
        {
            search_close140();
            open_modal(M_SEARCH_TARGET);
            return;
        }
        search140.nfields = gui_request.field_count;
        search140.field = clamp(gui_request.field, 0, search140.nfields - 1);
        for (int i = 0; i < search140.nfields; i++)
        {
            for (int j = 0; j < 11; j++)
                search140.fields[i][j] = gui_request.fields[i][j];
            search140.fields[i][11] = 0;
        }
        gui_raise(slot);
    }
}
static void search_result140(int slot, int rc)
{
    if (!rc || gui_request.search_result < 0)
    {
        search140.pending = 0;
        open_modal(M_SEARCH_IO);
        return;
    }
    if (gui_request.search_result == 2)
    {
        search140.pending = 1;
        return;
    }
    search140.pending = 0;
    if (!gui_request.search_result)
    {
        open_modal(gui_views[slot].kind == GUI_EDIT ? M_SEARCH_TEXT : M_SEARCH_RECORD);
        return;
    }
    gui_raise(slot);
    search140.focus = 0;
}
static void search_tick140(void)
{
    if (!search140.pending)
        return;
    int slot = search_slot140();
    if (slot < 0)
    {
        search140.pending = 0;
        open_modal(M_SEARCH_TARGET);
        s.dirty = 1;
        return;
    }
    gui_begin(slot, GUI_FIND_MORE);
    int ok = gui_reply(slot);
    search_result140(slot, ok);
    s.dirty = 1;
}
static void search_run140(void)
{
    search_cancel140();
    search140.drop = 0;
    int n = length(search140.term);
    if (!n)
    {
        open_modal(M_SEARCH_EMPTY);
        return;
    }
    if (search140.id)
    {
        int slot = search_slot140();
        if (slot < 0)
        {
            open_modal(M_SEARCH_TARGET);
            return;
        }
        gui_begin(slot, GUI_FIND);
        gui_request.field = search140.field;
        for (int i = 0; i <= n; i++)
            gui_request.path[i] = search140.term[i];
        int ok = gui_reply(slot);
        search_result140(slot, ok);
        return;
    }
 #ifdef REDE_EDIT_EXTERNAL
    open_modal(M_SEARCH_TARGET);
 #else
    int slot = search140.editor;
    if (slot < 0 || slot >= MAX_WINDOWS || !s.windows[slot].open ||
        editor_generation140[slot] != search140.generation)
    {
        open_modal(M_SEARCH_TARGET);
        return;
    }
    u8 term[sizeof search140.term * 4];
    int size = 0;
    for (int i = 0; i < n; i++)
        size += utf59_encode((u8)search140.term[i], term + size);
    struct editor_state *v = &s.windows[slot];
    int start = v->pos;
    for (int pass = 0; pass < 2; pass++)
    {
        int lo = pass ? 0 : start, hi = pass ? start : v->len;
        for (int i = lo; i < hi && i + size <= v->len; i++)
            if (size && fmt_equal(v->doc + i, (const char *)term, size))
            {
                raise_editor(slot);
                ed->anchor = i;
                ed->pos = i + size;
                visible();
                search140.focus = 0;
                return;
            }
    }
    open_modal(M_SEARCH_TEXT);
 #endif
}
static void search_key140(u32 scan, u32 ch)
{
    int n = length(search140.term);
    if (ch == 27)
    {
        if (search140.drop)
        {
            search140.drop = 0;
            return;
        }
        search_close140();
        return;
    }
    if (search140.pending)
    {
        if (ch == 13)
            search_cancel140();
        return;
    }
    if (search140.drop && ch == 13)
    {
        search140.drop = 0;
        return;
    }
    if (ch == 13)
    {
        search_run140();
        return;
    }
    if (search140.nfields && (scan == 0x48 || scan == 0x50 || ch == 9))
    {
        search140.field =
            (search140.field + search140.nfields + (scan == 0x48 ? -1 : 1)) % search140.nfields;
        search140.top = clamp(search140.field - 3, 0, max(0, search140.nfields - 5));
        return;
    }
    if (scan == 0x4b)
    {
        search140.pos = max(0, search140.pos - 1);
        return;
    }
    if (scan == 0x4d)
    {
        search140.pos = min(n, search140.pos + 1);
        return;
    }
    if (scan == 0x47)
    {
        search140.pos = 0;
        return;
    }
    if (scan == 0x4f)
    {
        search140.pos = n;
        return;
    }
    if (ch == 8 || scan == 0x53)
    {
        if (ch == 8)
        {
            if (!search140.pos)
                return;
            search140.pos--;
        }
        if (search140.pos < n)
            for (int i = search140.pos; i < n; i++)
                search140.term[i] = search140.term[i + 1];
    }
    else if (printable(ch) && n < (int)sizeof(search140.term) - 1)
    {
        for (int i = n; i >= search140.pos; i--)
            search140.term[i + 1] = search140.term[i];
        search140.term[search140.pos++] = (char)ch;
    }
}
static int search_hit_button140(int a, int b)
{
    if (b != 6)
        return NONE;
    for (int i = 0; i < 4; i++)
    {
        int left = 3 + 12 * i;
        if (a >= left && a < left + 10)
            return i;
    }
    return NONE;
}
static void search_button140(int id)
{
    if (id == 0)
        search_run140();
    else if (id == 1 || id == 3)
        search_close140();
    else if (id == 2)
    {
        search_cancel140();
        search140.focus = 0;
        gui_help(4);
    }
}
static int search_mouse140(int x, int y, int pressed, int held, int wheel)
{
    if (!search140.open)
        return 0;
    if (search140.capture >= 0)
    {
        int hit = search_hit_button140(x - search140.x, y - search140.y), old = search140.capture;
        if (hit != old)
        {
            search140.capture = NONE;
            return 1;
        }
        if (!held)
        {
            search140.capture = NONE;
            search_button140(old);
        }
        return 1;
    }
    if (search140.drop)
    {
        int a = x - search140.x, b = y - search140.y;
        if (wheel)
        {
            search140.top = clamp(search140.top - wheel, 0, max(0, search140.nfields - 5));
            return 1;
        }
        if (pressed)
        {
            if (a >= 16 && a < SEARCH_W - 2 && b >= 5 &&
                b < 5 + min(5, search140.nfields - search140.top))
                search140.field = search140.top + b - 5;
            search140.drop = 0;
            return 1;
        }
    }
    if (search140.drag)
    {
        if (!held)
        {
            search140.drag = 0;
            return 1;
        }
        search140.x = clamp(x - search140.dx, 2 - SEARCH_W, W - 2);
        search140.y = clamp(y - search140.dy, 1, H - 2);
        return 1;
    }
    int a = x - search140.x, b = y - search140.y;
    if (y < 1 || y >= H - 1 || a < 0 || a >= SEARCH_W || b < 0 || b >= SEARCH_H)
    {
        if (pressed)
        {
            search140.focus = 0;
            search_cancel140();
        }
        return 0;
    }
    if (wheel && search140.nfields)
    {
        search140.field = clamp(search140.field - wheel, 0, search140.nfields - 1);
        return 1;
    }
    if (!pressed)
        return 1;
    search140.focus = 1;
    if (!b)
    {
        if (a >= 1 && a <= 3)
            search_close140();
        else
        {
            search140.drag = 1;
            search140.dx = a;
            search140.dy = b;
        }
    }
    else if (b == 2)
    {
        int off = max(0, search140.pos - SEARCH_W + 6);
        search140.pos = clamp(a - 2 + off, 0, length(search140.term));
    }
    else if (b == 4 && search140.nfields)
    {
        search_cancel140();
        search140.y = min(search140.y, H - 11);
        search140.drop = 1;
        search140.top = clamp(search140.field, 0, max(0, search140.nfields - 5));
    }
    else if (b == 6)
        search140.capture = search_hit_button140(a, b);
    return 1;
}
static void search_draw140(void)
{
    if (!search140.open)
        return;
    int x = search140.x, y = search140.y, e = x + SEARCH_W - 1,
        off = max(0, search140.pos - SEARCH_W + 6);
    int old = work_clip;
    work_clip = 1;
    rectangle_shadow(x, y, SEARCH_W, SEARCH_H);
    box_frame(x, y, SEARCH_W, SEARCH_H, 0x70);
    text(x + 1, y, "[x]", 0x70, e);
    text(x + 20, y, search140.nfields ? " Search Records " : " Search ", 0x70, e);
    text(x + 2, y + 1, "Search Text:", 0x70, e);
    fill(x + 2, y + 2, SEARCH_W - 4, 1, ' ', 0x1f);
    text(x + 2, y + 2, search140.term + off, 0x1f, e - 1);
    if (search140.nfields)
    {
        text(x + 2, y + 4, "Table Field:", 0x70, e);
        fill(x + 16, y + 4, SEARCH_W - 18, 1, ' ', 0x1f);
        text(x + 16, y + 4, search140.fields[search140.field], 0x1f, e - 3);
        cell(e - 2, y + 4, 30, 0x1f);
        cell(e - 1, y + 4, 31, 0x1f);
    }
    if (search140.pending)
        text(x + 2, y + 5, "Searching records... Esc cancels.", 0x70, e);
    int oldcap = s.button_capture;
    s.button_capture = search140.capture;
    button(x + 3, y + 6, 10, "[ Search ]", 0, 0x70);
    button(x + 15, y + 6, 10, "[ Cancel ]", 1, 0x70);
    button(x + 27, y + 6, 10, "[ Help ]", 2, 0x70);
    button(x + 39, y + 6, 10, "[ Close ]", 3, 0x70);
    s.button_capture = oldcap;
    if (search140.drop)
    {
        int rows = min(5, search140.nfields - search140.top);
        for (int i = 0; i < rows; i++)
        {
            int a = search140.top + i == search140.field ? 0x2f : 0x1f;
            fill(x + 16, y + 5 + i, SEARCH_W - 18, 1, ' ', a);
            text(x + 17, y + 5 + i, search140.fields[search140.top + i], a, e - 1);
        }
    }
    if (search140.focus)
    {
        int cx = x + 2 + search140.pos - off, cy = y + 2;
        s.caret = cx >= 0 && cx < W && cy >= 1 && cy < H - 1 ? cy * W + cx : NONE;
    }
    work_clip = old;
}
