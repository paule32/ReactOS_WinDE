/* Each editable file is a normal MDI child. The numeric ID stays fixed
   when a click changes z-order. Only name/confirmation boxes are modal. */
static int cat246(const char *path)
{
    for (int i = 0; i < 8; i++)
        if (valid241(i, path))
            return i;
    return -1;
}
static int link246(int cat, const char *path)
{
    int idx = position241(cat, path);
    if (idx < 0)
    {
        if (!insert241(cat, path))
            goto failed;
        if (!save_catalog241())
        {
            catalog[cat].count--;
            goto failed;
        }
        idx = catalog[cat].count - 1;
    }
    selected = cat;
    catalog[cat].index = idx;
    catalog[cat].page = idx / ICON_PAGE;
    icon_selected = 1;
    return 1;
failed:
    status("File saved. Project list unchanged. Use Add to include it.");
    return 0;
}
/* Keep the disambiguator stable across activation and close. */
static void number246(void)
{
    int number = 1;
    for (;; number++)
    {
        int used = 0;
        for (int i = 0; i < SLOTS246; i++)
            if (i != slot246 && children[DOC246 + i].state && docs247[i]->editor.number == number &&
                equal(leaf241(docs247[i]->editor.path), leaf241(edit241.path)))
                used = 1;
        if (!used)
            break;
    }
    edit241.number = number;
}
static const char *name246(int id)
{
    Editor246 *e = &docs247[id - DOC246]->editor;
    char fileName[13];
    short241(fileName, e->path);
    copy(e->title, sizeof e->title, e->design ? "Form Designer  -  " : "");
    append(e->title, sizeof e->title, fileName);
    int number = e->number;
    if (number > 1)
    {
        char n[12];
        digits(n, number);
        append(e->title, 48, " (");
        append(e->title, 48, n);
        append(e->title, 48, ")");
    }
    if (e->dirty)
        append(e->title, 48, " *");
    return e->title;
}
static int ask246(int id)
{
    if (!docs247[id - DOC246]->editor.dirty)
        return 0;
    bring(id);
    dialog241 = ASK241;
    return 1;
}
static void answer246(int save)
{
    if (!document246(active))
        return;
#if APP160_ROLE == 17
    if (save && edit241.fresh && edit241.cat < 2)
    {
        saveNew259(SAVE_CLOSE259);
        return;
    }
#endif
    if (save && !write_edit241())
        return;
    edit241.dirty = 0;
    dialog241 = 0;
    close_child(active);
    if (quit246)
        dispatch(EXIT, 0, 0, 0, 0);
}
static void open_doc246(int cat, const char *path, int fresh)
{
    if (cat == 5)
    {
        paint247(path, fresh);
        return;
    }
    int i = 0;
    while (i < SLOTS246 && children[DOC246 + i].state)
        i++;
    if (i == SLOTS246)
    {
        status("128 editors open. Close a document first.");
        return;
    }
    if (!reserve247(i))
    {
        status("Insufficient memory for this document.");
        return;
    }
    slot246 = i;
    code243.dragAxis = -1;
    int n = fresh ? make_seed241(cat, path) : 0;
    if (!start_edit241(cat, path, fresh, n, seed241))
    {
        release247(i);
        bind246(active);
        return;
    }
    number246();
    int x = 52 + (i % 5) * 30, y = 44 + (i % 5) * 28;
    int w = limit(view.w - 100, SOURCE_W245, 602);
    int h = limit(view.h - 80, doc_height246(DOC246 + i), 364);
    children[DOC246 + i] = (Child){{x, y, w, h}, 1};
    reveal(DOC246 + i);
#if APP160_ROLE == 17
    if (!cat && fresh)
        toggle273();
#endif
}
#if APP160_ROLE == 17
static void design_path274(const char *path)
{
    if (!*path)
    {
        new_doc246(0);
        return;
    }
    /* Share any unsaved edits with the existing source window. */
    for (int j = count-1; j >= 0; j--)
    {
        int id = order[j];
        if (document246(id) && equal(docs247[id-DOC246]->editor.path, path))
        {
            reveal(id);
            if (!edit241.design)
                toggle273();
            return;
        }
    }
    open_doc246(0, path, 0);
    if (document246(active) && equal(edit241.path, path))
    {
        toggle273();
        return;
    }
    /* A stale project member or an absent CD must not prevent starting a
       design. Never save a replacement under the unavailable member's name.
       For a readable file, preserve specific errors (binary, memory, I/O). */
    int local;
    if (read_named241(0, path, 0, MAX_OFFSET261, &local) < 0)
    {
        new_doc246(0);
        if (document246(active) && edit241.design && edit241.fresh)
        {
            char name[13];
            short241(name, path);
            status(name);
            append(message, sizeof message, " unavailable. Opened a new unsaved form. Ctrl+S to choose a name.");
        }
    }
}
static void design_file273(void)
{
    design_path274(chosen241(0));
}
#endif
static int reserved246(const char *path)
{
    if (children[DESIGN].state && equal(path, opened241[2].path))
        return 1;
    if (children[VIEWER].state && equal(path, viewer.path))
        return 1;
    for (int i = 0; i < SLOTS246; i++)
        if (children[i + DOC246].state && equal(path, docs247[i]->editor.path))
            return 1;
    return 0;
}
#include "projects247.h"
static void new_doc246(int cat)
{
    static const char *const stems[] = {"FORM", "PROG", "TABLE", "QUERY", "REP", "IMAGE"};
    if (cat == 6)
    {
        project_dialog247(1);
        return;
    }
    if (cat == 5)
    {
        selected = 5;
        manage241(0);
        return;
    }
    if (cat < 0 || cat > 5)
        return;
    char path[PATH241], name[13];
    int mounted = fat_call(R54_MOUNT, "", 0, 0, 0) >= 0;
    for (int i = 1;; i++)
    {
        if (i > 999)
        {
            status("No free file name.");
            return;
        }
        copy(path, 9, stems[cat]);
        digits(path + length(path), i);
        for (int j = length(path); j < 8; j++)
            path[j] = ' ';
        copy(path + 8, 4, extension241[cat]);
        if (!projectFile259(path))
            return;
        if (position241(cat, path) < 0 && !equal(path, fatnames[cat]) && !reserved246(path) &&
            (!mounted || fat_call(R54_OPEN, path, 0, 0, 0) < 0))
            break;
    }
    if (cat != 2)
    {
        open_doc246(cat, path, 1);
        return;
    }
    if (children[DESIGN].state && table.dirty)
    {
        reveal(DESIGN);
        status("Save or close the current table before creating another.");
        return;
    }
    int size = make_seed241(2, path);
    if (size < 0)
    {
        status("Invalid date.");
        return;
    }
    release_files271(&schema242);
    bytes242(schema242.bytes, seed241, size);
    schema242.local = 0;
    if (!parse242(&schema242, size))
        return;
    table = (Design){.replace = 1, .original = -1, .dirty = 1, .count = 1};
    table.fields[0] = schema242.fields[0];
    copy(opened241[2].path, PATH241, path);
    short241(name, path);
    copy(fileTitles241[2], 48, "Table Designer  -  ");
    append(fileTitles241[2], 48, name);
    newTable246 = 1;
    create(DESIGN);
    status("New DBF. Ctrl+S saves the schema and adds the table to the project.");
}
static void open_dialog246(void)
{
#if APP160_ROLE == 17
    ide_open365(0);
#else
    opening246 = 1;
    dialog241 = ADD241;
    pickPage241 = 0;
    copy(folder241, PATH241, projectBase259);
    status("Open a file from C: or a sample from the CD.");
    browse241();
#endif
}
static void save_active246(void)
{
    if (active == PROJECT)
    {
        if (save_catalog241())
            status("Project saved.");
        return;
    }
    if (document246(active))
    {
#if APP160_ROLE == 17
        if (edit241.fresh && edit241.cat < 2)
            saveNew259(ONLY_SAVE259);
        else
#endif
            write_edit241();
    }
    else if (active == DESIGN)
        save_table();
    else if (active == VIEWER)
        record_action242(0);
}
#if APP160_ROLE == 17
#include "projectpath259.h"
#endif
static void save_as246(void)
{
    if (active == PROJECT)
    {
        project_dialog247(2);
        return;
    }
#if APP160_ROLE == 17
    if (document246(active) || active==DESIGN || active==VIEWER)
        ide_save365(ONLY_SAVE259);
#else
    if (!document246(active) && active != DESIGN && active != VIEWER)
        return;
    saving246 = 1;
    dialog241 = NEW241;
    targetCat246 = document246(active) ? edit241.cat : 2;
    short241(typed241, document246(active) ? edit241.path
                       : active == DESIGN  ? opened241[2].path
                                           : viewer.path);
    typedAll241 = 1;
    typedClick243 = 0;
    status("Save as a new 8.3 file on C:. Existing files are protected.");
#endif
}
static int save_to246(const char *path)
{
    int ownDraft = document246(active) && edit241.fresh && equal(edit241.path, path);
    if (!valid241(targetCat246, path) || (!ownDraft && reserved246(path)) ||
        equal(path, fatnames[targetCat246]) ||
        fat_call(R54_OPEN, path, 0, 0, 0) >= 0)
    {
        status("Choose a different unused file name.");
        return 0;
    }
    if (document246(active))
    {
        if (!save_editor246(path))
            return 0;
        number246();
    }
    else
    {
        copy(dbTarget246, PATH241, path);
        if (active == DESIGN)
            save_table();
        else if (viewer.dirty)
            stage_record242(0);
        else
        {
            bytes242(staged242, db242.bytes, db242.size);
            schedule242(WRITE_RECORD242, db242.size);
        }
        if (!save242.phase)
        {
            *dbTarget246 = 0;
            return 0;
        }
    }
    saving246 = dialog241 = 0;
    return 1;
}
#if APP160_ROLE == 17
#include "ide_dialog365.h"
#endif
static int permissions246(void)
{
    if (!document246(active))
        return cell.mode ? 1 : 0;
    return (!edit241.pixel && !edit241.design) | ((history246.cursor > 0) << 1) |
           ((history246.cursor < history246.count) << 2);
}
static void edit_command246(int command)
{
    if (document246(active))
    {
        if (command == 26 || command == 25)
        {
            replay246(command == 25);
#if APP160_ROLE == 17
            if (edit241.design)
                refresh273(-1);
#endif
        }
        else if (!edit241.pixel && !edit241.design)
            text_input241(command, 0);
    }
    else if (cell.mode && command != 25 && command != 26)
        edit_key242(command, 0);
}
static void arrange246(int tile)
{
    if (!count)
        return;
    axis[0].pos = axis[1].pos = 0;
    /* A tall project tree and two short text editors fit a 724 by 437
       viewport in two unequal columns without panning. */
    if (tile && count == 3 && children[PROJECT].state)
    {
        int ids[2], n = 0;
        for (int j = 0; j < 3; j++)
            if (document246(order[j]))
                ids[n++] = order[j];
        if (n == 2)
        {
            int h1 = min_height246(ids[0]), h2 = min_height246(ids[1]);
            int w = max(PROJECT_W245, view.w - 314), r = max(SOURCE_W245, view.w - w - 12);
            int h = max(view.h - 8, h1 + h2 + 5), half = h1 + (h - h1 - h2 - 5) / 2;
            children[PROJECT] = (Child){{3, 3, w, max(h, PROJECT_H245)}, 1};
            children[ids[0]] = (Child){{w + 8, 3, r, half}, 1};
            children[ids[1]] = (Child){{w + 8, 8 + half, r, h - 5 - half}, 1};
            reveal(active);
            return;
        }
    }
    int cols = 1;
    while (cols * cols < count)
        cols++;
    int rows = (count + cols - 1) / cols;
    int w[16] = {0}, h[16] = {0};
    for (int i = 0; i < count; i++)
    {
        int id = order[i];
        children[id].state = 1;
        w[i % cols] = max(w[i % cols], min_width246(id));
        h[i / cols] = max(h[i / cols], min_height246(id));
    }
    int extra = view.w - 6, space = view.h - 6;
    for (int i = 0; i < cols; i++)
        extra -= w[i] + 5;
    for (int i = 0; i < rows; i++)
        space -= h[i] + 5;
    for (int i = 0; i < cols; i++)
        w[i] += max(0, extra) / cols;
    for (int i = 0; i < rows; i++)
        h[i] += max(0, space) / rows;
    for (int i = 0; i < count; i++)
    {
        Rect *r = &children[order[i]].normal;
        if (!tile)
        {
            r->x = 12 + 26 * (i % 12);
            r->y = 10 + 26 * (i % 12);
            continue;
        }
        int c = i % cols, b = i / cols;
        r->x = r->y = 3;
        for (int j = 0; j < c; j++)
            r->x += w[j] + 5;
        for (int j = 0; j < b; j++)
            r->y += h[j] + 5;
        r->w = w[c];
        r->h = h[b];
        if (i == count - 1)
            for (int j = c + 1; j < cols; j++)
                r->w += w[j] + 5;
    }
    if (active >= 0)
    {
        reveal(active);
        /* Preserve the headers of the first row when only a footer
           exceeds the available height. */
        if (tile && children[active].normal.y + 30 < view.h)
            axis[1].pos = 0;
    }
}
static void about246(void)
{
    int x, y, w = min(width - 12, 382), h = 168;
    float_origin243(4, w, h, &x, &y);
    fill(x + 4, y + 4, w, h, 0x4208);
    box(x, y, w, h, FACE, 1);
    fill(x + 3, y + 3, w - 6, 21, NAVY);
    label(x + 11, y + 5, w - 43, "About dBASE Project Manager", WHITE);
    button(x + w - 24, y + 5, 18, 17, "X", DLG_CANCEL, 0);
    folder(x + 20, y + 44);
    label(x + 48, y + 39, w - 62, "dBASE Project Manager", NAVY);
    label(x + 48, y + 62, w - 62, "ReactOS DE   |   Stage 254   |   PE32", INK);
    label(x + 20, y + 94, w - 40, "Source editor, DBF Level 5 designer and viewer", INK);
    button(x + (w - 86) / 2, y + h - 40, 86, 27, "OK", DLG_OK, 0);
}
