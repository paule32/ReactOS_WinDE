static void manage241(int action);
static void new_doc246(int cat);

enum
{
    POP241 = 1,
    NEW241,
    ADD241,
    DELETE241,
    INFO246,
    ASK241,
    PROPERTY_EDIT292 = 8
};
static int dialog241, menuX241, menuY241, menuChoice241, allowItem241, erase241, canErase241;
static int opening246, saving246, targetCat246;
#if APP160_ROLE == 17
static Rect propertyInput292;
static void open_property_dialog292(Form273 *d,int field)
{
    edit_field275(d,field,0);
    dialog241=PROPERTY_EDIT292;
    menu=-1;
    last=-1;
}
static void draw_property_dialog292(Rect full)
{
    Form273 *d=edit241.design;
    if(!d || d->field<0) { dialog241=0; return; }
    int w=min(550,full.w-12), h=156, x=full.x+(full.w-w)/2, y=full.y+max(0,(full.h-h)/2);
    box(x+4,y+4,w,h,SHADOW,0);
    box(x,y,w,h,FACE,1);
    fill(x+3,y+3,w-6,20,NAVY);
    label(x+9,y+5,w-18,"Property Editor",WHITE);
    label(x+12,y+30,w-24,key275(current275(d),d->field),INK);
    propertyInput292=(Rect){x+12,y+50,w-24,28};
    Rect r=propertyInput292;
    box(r.x,r.y,r.w,r.h,WHITE,2);
    int cols=max(1,(r.w-10)/CODE_ADVANCE243), start=max(0,d->caret-cols+1);
    char visible[64]; copy(visible,min(64,cols+1),d->input+start);
    if(d->all && *visible) fill(r.x+3,r.y+4,min(r.w-6,length(visible)*CODE_ADVANCE243),20,NAVY);
    code_text243(r.x+5,r.y+6,visible,d->all?WHITE:INK,0);
    if(!d->all) fill(r.x+5+(d->caret-start)*CODE_ADVANCE243,r.y+5,1,18,INK);
    label(x+12,y+84,w-24,d->field>=PROP_FIRST292?"WFM literal: .T., .F., integer or quoted string.":"Edit the value, then choose Ok or Cancel.",INK);
    button(x+w-212,y+h-38,94,27,"Ok",DLG_OK,0);
    button(x+w-110,y+h-38,94,27,"Cancel",DLG_CANCEL,0);
}
static void accept_property292(void)
{
    Form273 *d=edit241.design;
    if(d && finish275(d)) dialog241=0;
}
static void cancel_property292(void)
{
    if(edit241.design) { edit241.design->field=-1; edit241.design->changed=0; }
    dialog241=0; status("Property edit cancelled.");
}
#endif

