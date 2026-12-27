/* Modes 0 = open, 1 = create an empty catalog, 2 = save a named copy.
   Preserve the old catalog until the replacement has been validated. */
#if APP160_ROLE == 17
static void project_dialog247(int mode);
#else
static void project_dialog247(int mode) { (void)mode; }
#endif
static int project247(const char *path, int mode)
{
    static Group241 previous[7];
    static unsigned char snapshot[PROJECT_CAP241];
    char old[PATH241], priorBase[PATH241];
    copy(priorBase, PATH241, projectBase259);
    if (!valid241(7, path))
        return 0;
    if (mode != 2)
    {
        if (pendingProject261)
        {
            status("Save the current project before switching projects.");
            return 0;
        }
        for (int j = 0; j < count; j++)
        {
            int id = order[j];
            if ((document246(id) && docs247[id - DOC246]->editor.dirty) ||
                (id == DESIGN && table.dirty) || (id == VIEWER && viewer.dirty))
            {
                status("Save or close modified documents before switching projects.");
                return 0;
            }
        }
    }
    int oldSize = projectSize241, lock = locked241;
    copy(old, PATH241, projectName241);
    bytes242(snapshot, oldProject241, max(0, oldSize));
    for (int i = 0; i < 7; i++)
        previous[i] = catalog[i];
    copy(projectName241, PATH241, path);
    short241(projectTitle247, path);
    int ok;
    if (mode)
    {
        if (mode == 1)
        {
            /* New projects initially resolve members beside the .PRJ.
               Save As keeps the old base, including an explicit C:/ root. */
            copy(projectBase259, leaf241(path) == path ? 1 : (unsigned)(leaf241(path) - path), path);
            for (int i = 0; i < 7; i++)
                catalog[i].count = catalog[i].page = catalog[i].index = 0;
        }
        projectSize241 = -1;
        locked241 = 0;
        ok = save_catalog241();
    }
    else
    {
        load_catalog241();
        ok = !locked241 && projectSize241 >= 12;
    }
    if (!ok)
    {
        copy(projectBase259, PATH241, priorBase);
        projectSize241 = oldSize;
        locked241 = lock;
        copy(projectName241, PATH241, old);
        short241(projectTitle247, old);
        bytes242(oldProject241, snapshot, max(0, oldSize));
        for (int i = 0; i < 7; i++)
            catalog[i] = previous[i];
        if (!mode)
            status("Invalid or unavailable project. Previous project retained.");
        return 0;
    }
    if (mode != 2)
    {
        for (int k = count - 1; k >= 0; k--)
            if (order[k] != PROJECT)
                close_child(order[k]);
        selected = collapsed = icon_selected = 0;
    }
    opening246 = saving246 = projectMode247 = dialog241 = 0;
    create(PROJECT);
    lastIcon241 = -1;
    status(mode ? "Project saved  " : "Project opened  ");
    char display[128];
    path_text241(display, sizeof display, projectName241);
    append(message, sizeof message, display);
    return 1;
}
