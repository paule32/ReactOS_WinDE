/* The path field shares the picker line editor. A modal picker always
   owns sf exclusively. Never update sf while painting an inactive field. */
static tv_rect pathBox259;
static void drawProjectPath259(int x, int y, int w)
{
    label(x + 9, y + 10, 90, "Project path", INK);
    tv_rect a = pathBox259 = (tv_rect){x + 101, y + 6, w - 203, 23};
    if (pathFocus259 && !dialog241)
    {
        wire = out;
        W = width;
        H = height;
        drawEntry252(a, 1);
    }
    else
    {
        char path[128];
        path_text241(path, sizeof path, projectBase259);
        box(a.x, a.y, a.w, a.h, WHITE, 2);
        label(a.x + 5, a.y + 4, a.w - 10, path + max(0, (int)length(path) - (a.w - 11) / 8), INK);
    }
    hit(a.x, a.y, a.w, a.h, PROJECT_PATH259, 0);
    button(x + w - 96, y + 5, 88, 25, "Browse...", PROJECT_BROWSE259, 0);
}
static void focusPath259(int x)
{
    if (!pathFocus259)
    {
        pathFocus259 = 1;
        path_text241(sf.directory, sizeof sf.directory, projectBase259);
        sf.editDir = 0;
        field252(1);
        status("Enter the project folder on C:. Enter accepts, Esc cancels.");
    }
    else
        sf.caret = sf.anchor =
            limit(sf.scroll + (x - pathBox259.x - 1) / 8, 0, length(sf.directory));
}
static int commitPath259(void)
{
    /* F4 and mouse activation both commit this field. Merely focusing it
       must not require a mounted C: when designing a CD example. */
    char current[128];
    path_text241(current, sizeof current, projectBase259);
    if (equal(current, sf.directory))
    {
        pathFocus259 = 0;
        return 1;
    }
    char folder[PATH241] = {0};
    if (!*sf.directory || !pack252(folder, sf.directory, 0))
    {
        status("Use an existing folder on C: with 8.3 names. Esc cancels.");
        return 0;
    }
    if (!changeBase259(folder))
        return 0;
    pathFocus259 = 0;
    status("Project folder selected. Ctrl+S saves the project.");
    return 1;
}
static int pathKey259(unsigned c, unsigned sc)
{
    if (c == 27 || active != PROJECT)
    {
        pathFocus259 = 0;
        status("Project folder unchanged.");
        return c == 27;
    }
    if (c == 13 || (c == 9 && !(cursorFlags & 32)))
    {
        commitPath259();
        return 1;
    }
    if (c == 19 || c == 15 || (sc >= 0x3b && sc <= 0x44) || c == 9)
        return !commitPath259();
    wire = out;
    sf.note[0] = 0;
    edit250(c, (cursorFlags << 8) | sc);
    if (*sf.note)
        status(sf.note);
    return 1;
}
