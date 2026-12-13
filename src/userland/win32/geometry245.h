/* The editor uses host coordinates, the project uses the scrollable MDI
 * desktop. Only the displayed rectangles are used for pointer hit tests. */
enum
{
    PROJECT_W245 = 410,
    PROJECT_H245 = 290,
    SOURCE_W245 = 300,
    SOURCE_H245 = 184,
    EDITOR_FRAME245 = 100,
    GEOMETRY245
};
static Rect projectFrame245, editorFrame245, editorPref245;
static struct
{
    Rect original, previous, bounds;
    int x, y, editor;
    unsigned edges;
} sizing245;

static Rect editor_bounds245(void)
{
    return (Rect){6, 24, max(1, width - 12), max(1, height - (height >= 235 ? 50 : 30))};
}
static void editor_layout245(Rect initial)
{
    if (!editorPref245.w)
        editorPref245 = initial;
    Rect bounds = editor_bounds245();
    editorFrame245 = editorPref245;
    WdmMdiAdjust245(&editorFrame245, &bounds, 0, 0, 0, SOURCE_W245, SOURCE_H245);
}
static void grip245(Rect a)
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j <= i; j++)
        {
            int u = a.x + a.w - 5 - j * 3, v = a.y + a.h - 5 - (i - j) * 3;
            fill(u, v, 2, 2, WHITE);
            fill(u - 1, v - 1, 2, 2, SHADOW);
        }
}
static void adjust245(int op, int x, int y)
{
    Rect a = sizing245.original;
    int editor = sizing245.editor;
    if (op == MDI_UP && x == -32768 && y == -32768)
    {
        a = sizing245.previous;
        motion243 = 0;
    }
    else
    {
        WdmMdiAdjust245(&a, &sizing245.bounds, sizing245.edges, x - sizing245.x, y - sizing245.y,
                        editor ? SOURCE_W245 : PROJECT_W245, editor ? SOURCE_H245 : PROJECT_H245);
    }
    if (editor)
        editorPref245 = a;
    else
        children[PROJECT].normal = a;
}
