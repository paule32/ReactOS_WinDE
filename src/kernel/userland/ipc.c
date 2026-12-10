#include "ipc.h"
static int clamp48(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}
void ul_ui_init48(ul_ui48 *u)
{
    *u = (ul_ui48){0};
    u->next = 1;
}
static int live(ul_processes *t, ul32 pid)
{
    ul_process *p = ul_process_find(t, pid);
    return p && p->state != UL_EXITED;
}
int ul_post48(ul_ui48 *u, ul_processes *t, ul32 from, ul32 to, ul32 kind, ul32 a, ul32 b)
{
    if (!u || !t || !live(t, from) || !live(t, to) || u->count >= UL_QUEUE48)
        return 0;
    u->events[u->count++] = (ul_event48){from, to, kind, a, b};
    return 1;
}
static void remove48(ul_ui48 *u, ul32 i)
{
    for (; i + 1 < u->count; i++)
        u->events[i] = u->events[i + 1];
    u->count--;
}
int ul_recv48(ul_ui48 *u, ul32 pid, ul_event48 *out)
{
    if (!u || !pid || !out)
        return 0;
    for (ul32 i = 0; i < u->count; i++)
        if (u->events[i].target == pid)
        {
            *out = u->events[i];
            remove48(u, i);
            return 1;
        }
    return 0;
}
static void geometry(ul_window48 *w, int x, int y, int a, int b)
{
    w->x = clamp48(x, 0, 78);
    w->y = clamp48(y, 1, 23);
    w->w = clamp48(a, 4, 80);
    w->h = clamp48(b, 3, 23);
}
ul32 ul_window_create48(ul_ui48 *u, ul_processes *t, ul32 pid, int x, int y, int w, int h)
{
    if (!u || !t || !live(t, pid) || !u->next)
        return 0;
    for (ul32 i = 0; i < UL_WINDOWS48; i++)
        if (!u->windows[i].owner)
        {
            ul_window48 *s = &u->windows[i];
            s->owner = pid;
            s->id = u->next++;
            geometry(s, x, y, w, h);
            return s->id;
        }
    return 0;
}
int ul_window_move48(ul_ui48 *u, ul32 pid, ul32 id, int x, int y, int w, int h)
{
    if (!u || !pid || !id)
        return 0;
    for (ul32 i = 0; i < UL_WINDOWS48; i++)
        if (u->windows[i].owner == pid && u->windows[i].id == id)
        {
            geometry(&u->windows[i], x, y, w, h);
            return 1;
        }
    return 0;
}
void ul_ui_release48(ul_ui48 *u, ul32 pid)
{
    if (!u || !pid)
        return;
    for (ul32 i = 0; i < UL_WINDOWS48; i++)
        if (u->windows[i].owner == pid)
            u->windows[i] = (ul_window48){0};
    for (ul32 i = 0; i < u->count;)
        if (u->events[i].sender == pid || u->events[i].target == pid)
            remove48(u, i);
        else
            i++;
}