static int cat246(const char *);
static void open_doc246(int, const char *, int);
static int save_to246(const char *);
static int project247(const char *, int);
static int projectMode247;
static void answer246(int);
#if APP160_ROLE == 17
enum { ONLY_SAVE259, SAVE_RUN259, SAVE_CLOSE259 };
static void ide_open365(int project);
static void ide_save365(int after);
static void saveNew259(int after);
#endif
static void about246(void);
static char typed241[13], folder241[PATH241];
static int typedAll241, typedClick243;
static unsigned typedTick243;
typedef struct
{
    Path241 file;
    int dir;
} Pick241;
enum
{
    PICK_ROWS241 = 8
};
static Pick241 pick241[PICK_ROWS241];
static int pickPage241, picks241, more241, choice241, prior241;
static unsigned priorTime241;
static unsigned char seed241[4096];
static int make_seed241(int cat, const char *path)
{
    for (unsigned i = 0; i < sizeof seed241; i++)
        seed241[i] = 0;
    if (cat == 2)
    {
        unsigned d = RedeGetDate();
        if (!d)
            return -1;
        seed241[0] = 3;
        seed241[1] = 80 + (d >> 9);
        seed241[2] = (d >> 5) & 15;
        seed241[3] = d & 31;
        seed241[8] = 65;
        seed241[10] = 9;
        seed241[32] = 'I';
        seed241[33] = 'D';
        seed241[43] = 'N';
        seed241[48] = 8;
        seed241[64] = 13;
        seed241[65] = 26;
        return 66;
    }
    if (cat == 5)
    {
        seed241[0] = 'B';
        seed241[1] = 'M';
        seed241[2] = 54;
        seed241[3] = 12;
        seed241[10] = 54;
        seed241[14] = 40;
        seed241[18] = seed241[22] = 32;
        seed241[26] = 1;
        seed241[28] = 24;
        seed241[35] = 12;
        for (int i = 54; i < 3126; i++)
            seed241[i] = 255;
        return 3126;
    }
    char name[13];
    short241(name, path);
    char *s = (char *)seed241;
    if (cat == 0)
    {
        copy(s, 4096, "f = NEW Form1()\nf.ReadModal()\nf.Free()\n\n"
                      "CLASS Form1 OF FORM\n  WITH (THIS)\n    Text = '");
        append(s, 4096, name);
        append(s, 4096, "'\n#ifdef WIN32\n    Width = 354\n    Height = 226\n"
                        "#else\n    Width = 48\n    Height = 10\n#endif\n  ENDWITH\nENDCLASS\n");
    }
    else if (cat == 1)
    {
        copy(s, 4096, "? '");
        append(s, 4096, name);
        append(s, 4096, "'\n");
    }
    else if (cat == 3)
        copy(s, 4096, "SELECT * FROM table1\n");
    else if (cat == 4)
        copy(s, 4096, "Report\n");
    return length(s);
}
#if APP160_ROLE == 17
static int seed_field275(Form273 *d, const char *block, const char *stub)
{
    (void)d;
    int end = make_seed241(0, edit241.path) - (int)length("ENDCLASS\n");
    if (end < 0 || !equal((char *)seed241+end,"ENDCLASS\n") ||
        end+length(block)+length(stub)+10 >= sizeof seed241) return 0;
    seed241[end]=0;
    append((char *)seed241,sizeof seed241,block);
    append((char *)seed241,sizeof seed241,stub);
    append((char *)seed241,sizeof seed241,"ENDCLASS\n");
    return replace243(edit241.n,edit241.n,seed241,length((char *)seed241));
}
static int first_button274(Form273 *d, const Widget273 *button)
{
    int n = make_seed241(0, edit241.path);
    int end = n - (int)length("ENDCLASS\n");
    if (end < 0 || !equal((char *)seed241 + end, "ENDCLASS\n") ||
        n + BLOCK273 >= (int)sizeof seed241)
        return 0;
    end += block273((char *)seed241 + end, d, button, 1);
    copy((char *)seed241 + end, sizeof seed241 - end, "ENDCLASS\n");
    return replace243(edit241.n, edit241.n, seed241, length((char *)seed241));
}
#endif
static int add_path241(const char *path, int createFile)
{
    Group241 *g = catalog + selected;
    if (locked241)
    {
        status("Project is read-only. Check the project file.");
        return 0;
    }
    if (!valid241(selected, path))
    {
        status("Invalid file name or extension.");
        return 0;
    }
    if (position241(selected, path) >= 0)
    {
        status("Already in this project.");
        return 0;
    }
    if (g->count >= PER_GROUP241)
    {
        status("This category already has 128 entries.");
        return 0;
    }
    if (fat_call(R54_MOUNT, "", 0, 0, 0) <= 0)
    {
        status("Project changes require a writable ReactOS DE drive C:.");
        return 0;
    }
    if (!same241(projectName241, oldProject241, projectSize241))
    {
        status("Project changed. Reopen DBIDE before editing the list.");
        return 0;
    }
    if (createFile)
    {
        int n = make_seed241(selected, path);
        if (n < 0 || !publish241(path, seed241, n, 0, -1))
            return 0;
    }
    else if (fat_call(R54_OPEN, path, 0, 0, 0) < 0 && !equal(path, fatnames[selected]))
    {
        status("The file is no longer available.");
        return 0;
    }
    if (!insert241(selected, path))
        return 0;
    if (!save_catalog241())
    {
        g->count--;
        if (createFile)
            status("File created, project update failed. Use Add to include it.");
        return 0;
    }
    g->index = g->count - 1;
    g->page = g->index / ICON_PAGE;
    icon_selected = 1;
    dialog241 = 0;
    status(createFile ? "Created file" : "Added to project");
    return 1;
}
/* Verify the actual index contents against the DBF before including them
 * in permanent disk deletion. A project-only removal never touches files. */
