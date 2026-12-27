/* Inline Project path field. The modal folder picker lives in the shared desktop window. */
#ifdef _WIN32
#include <stddef.h>
void *memcpy(void *,const void *,size_t);
void *memmove(void *,const void *,size_t);
#else
#include <string.h>
#endif

enum { BLACK=INK, GRAY=SHADOW };
static int W,H,pathFocus259;
static mdi240 *wire;
static void text(int x,int y,int w,const char *s,int color) { label(x,y,w,s,color); }
static int low(int a,int b) { return min(a,b); }
static int high(int a,int b) { return max(a,b); }
#include "file_entry366.h"

static int path_slash366(char c)
{
    return c == '/' || c == '\\';
}
/* Parse one component at a time. Never silently truncate a folder, a name
   or an extension when the user types or pastes a project path. */
static int pack_project_folder366(char *dst,const char *src)
{
    if (src[0] && src[1] == ':')
    {
        if (src[0] != 'C')
            return 0;
        src += 2;
    }
    while (path_slash366(*src))
        src++;
    while (*src)
    {
        char part[12] = "           ";
        int i = 0;
        while (legal241((unsigned char)*src) && i < 8)
            part[i++] = *src++;
        if (!i)
            return 0;
        if (*src == '.')
        {
            src++;
            i = 8;
            while (legal241((unsigned char)*src) && i < 11)
                part[i++] = *src++;
            if (i == 8)
                return 0;
        }
        if (*src && !path_slash366(*src))
            return 0;
        if (length(dst) + (*dst ? 12u : 11u) >= PATH241)
            return 0;
        if (*dst)
            append(dst, PATH241, "/");
        append(dst, PATH241, part);
        if (!*src)
            return 1;
        while (path_slash366(*src))
            src++;
    }
    return 1;
}
static tv_rect pathBox259;
static file_entry366 project_entry366;
static char typed_path366[128];

static void drawProjectPath259(int x, int y, int w)
{
    label(x + 9, y + 10, 90, "Project path", INK);
    tv_rect a = pathBox259 = (tv_rect){x + 101, y + 6, w - 203, 23};
    if (pathFocus259 && !dialog241)
    {
        wire = out;
        W = width;
        H = height;
        draw_file_entry366(a,typed_path366,&project_entry366,1,1,1);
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
        path_text241(typed_path366,sizeof typed_path366,projectBase259);
        project_entry366=(file_entry366){.caret=(int)length(typed_path366)};
        status("Enter the project folder on C:. Enter accepts, Esc cancels.");
    }
    else
        project_entry366.caret=project_entry366.anchor=
            limit(project_entry366.scroll+(x-pathBox259.x-1)/8,0,length(typed_path366));
}
static int commitPath259(void)
{
    /* F4 and mouse activation both commit this field. Merely focusing it
       must not require a mounted C: when designing a CD example. */
    char current[128];
    path_text241(current, sizeof current, projectBase259);
    if (equal(current, typed_path366))
    {
        pathFocus259 = 0;
        return 1;
    }
    char folder[PATH241] = {0};
    if (!*typed_path366 || !pack_project_folder366(folder,typed_path366))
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
    wire=out;
    const char *error;
    file_entry_key366(&project_entry366,typed_path366,sizeof typed_path366,1,
                      c,(cursorFlags<<8)|sc,&error);
    if (error) status(error);
    return 1;
}
