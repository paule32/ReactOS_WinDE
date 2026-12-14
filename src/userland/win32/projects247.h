/* Modes 0 = open, 1 = create an empty catalog, 2 = save a named copy.
   Preserve the old catalog until the replacement has been validated. */
static void project_dialog247(int mode)
{
    projectMode247 = mode;
    saving246 = 1;
    targetCat246 = 7;
    dialog241 = NEW241;
    copy(typed241, 13, mode == 1 ? "PROJECT1.PRJ" : projectTitle247);
    typedAll241 = 1;
    typedClick243 = 0;
    status("Enter a new project file name on C: (.PRJ).");
}
static void project247(const char *path, int mode)
{
    static Group241 previous[7];
    static unsigned char snapshot[PROJECT_CAP241];
    char old[PATH241];
    if (!valid241(7, path))
        return;
    if (mode != 2)
    {
        for (int j = 0; j < count; j++)
        {
            int id = order[j];
            if ((document246(id) && docs247[id - DOC246]->editor.dirty) ||
                (id == DESIGN && table.dirty) || (id == VIEWER && viewer.dirty))
            {
                status("Save or close modified documents before switching projects.");
                return;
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
            for (int i = 0; i < 7; i++)
                catalog[i].count = catalog[i].page = catalog[i].index = 0;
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
        projectSize241 = oldSize;
        locked241 = lock;
        copy(projectName241, PATH241, old);
        short241(projectTitle247, old);
        bytes242(oldProject241, snapshot, max(0, oldSize));
        for (int i = 0; i < 7; i++)
            catalog[i] = previous[i];
        status(mode ? "Cannot write project. Use a new name and check drive C:."
                    : "Invalid or unavailable project. Previous project retained.");
        return;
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
    status(mode ? "Project saved on C:." : "Project opened.");
}