static int remove_table271(const char *path)
{
    char side[PATH241];
    if (!check_backups271(path))
        return 0;
    int mask = 0, local = 0;
    int size = read_named241(2, path, staged242, DATA_MAX242, &local);
    if (size < 65 || !local)
        return 0;
    sibling271(side, path, "NDX");
    if (staged242[28] || fat_call(R54_OPEN, side, 0, 0, 0) >= 0)
    {
        DbFile242 *check = do_alloc248(sizeof *check);
        if (!check)
            return 0;
        bytes242(check->bytes, staged242, size);
        check->local = 1;
        int valid = parse242(check, size) && load_indexes271(check, path);
        mask = (check->ix[0].size ? MDX271 : 0) | (check->ix[1].size ? NDX271 : 0);
        release_files271(check);
        do_free248(check);
        if (!valid)
            return 0;
    }
    int memo = companion270(path, side);
    if (memo < 0 || fat_call(R54_DELETE, path, 0, 0, 0))
        return 0;
    int ok = !memo || !fat_call(R54_DELETE, side, 0, 0, 0);
    for (int j = 0; j < 2; j++)
        if (mask & (1 << j))
        {
            sibling271(side, path, extension271[j + 1]);
            if (fat_call(R54_DELETE, side, 0, 0, 0))
                ok = 0;
        }
    return ok ? 1 : -1;
}
static void remove241(void)
{
    Group241 *g = catalog + selected;
    if (!g->count)
        return;
    int i = g->index;
    Path241 saved = g->entries[i];
    int missing = selected < 2 && fat_call(R54_OPEN, saved.path, 0, 0, 0) < 0;
    if (missing)
        erase241 = canErase241 = 0;
    if (erase241)
        for (int j = DOC246; j < CHILDREN; j++)
            if (children[j].state && equal(saved.path, docs247[j - DOC246]->editor.path))
            {
                status("Close all editors of this file before deleting it from disk.");
                return;
            }
    int isOpen = children[selected + 1].state && equal(saved.path, opened241[selected].path);
    int inViewer = selected == 2 && children[VIEWER].state && equal(saved.path, viewer.path);
    if (inViewer && viewer.dirty)
    {
        status("Apply or discard the record first.");
        return;
    }
    if (isOpen && selected == 2 && table.dirty)
    {
        status("Save or close the table before removing it.");
        return;
    }
    for (int k = i + 1; k < g->count; k++)
        g->entries[k - 1] = g->entries[k];
    g->count--;
    int persisted = save_catalog241();
    /* A broken source reference must be removable even when the original
       project folder itself is unavailable. Never erase a file on failure. */
    if (!persisted && !missing)
    {
        for (int k = g->count; k > i; k--)
            g->entries[k] = g->entries[k - 1];
        g->entries[i] = saved;
        g->count++;
        return;
    }
    if (inViewer)
        close_child(VIEWER);
    if (isOpen)
        close_child(selected + 1);
    g->index = max(0, min(i, g->count - 1));
    g->page = g->index / ICON_PAGE;
    icon_selected = g->count > 0;
    dialog241 = 0;
    if (!persisted)
    {
        pendingProject261 = 1;
        status("Removed from this session only. Use File > Save As to save the project.");
    }
    else if (missing)
        status("Removed project reference. No file was deleted.");
    else if (erase241 && canErase241)
    {
        if (selected == 2)
        {
            int result = remove_table271(saved.path);
            status(result > 0 ? "Table and associated files deleted."
                   : result < 0 ? "DBF deleted. Check remaining DBT, MDX and NDX files."
                                : "Project entry removed. Check table files before disk deletion.");
        }
        else if (fat_call(R54_DELETE, saved.path, 0, 0, 0))
            status("Removed from project. Could not delete the file from C:.");
        else
            status("Removed from project and deleted from C:.");
    }
    else
        status("Removed from project. File preserved.");
}
static void new241(void)
{
    static char path[PATH241];
    int cat = saving246 ? targetCat246 : selected;
    int n = length(typed241), i = 0;
    while (i < n && typed241[i] != '.')
        i++;
    if (i < 1 || i > 8 || (i < n && n - i != 4))
    {
        status("Use a base name of 1-8 characters and the indicated extension.");
        return;
    }
    for (int j = 0; j < 8; j++)
        path[j] = j < i ? typed241[j] : ' ';
    copy(path + 8, 4, i < n ? typed241 + i + 1 : extension241[cat]);
    if (!valid241(cat, path))
    {
        status("Wrong file type or invalid name.");
        return;
    }
    if (!projectFile259(path))
    {
        status("Project path is too long.");
        return;
    }
    if (cat == 7)
    {
        project247(path, projectMode247);
        return;
    }
    if (cat == 5 && !saving246)
    {
        if (position241(5, path) >= 0 || fat_call(R54_OPEN, path, 0, 0, 0) >= 0)
        {
            status("File name in use.");
            return;
        }
        dialog241 = 0;
        paint247(path, 1);
        return;
    }
    if (saving246)
    {
        save_to246(path);
        return;
    }
    if (add_path241(path, 1))
        manage241(2);
}
static int choose_candidate241(const char *path, int dir, int *skip)
{
    if (!dir && (opening246 ? cat246(path) < 0
                            : (!valid241(selected, path) || position241(selected, path) >= 0)))
        return 1;
    if (*skip > 0)
    {
        --*skip;
        return 1;
    }
    if (picks241 == PICK_ROWS241)
    {
        more241 = 1;
        return 0;
    }
    Pick241 *p = pick241 + picks241++;
    p->dir = dir;
    copy(p->file.path, PATH241, path);
    return 1;
}
static void browse241(void)
{
    picks241 = more241 = choice241 = 0;
    prior241 = -1;
    int skip = pickPage241 * PICK_ROWS241;
    unsigned off = 0;
    int mounted = fat_call(R54_MOUNT, "", 0, 0, 0) >= 0;
    if (!folder241[0] && opening246)
    {
        if (!children[PROJECT].state)
            choose_candidate241(projectName241, 2, &skip);
        for (int i = 0; i < 7; i++)
            if (!mounted || fat_call(R54_OPEN, fatnames[i], 0, 0, 0) < 0)
                choose_candidate241(fatnames[i], 0, &skip);
    }
    if (!mounted)
    {
        if (!opening246)
            status("Cannot read drive C:.");
        return;
    }
    if (!opening246 && !folder241[0] && fat_call(R54_OPEN, fatnames[selected], 0, 0, 0) < 0)
        choose_candidate241(fatnames[selected], 0, &skip);
    for (;;)
    {
        static rede_dirent54 batch[32];
        rede_request54 r = {0};
        r.version = REDE54_ABI;
        r.op = R54_LIST;
        r.length = 32;
        r.offset = off;
        r.buffer = (uint32_t)(uintptr_t)batch;
        copy(r.path, sizeof r.path, folder241);
        if (RedeFsCall(&r) || r.result > 32)
        {
            status("Cannot read this directory.");
            return;
        }
        for (unsigned i = 0; i < r.result; i++)
        {
            int dir = (batch[i].attr & 16) != 0;
            char *raw = batch[i].name;
            raw[11] = 0;
            if ((batch[i].attr & 14) || raw[0] == '.' || length(raw) != 11)
                continue;
            char path[PATH241];
            copy(path, PATH241, folder241);
            if (*path)
                append(path, PATH241, "/");
            if (length(path) + 11 >= PATH241)
                continue;
            append(path, PATH241, raw);
            if (dir)
            {
                if (length(path) + 12 >= PATH241)
                    continue;
                int good = 1;
                for (int j = 0; j < 11; j++)
                    if (!legal241(raw[j]) && raw[j] != ' ')
                        good = 0;
                if (!good)
                    continue;
            }
            if (!choose_candidate241(path, dir, &skip))
                return;
        }
        if (r.result < 32)
            break;
        off += r.result;
    }
}
static void choose241(void)
{
    if (!picks241)
        return;
    Pick241 *p = pick241 + choice241;
    if (p->dir == 2)
    {
        opening246 = dialog241 = 0;
        create(PROJECT);
        return;
    }
    if (p->dir)
    {
        copy(folder241, sizeof folder241, p->file.path);
        pickPage241 = 0;
        browse241();
    }
    else if (opening246)
    {
        int cat = cat246(p->file.path);
        if (cat < 0)
            return;
        if (cat == 7)
        {
            project247(p->file.path, 0);
            return;
        }
        dialog241 = opening246 = 0;
        int idx = position241(cat, p->file.path);
        if (idx >= 0)
        {
            selected = cat;
            catalog[cat].index = idx;
            catalog[cat].page = idx / ICON_PAGE;
            icon_selected = 1;
        }
        if (cat == 2)
            open_path241(2, p->file.path);
        else
            open_doc246(cat, p->file.path, 0);
    }
    else
        add_path241(p->file.path, 0);
}
static void up241(void)
{
    if (!folder241[0])
        return;
    int n = leaf241(folder241) - folder241;
    folder241[n ? n - 1 : 0] = 0;
    pickPage241 = 0;
    browse241();
}
static void page241(int dir)
{
    if (dir < 0 && pickPage241 > 0)
        pickPage241--;
    else if (dir > 0 && more241)
        pickPage241++;
    else
        return;
    browse241();
}
static void manage241(int action)
{
    dialog241 = 0;
    last = lastIcon241 = -1;
    Group241 *g = catalog + selected;
    if (action >= 2 && !g->count)
    {
        status("Select a project file first.");
        return;
    }
    if (action == 4)
    {
        run_file242(selected);
        return;
    }
    if (action == 2)
    {
        if (selected == 2)
            open_file(2);
        else
            open_doc246(selected, chosen241(selected), 0);
        return;
    }
    if (locked241)
    {
        status("Check the project file before changing this project.");
        return;
    }
    if (action == 0)
    {
        static const char *const stem[] = {"FORM", "PROG",  "TABLE", "QUERY",
                                           "REP",  "IMAGE", "NOTE"};
        int mounted = fat_call(R54_MOUNT, "", 0, 0, 0) >= 0;
        for (int i = 1; i <= 999; i++)
        {
            char tmp[PATH241] = "        ";
            copy(typed241, 13, stem[selected]);
            digits(typed241 + length(typed241), i);
            for (unsigned k = 0; k < length(typed241); k++)
                tmp[k] = typed241[k];
            copy(tmp + 8, 4, extension241[selected]);
            if (!projectFile259(tmp))
                return;
            if (position241(selected, tmp) < 0 &&
                (!mounted || fat_call(R54_OPEN, tmp, 0, 0, 0) < 0))
                break;
        }
        typedAll241 = 1;
        typedClick243 = 0;
        dialog241 = NEW241;
        status(selected == 5 ? "Image on C:   BMP, ICO, PNG, JPG or GIF"
                             : "Enter a new 8.3 file name on C:. The extension is optional.");
    }
    else if (action == 1)
    {
        dialog241 = ADD241;
        pickPage241 = 0;
        copy(folder241, PATH241, projectBase259);
        status("Choose an existing file or folder. Files already in the project are hidden.");
        browse241();
    }
    else if (action == 3)
    {
        erase241 = 0;
        dialog241 = DELETE241;
        canErase241 = fat_call(R54_MOUNT, "", 0, 0, 0) > 0 &&
                      fat_call(R54_OPEN, chosen241(selected), 0, 0, 0) >= 0;
        status("Delete removes the project entry. Disk deletion is optional.");
    }
}
/* Insert and New in the icon list must follow the same category rules.
   Forms and programs start as unsaved MDI documents. */
