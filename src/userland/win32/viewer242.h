static void dispatch(int, int, int, int, unsigned);
static void open_viewer_path350(const char *path)
{
    if (!*path)
    {
        status("Select a DBF file first.");
        return;
    }
    if (children[VIEWER].state)
    {
        if (equal(viewer.path, path))
        {
            reveal(VIEWER);
            return;
        }
        if (viewer.dirty)
        {
            reveal(VIEWER);
            status("Apply or discard the current record first.");
            return;
        }
        close_child(VIEWER);
    }
    if (children[DESIGN].state && equal(opened241[2].path, path))
    {
        if (table.dirty)
        {
            reveal(DESIGN);
            status("Save or close the designer first.");
            return;
        }
        close_child(DESIGN);
    }
    if (!read_db242(&db242, path))
        return;
    copy(viewer.path, PATH241, path);
    char name[13];
    short241(name, path);
    copy(viewer.title, 48, "Table Viewer  -  ");
    append(viewer.title, 48, name);
    set_order271(1);
    select_record242(viewer.order && db242.live ? viewer.sequence[0] : seek242(0, 1), 0);
    create(VIEWER);
    status(db242.live ? "Click a value to edit it. Apply saves the record."
                      : "Empty table. Click Add, enter values and choose Apply.");
}
static void open_viewer242(void)
{
    open_viewer_path350(chosen241(2));
}
static void run_file242(int cat)
{
    if (cat == 2)
        open_viewer242();
    else
        open_file(cat);
}
static void record_action242(int op)
{
    if (op == 8)
    {
        viewerHelp = 1;
        return;
    }
    if (op == 0)
    {
        if (!viewer.dirty)
        {
            status("No pending record changes.");
            return;
        }
        stage_record242(0);
        return;
    }
    if (op == 7)
    {
        close_child(VIEWER);
        return;
    }
    if (op == 2 && viewer.adding)
    {
        status("This new record has not been saved. Use Close and Discard to cancel.");
        return;
    }
    if (viewer.dirty)
    {
        viewerAsk = 1;
        viewerAfter = op;
        return;
    }
    if (op == 10)
    {
        set_order271(viewer.order + 1);
        select_record242(viewer.order && db242.live ? viewer.sequence[0] : seek242(0, 1), 0);
        return;
    }
    if (op == 1)
    {
        select_record242(-1, 1);
        begin_cell242(VIEWER, 0);
        return;
    }
    if (viewer.row < 0)
    {
        status("There are no records. Choose Add.");
        return;
    }
    if (op == 2)
    {
        viewerAsk = 2;
        return;
    }
    int at = op == 3 ? 0 : op == 6 ? db242.total - 1 : viewer.row + (op == 4 ? -1 : 1);
    int dest;
    if (viewer.order)
    {
        int index = op == 3 ? 0 : op == 6 ? db242.live - 1 : viewer.ordinal + (op == 4 ? -2 : 0);
        dest = index >= 0 && index < db242.live ? viewer.sequence[index] : -1;
    }
    else
        dest = seek242(at, op == 4 || op == 6 ? -1 : 1);
    if (dest >= 0)
        select_record242(dest, 0);
    status(dest < 0 ? "End of record list." : "Ready");
}
static void after_record242(int op)
{
    if (op == 9)
        dispatch(EXIT, 0, 0, 0, 0);
    else if (op >= 0)
        record_action242(op);
}
static void record_confirm242(int option)
{
    int ask = viewerAsk;
    viewerAsk = 0;
    if (viewerHelp)
    {
        viewerHelp = 0;
        return;
    }
    if (!option)
    {
        status("Cancelled.");
        return;
    }
    if (ask == 2)
    {
        stage_record242(1);
        return;
    }
    if (option == 1)
    {
        if (stage_record242(0))
            save242.after = 100 + viewerAfter;
        return;
    }
    select_record242(viewer.row < 0 ? seek242(0, 1) : viewer.row, 0);
    after_record242(viewerAfter);
}
static void viewer_dialog242(Rect full)
{
    nhits = 0;
    owner = -1;
    clip = full;
    int w = 438, h = viewerHelp ? 220 : 127;
    int x, y;
    float_origin243(viewerHelp ? 0 : viewerAsk, w, h, &x, &y);
    fill(x + 4, y + 4, w, h, 0x4208);
    box(x, y, w, h, FACE, 1);
    fill(x + 3, y + 3, w - 6, 21, NAVY);
    label(x + 12, y + 5, w - 24, viewerHelp ? "Table Viewer  |  Help" : "Table Viewer", WHITE);
    if (viewerHelp)
    {
        static const char *const tips[] = {
            "Add starts a record. Apply writes it to the DBF.",
            "Del marks the record and permanently frees its memos.",
            "<< First    < Previous    > Next    >> Last    F6 Order",
            "Tab selects fields. Ctrl+A/C/X/V edits text. Esc cancels.",
            "Dates: YYYYMMDD. Numbers: decimal point. Logical: T/F/?",
            "Memo: Shift+Enter inserts a line break. Ctrl+S saves."};
        for (int i = 0; i < 6; i++)
            label(x + 13, y + 35 + i * 22, w - 26, tips[i], INK);
        button(x + w - 103, y + h - 40, 88, 26, "OK", VCONF242, 0);
    }
    else
    {
        label(x + 14, y + 35, w - 28,
              viewerAsk != 2 ? "Apply the pending record changes?"
              : db242.memo.size ? "Delete record and permanently clear its memos?"
                                : "Mark this record as deleted?",
              INK);
        label(x + 14, y + 56, w - 28, viewer.title, TEAL);
        button(x + 20, y + 88, 105, 26, viewerAsk == 2 ? "Delete" : "Apply", VCONF242, 1);
        if (viewerAsk != 2)
            button(x + 160, y + 88, 105, 26, "Discard", VCONF242, 2);
        button(x + w - 125, y + 88, 105, 26, "Cancel", VCONF242, 0);
    }
}
static int finish_save242(void)
{
    int rc = service_save242();
    if (!rc)
        return 0;
    int intent = save242.after, kind = save242.kind;
    save242.phase = 0;
    clear_pending271();
    if (rc < 0)
    {
        dbTarget246[0] = 0;
        return -1;
    }
    int add = *dbTarget246 || (newTable246 && kind == WRITE_SCHEMA242);
    if (*dbTarget246)
    {
        char name[13];
        short241(name, dbTarget246);
        int designer = kind == WRITE_SCHEMA242;
        copy(designer ? opened241[2].path : viewer.path, PATH241, dbTarget246);
        char *title = designer ? fileTitles241[2] : viewer.title;
        copy(title, 48, designer ? "Table Designer  -  " : "Table Viewer  -  ");
        append(title, 48, name);
        dbTarget246[0] = 0;
    }
    if (add)
        link246(2, kind == WRITE_SCHEMA242 ? opened241[2].path : viewer.path);
    if (kind == WRITE_SCHEMA242)
    {
        newTable246 = 0;
        table.original = schema242.size;
        table.dirty = 0;
        status(kept270 ? "Schema saved. Previous DBT retained on disk."
               : schema242.memo.size ? "DBF schema and DBT saved." : "Saved DBF schema.");
        if (intent == CLOSE)
            close_child(DESIGN);
        if (intent == EXIT)
            dispatch(EXIT, 0, 0, 0, 0);
    }
    else
    {
        int dest = kind == WRITE_ADD242 ? db242.total - 1 : viewer.row;
        set_order271(viewer.order);
        if (kind == WRITE_DELETE242 && viewer.order)
            dest = db242.live ? viewer.sequence[limit(viewer.ordinal - 1, 0, db242.live - 1)] : -1;
        else if (kind == WRITE_DELETE242)
        {
            dest = seek242(viewer.row + 1, 1);
            if (dest < 0)
                dest = seek242(viewer.row - 1, -1);
        }
        select_record242(dest, 0);
        status(kind == WRITE_DELETE242 ? "Record marked as deleted." : "Record saved.");
        if (intent >= 100)
            after_record242(intent - 100);
    }
    if (cleanupWarning271)
        status("Saved. Old backup could not be removed. Check .DT0 / .MX0 / .NX0.");
    return 1;
}
static void table_key242(unsigned c, unsigned sc)
{
    int which = active == VIEWER;
    if (sc == 0x40 || (!which && sc == 0x41))
    {
        if (finish_cell242())
        {
            if (which)
                record_action242(10);
            else
                index_field271(table.row, sc == 0x40 ? MDX271 : NDX271);
        }
        return;
    }
    if (cell.mode)
    {
        if (cell.mode == VIEWER && db242.fields[cell.index].type == 'M' &&
            c == 13 && (cursorFlags & 8))
        {
            cell_put242('\n');
            return;
        }
        if (c == 27)
        {
            cell.mode = 0;
            status("Edit cancelled.");
            return;
        }
        if (c == 13 || c == 9 || c == 19 || sc == 0x48 || sc == 0x50)
        {
            if (!finish_cell242())
                return;
            if (c == 13 && !which)
                return;
        }
        else
        {
            edit_key242(c, sc);
            return;
        }
    }
    if (c == 19)
    {
        if (which)
            record_action242(0);
        else
            save_table();
        return;
    }
    if (which)
    {
        if (sc == 0x52)
        {
            record_action242(1);
            return;
        }
        if (sc == 0x49 || sc == 0x51)
        {
            record_action242(sc == 0x49 ? 4 : 5);
            return;
        }
        if (c == 9 || c == 13 || sc == 0x48 || sc == 0x50)
        {
            int d = sc == 0x48 || (c == 9 && (cursorFlags & 8)) ? -1 : 1;
            viewer.field = limit(viewer.field + d, 0, db242.count - 1);
            viewer.top = limit(viewer.top, max(0, viewer.field - viewer.rows + 1), viewer.field);
            begin_cell242(VIEWER, viewer.field);
            return;
        }
        if (sc == 0x3c || c >= 32 || c == 8 || sc == 0x53)
        {
            if (begin_cell242(VIEWER, viewer.field) && sc != 0x3c)
                edit_key242(c, sc);
        }
        return;
    }
    if (sc == 0x3c && table.count)
    {
        begin_cell242(DESIGN, table.row);
        return;
    }
    if (sc == 0x49 || sc == 0x51)
    {
        select_cell(table.row + (sc == 0x49 ? -designRows242 : designRows242), table.col);
        return;
    }
    if (sc == 0x48 || sc == 0x50)
    {
        if (!table.count || (sc == 0x48 ? !table.row : table.row == table.count - 1))
        {
            out->panel.adapter = sc;
            return;
        }
    }
    edit_field(c, sc);
    if ((sc == 0x48 && !table.row) || (sc == 0x50 && table.row == table.count - 1))
        out->panel.adapter = sc;
}
