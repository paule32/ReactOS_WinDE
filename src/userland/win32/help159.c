#include "panel159.h"
#include "../shell32/abi.h"
static panel159_wire view;
static char html[4097];
static unsigned page;
static void copy(char *d, const char *s, unsigned n)
{
    unsigned i = 0;
    while (i + 1 < n && s[i])
    {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
static void load(void)
{
    const char *names[] = {"D:/WIN32/HELP/NETWORK.HTM", "D:/WIN32/HELP/EDITOR.HTM"};
    rede_cd56 r = {0};
    r.version = REDE54_ABI;
    r.op = R56_READ;
    r.length = 4096;
    r.buffer = (uint32_t)(uintptr_t)html;
    copy(r.path, names[page], sizeof r.path);
    for (unsigned i = 0; i < 12; i++)
        view.lines[i][0] = 0;
    if (RedeCdRead(&r) || r.result > 4096)
    {
        copy(view.lines[0], "Help page unavailable", 48);
        return;
    }
    html[r.result] = 0;
    /* Restricted local HTML reader: headings, paragraphs, breaks, plain text.
  * No scripts, network navigation, or untrusted executable content. */
    unsigned row = 0, col = 0;
    for (unsigned i = 0; html[i] && row < 12; i++)
    {
        char c = html[i];
        if (c == '<')
        {
            unsigned j = i + 1;
            int end = html[j] == '/';
            if (end)
                j++;
            int br = html[j] == 'p' || html[j] == 'h' || (html[j] == 'b' && html[j + 1] == 'r');
            while (html[i] && html[i] != '>')
                i++;
            if (!html[i])
                break;
            if (br && col)
            {
                view.lines[row++][col] = 0;
                col = 0;
            }
            continue;
        }
        if (c == '\n' || c == '\r' || c == '\t')
            c = ' ';
        if (c == ' ' && (!col || view.lines[row][col - 1] == ' '))
            continue;
        if (col == 47)
        {
            view.lines[row++][col] = 0;
            col = 0;
            if (row >= 12)
                break;
        }
        view.lines[row][col++] = c;
        view.lines[row][col] = 0;
    }
    copy(view.status,
         page ? "Editor help - Left/Right for topics" : "Network help - Left/Right for topics", 96);
}
uint32_t panel_entry159(panel159_wire *w)
{
    if (!w || w->version != PANEL159_ABI || w->kind != 4 || w->op > 3)
        return 1;
    if (w->op == 0)
    {
        page = 0;
        load();
    }
    else if ((w->op == 2 && (w->a == 1 || w->a == 2)) ||
             (w->op == 3 && (w->b == 0x4b || w->b == 0x4d || w->a == 9)))
    {
        page ^= 1;
        load();
    }
    view.version = w->version;
    view.kind = w->kind;
    view.op = w->op;
    view.slot = w->slot;
    view.a = w->a;
    view.b = w->b;
    *w = view;
    return 0;
}
