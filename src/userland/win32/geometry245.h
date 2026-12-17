/* All child geometry lives on the virtual desktop. Pointer hit tests use
   translated, viewport-clipped rectangles from the current paint pass. */
enum
{
    PROJECT_W245 = 410,
    PROJECT_H245 = 316,
    SOURCE_W245 = 300,
    SOURCE_H245 = 184,
    GEOMETRY245 = 101
};
static Rect projectFrame245, frames246[CHILDREN];
static int document246(int id)
{
    return id >= DOC246 && id < CHILDREN;
}
static int resizable246(int id)
{
    return id == PROJECT || id == DESIGN || id == VIEWER || id == COMMAND285 || document246(id);
}
static int min_width246(int id)
{
    if (id == COMMAND285) return 260;
    if (id == DESIGN)
        return 486;
    if (id == VIEWER)
        return 586;
    return id == PROJECT ? PROJECT_W245 : document246(id) ? SOURCE_W245 : children[id].normal.w;
}
static int doc_height246(int id);
static int min_height246(int id)
{
    if (id == COMMAND285) return 130;
    if (id == DESIGN)
        return 243;
    if (id == VIEWER)
        return 209;
    return id == PROJECT     ? PROJECT_H245
           : document246(id) ? doc_height246(id)
                             : children[id].normal.h;
}
static struct
{
    Rect original, bounds;
    int x, y, id;
    unsigned edges;
} sizing245;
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
    int id = sizing245.id;
    if (op == MDI_UP && x == -32768 && y == -32768)
        motion243 = 0;
    else
        WdmMdiAdjust245(&a, &sizing245.bounds, sizing245.edges, x - sizing245.x, y - sizing245.y,
                        min_width246(id), min_height246(id));
    children[id].normal = a;
}