static void projectAction260(int action)
{
    if (action == 0 && selected < 2)
    {
        dialog241 = 0;
        last = lastIcon241 = -1;
        new_doc246(selected);
        return;
    }
    manage241(action);
}

static void cancel241(void)
{
#if APP160_ROLE == 17
    if(dialog241==PROPERTY_EDIT292) { cancel_property292(); return; }
#endif
    if (dialog241 == ASK241)
        quit246 = 0;
    projectMode247 = 0;
    opening246 = saving246 = 0;
    dialog241 = 0;
    status("Ready");
}
static void right241(int x, int y)
{
    if (pending_close || (dialog241 && dialog241 != POP241))
        return;
    last = lastIcon241 = -1;
    menu = -1;
    dialog241 = 0;
    for (int i = nhits - 1; i >= 0; i--)
    {
        Hit t = hits[i];
        if (!contains(t.area, x, y) || t.action == CTX_ITEM)
            continue;
        if (t.owner != PROJECT || (t.action != ICON && t.action != LIST_AREA))
            return;
        bring(PROJECT);
        allowItem241 = t.action == ICON;
        icon_selected = allowItem241;
        if (allowItem241)
            catalog[selected].index = t.arg;
        /* WDM sizes and positions the popup from its actual rows. */
        menuX241 = x;
        menuY241 = y;
        menuChoice241 = -1;
        dialog241 = POP241;
        if (allowItem241)
            show_path241(selected);
        else
            status("Choose Add for an existing file or New to create one.");
        return;
    }
}
static void draw_manage241(Rect full)
{
    if (!dialog241)
        return;
    clip = full;
    owner = -1;
    if (dialog241 == POP241)
    {
        draw_menu243(WM_ICONS243, menuX241, menuY241, menuChoice241, allowItem241);
        menuX241 = popup243.x;
        menuY241 = popup243.y;
        return;
    }
    nhits = 0;
#if APP160_ROLE == 17
    if(dialog241==PROPERTY_EDIT292) { draw_property_dialog292(full); return; }
#endif
    if (dialog241 == INFO246)
    {
        about246();
        return;
    }
    int w = dialog241 == ADD241 ? 444 : 394, h = dialog241 == ADD241 ? 320 : 148;
    w = min(w, width - 12);
    h = min(h, height - 55);
    int x = (width - w) / 2, y = max(24, (height - h) / 2);
    char title[128], path[120];
    if (dialog241 == ASK241)
    {
        copy(title, sizeof title, "Close   |   ");
        append(title, sizeof title, name246(active));
    }
    else if (opening246)
        copy(title, sizeof title, "Open   |   Project files");
    else
    {
        copy(title, sizeof title,
             projectMode247 == 1   ? "New"
             : saving246           ? "Save As ..."
             : dialog241 == NEW241 ? "New"
             : dialog241 == ADD241 ? "Add"
                                   : "Delete");
        append(title, sizeof title, "    |    ");
        int cat = saving246 ? targetCat246 : selected;
        append(title, sizeof title, cat == 7 ? "Project" : groups[cat]);
        append(title, sizeof title, "    *.");
        append(title, sizeof title, extension241[cat]);
    }
    fill(x + 4, y + 4, w, h, 0x4208);
    box(x, y, w, h, FACE, 1);
    fill(x + 3, y + 3, w - 6, 21, NAVY);
    label(x + 9, y + 5, w - 43, title, WHITE);
    button(x + w - 24, y + 5, 18, 17, "X", DLG_CANCEL, 0);
    if (dialog241 == ASK241)
    {
        label(x + 14, y + 50, w - 28, "Save the changes before closing?", INK);
        button(x + 16, y + h - 44, 102, 28, "Save", DLG_OK, 0);
        button(x + 137, y + h - 44, 106, 28, "Discard", EDIT_DROP, 0);
        button(x + w - 118, y + h - 44, 102, 28, "Cancel", DLG_CANCEL, 0);
        return;
    }
    if (dialog241 == NEW241)
    {
        label(x + 17, y + 34, w - 32, "File name on C:/", INK);
        box(x + 16, y + 56, w - 32, 26, WHITE, 2);
        int n = length(typed241);
        if (typedAll241)
            fill(x + 20, y + 59, 8 * n + 6, 20, NAVY);
        label(x + 23, y + 61, w - 52, typed241, typedAll241 ? WHITE : INK);
        if (!typedAll241)
            fill(x + 24 + 6 * n, y + 61, 1, 16, INK);
        hit(x + 16, y + 56, w - 32, 26, EDIT_BACK, 0);
    }
    else if (dialog241 == ADD241)
    {
        path_text241(path, sizeof path, folder241);
        label(x + 14, y + 36, w - 103, path, INK);
        button(x + w - 78, y + 30, 64, 26, "Up", DLG_UP, 0);
        box(x + 12, y + 62, w - 24, 184, WHITE, 2);
        if (!picks241)
            label(x + 25, y + 76, w - 52, "No matching files here.", SHADOW);
        for (int i = 0; i < picks241; i++)
        {
            int b = y + 66 + i * 22;
            short241(path, pick241[i].file.path);
            if (i == choice241)
                fill(x + 15, b, w - 30, 22, NAVY);
            if (pick241[i].dir == 2)
                copy(path, sizeof path, projectTitle247);
            if (pick241[i].dir)
                folder(x + 21, b + 5);
            label(x + 45, b + 3, w - 74, path, i == choice241 ? WHITE : INK);
            hit(x + 15, b, w - 30, 22, DLG_ROW, i);
        }
        button(x + 13, y + 256, 41, 26, "<", DLG_PAGE, -1);
        button(x + 59, y + 256, 41, 26, ">", DLG_PAGE, 1);
        char pg[12];
        digits(pg, pickPage241 + 1);
        label(x + 111, y + 261, 72, pg, INK);
    }
    else
    {
        display_path241(path, sizeof path, selected, chosen241(selected), canErase241);
        label(x + 14, y + 32, w - 28, "Remove this file from the project?", INK);
        int visible = max(6, (w - 30) / 7);
        if ((int)length(path) > visible)
        {
            char *tail = path + length(path) - visible;
            tail[0] = tail[1] = tail[2] = '.';
            label(x + 14, y + 52, w - 28, tail, NAVY);
        }
        else
            label(x + 14, y + 52, w - 28, path, NAVY);
        if (canErase241)
        {
            box(x + 15, y + 76, 15, 15, WHITE, 2);
            if (erase241)
                label(x + 19, y + 75, 10, "X", INK);
            label(x + 38, y + 75, w - 58,
                  selected == 2 ? "Also delete DBF, DBT, MDX and NDX from C:"
                                : "Also delete the file from C: permanently",
                  erase241 ? 0xb800 : INK);
            hit(x + 14, y + 72, w - 28, 22, DLG_CHECK, 0);
        }
        else
            label(x + 14, y + 74, w - 28, "Only the project entry will be removed.", SHADOW);
    }
    const char *ok = saving246                              ? "Save"
                     : opening246                           ? "Open"
                     : dialog241 == NEW241                  ? "Create"
                     : dialog241 == DELETE241               ? (erase241 ? "Delete" : "Remove")
                     : (picks241 && pick241[choice241].dir) ? "Open"
                                                            : "Add";
    button(x + w - 220, y + h - 44, 96, 28, ok, DLG_OK, 0);
    button(x + w - 112, y + h - 44, 96, 28, "Cancel", DLG_CANCEL, 0);
}
static void accept241(void)
{
#if APP160_ROLE == 17
    if(dialog241==PROPERTY_EDIT292) { accept_property292(); return; }
#endif
    if (dialog241 == NEW241)
        new241();
    else if (dialog241 == ADD241)
        choose241();
    else if (dialog241 == DELETE241)
        remove241();
    else if (dialog241 == ASK241)
        answer246(1);
    else if (dialog241 == INFO246)
        cancel241();
}
static void run_edit241(void)
{
    if (edit241.cat >= 2)
        return;
#if APP160_ROLE == 17
    if (edit241.fresh)
    {
        saveNew259(SAVE_RUN259);
        return;
    }
#endif
    if (edit241.dirty && !write_edit241())
        return;
    open_path241(edit241.cat, edit241.path);
}
static void dialog_click241(int x, int y, unsigned tick)
{
#if APP160_ROLE == 17
    if(dialog241==PROPERTY_EDIT292 && contains(propertyInput292,x,y))
    {
        Form273 *d=edit241.design;
        int cols=max(1,(propertyInput292.w-10)/CODE_ADVANCE243);
        int start=max(0,d->caret-cols+1);
        d->caret=limit(start+(x-propertyInput292.x-5+CODE_ADVANCE243/2)/CODE_ADVANCE243,0,length(d->input));
        d->all=0;
        return;
    }
#endif
    for (int i = nhits - 1; i >= 0; i--)
    {
        Hit t = hits[i];
        if (!contains(t.area, x, y))
            continue;
        if (dialog241 == POP241)
        {
            if (t.action == MENUITEM && t.arg >= 0)
                projectAction260(popup243.rows[t.arg].arg);
            else
                dialog241 = 0;
            return;
        }
        switch (t.action)
        {
        case DLG_CANCEL:
            cancel241();
            break;
        case DLG_OK:
            accept241();
            break;
        case DLG_UP:
            up241();
            break;
        case DLG_PAGE:
            page241(t.arg);
            break;
        case DLG_ROW:
            choice241 = t.arg;
            if (prior241 == choice241 && tick - priorTime241 <= 50)
            {
                prior241 = -1;
                choose241();
            }
            else
            {
                prior241 = choice241;
                priorTime241 = tick;
            }
            break;
        case DLG_CHECK:
            erase241 = !erase241;
            break;
        case EDIT_BACK:
            typedAll241 = typedClick243 && tick - typedTick243 <= 50;
            typedClick243 = !typedAll241;
            typedTick243 = tick;
            break;
        case EDIT_DROP:
            answer246(0);
            break;
        }
        return;
    }
    if (dialog241 == POP241)
        dialog241 = 0;
}
static void dialog_wheel241(int delta)
{
    if (dialog241 == ADD241)
        page241(delta < 0 ? 1 : -1);
}
static void dialog_key241(unsigned c, unsigned sc)
{
#if APP160_ROLE == 17
    if(dialog241==PROPERTY_EDIT292)
    {
        if(c==27) cancel_property292();
        else if(c==13) accept_property292();
        else if(c==1 || c==8 || (c>=32 && c<256) || sc==0x53 || sc==0x4b || sc==0x4d || sc==0x47 || sc==0x4f)
            field_key275(edit241.design,c,sc);
        return;
    }
#endif
    if (c == 27)
    {
        cancel241();
        return;
    }
    if (dialog241 == POP241)
    {
        if (sc == 0x48 || sc == 0x50)
            menuChoice241 = WdmMenuNext243(&popup243, menuChoice241, sc == 0x48 ? -1 : 1);
        if (c == 13 && menuChoice241 >= 0)
            projectAction260(popup243.rows[menuChoice241].arg);
        return;
    }
    if (c == 13)
    {
        accept241();
        return;
    }
    if (dialog241 == NEW241)
    {
        int n = length(typed241);
        typedClick243 = 0;
        if (sc == 0x3b)
        {
            editorHelp243 = 1;
            return;
        }
        if (c == 1)
        {
            typedAll241 = 1;
            return;
        }
        if (c == 3 || c == 24)
        {
            if (n)
                copy_short243(typed241, n);
            if (c == 24)
            {
                typed241[0] = 0;
                typedAll241 = 0;
            }
            return;
        }
        if (c == 22)
        {
            const char *s = (const char *)out->panel.lines;
            if (!*s)
                s = clipboard242;
            for (int j = 0; s[j] && j < 12; j++)
            {
                unsigned ch = (unsigned char)s[j];
                if (ch >= 'a' && ch <= 'z')
                    ch -= 32;
                if (!legal241(ch) && ch != '.')
                    break;
                if (typedAll241)
                    n = 0;
                typedAll241 = 0;
                if (n < 12)
                {
                    typed241[n++] = ch;
                    typed241[n] = 0;
                }
            }
            return;
        }
        if (c >= 'a' && c <= 'z')
            c -= 32;
        if (c == 8 || sc == 0x53)
        {
            if (typedAll241 || sc == 0x53)
                typed241[0] = 0;
            else if (n)
                typed241[n - 1] = 0;
            typedAll241 = 0;
        }
        else if (legal241(c) || c == '.')
        {
            if (typedAll241)
                n = 0;
            typedAll241 = 0;
            if (n < 12)
            {
                typed241[n] = c;
                typed241[n + 1] = 0;
            }
        }
    }
    else if (dialog241 == ADD241)
    {
        if (c == 8)
            up241();
        else if (sc == 0x49 || sc == 0x51)
            page241(sc == 0x49 ? -1 : 1);
        else if ((sc == 0x48 || sc == 0x50) && picks241)
            choice241 = limit(choice241 + (sc == 0x48 ? -1 : 1), 0, picks241 - 1);
    }
    else if (dialog241 == DELETE241 && canErase241 && c == ' ')
        erase241 = !erase241;
}
