/* Stage 133: shell-side compositor for cooperative Ring-3 GUI applications.
 * Only value-type surfaces are transferred. No child pointers in the shell. */
#include "../../userland/shell32/gui.h"
struct gui_view
{
    u32 id, kind, drive, media, busy, editor_flags, save_pending;
    int caret, cols, rows;
    char path[GUI_PATH];
    u16 cells[GUI_CELLS];
};
static struct gui_view gui_views[GUI_LIMIT];
static int gui_order[GUI_LIMIT], gui_count, gui_focus = NONE, gui_capture = NONE;
static u32 gui_menu_target, gui_last_editor144;
/* Physical mouse press serial includes clicks outside external GUI windows. */
static u32 gui_mouse_sequence;
static rede_gui gui_request;
static void gui_help(int topic);
static void open_modal(int kind);
static int gui_modal149(void);
static void gui_remove(int slot)
{
    int i = 0;
    while (i < gui_count && gui_order[i] != slot)
        i++;
    if (i < gui_count)
    {
        for (; i + 1 < gui_count; i++)
            gui_order[i] = gui_order[i + 1];
        gui_count--;
    }
    gui_views[slot].id = 0;
    gui_views[slot].path[0] = 0;
    gui_views[slot].save_pending = 0;
    if (gui_focus == slot)
    {
#ifdef REDE_EDIT_EXTERNAL
        gui_focus = gui_count ? gui_order[gui_count - 1] : NONE;
#else
        gui_focus = NONE;
#endif
    }
    if (gui_capture == slot)
        gui_capture = NONE;
}
static void gui_raise(int slot)
{
    int i = 0;
    while (i < gui_count && gui_order[i] != slot)
        i++;
    if (i == gui_count)
        gui_order[gui_count++] = slot;
    else
    {
        for (; i + 1 < gui_count; i++)
            gui_order[i] = gui_order[i + 1];
        gui_order[gui_count - 1] = slot;
    }
    gui_focus = slot;
    if (gui_views[slot].kind == GUI_EDIT)
        gui_last_editor144 = gui_views[slot].id;
    s.float_focus123 = 0;
    s.focus = F_EDITOR;
    s.editor_front = 0;
    TGadgetBlur();
    int modal149 = gui_modal149();
    if (modal149 >= 0 && modal149 != slot)
        gui_raise(modal149);
}
static int gui_dynamic217(u32 kind)
{
    return kind == GUI_EDIT || kind == GUI_CONSOLE || kind == GUI_PRINTSET209 ||
           kind == GUI_DBASEC;
}
static int gui_rows211(u32 kind)
{
    return gui_dynamic217(kind) ? H : 25;
}
static int gui_reply(int slot)
{
    rede_gui *r = &gui_request;
    int isedit = r->kind == GUI_EDIT ||
                 (slot >= 0 && gui_views[slot].id && gui_views[slot].kind == GUI_EDIT);
#ifndef REDE_DYNAMIC_CLIP
    if (isedit)
    {
        r->cliplen = (u32)s.cliplen;
        for (int i = 0; i < s.cliplen; i++)
            r->clip[i] = s.clip[i];
    }
#else
    if (isedit)
        r->cliplen = 0;
#endif
    u32 kind = r->kind;
    if (slot>=0 && gui_views[slot].id && r->op!=GUI_OPEN) kind=gui_views[slot].kind;
    r->rows=(u32)gui_rows211(kind);
    r->cols=gui_dynamic217(kind)?(u32)W:80u;
    if(r->op==GUI_MOUSE && r->x>=(int)r->cols)r->x=(int)r->cols-1;
    if (r->op==GUI_MOUSE && r->y>=(int)r->rows) r->y=(int)r->rows-1;
    int rc = RedeGuiCall(r);
#ifndef REDE_DYNAMIC_CLIP
    if (!rc && isedit && r->cliplen <= GUI_CLIP_CAP &&
        (r->status == GUI_LIVE || r->status == GUI_CLOSED))
    {
        s.cliplen = (int)r->cliplen;
        for (int i = 0; i < s.cliplen; i++)
            s.clip[i] = r->clip[i];
    }
#endif
    if (!rc && r->op != GUI_TICK && r->kind == GUI_CONSOLE &&
        (r->status == GUI_LIVE || r->status == GUI_CLOSED))
    {
        r->cwd_c[GUI_PATH - 1] = r->cwd_d[GUI_PATH - 1] = r->cwd_e[GUI_PATH - 1] = 0;
        dos_copy(dos.cwd, r->cwd_c);
        cd_copy56(cd_cwd56, r->cwd_d);
        dos_copy(dos_usb_cwd69, r->cwd_e);
        cd_active56 = r->cwd_drive == 'D';
        dos_usb_active69 = r->cwd_drive == 'E';
        dos_usb69.fat = r->cwd_media;
    }
    if (rc || r->status != GUI_LIVE)
    {
        if (slot >= 0)
            gui_remove(slot);
        return 0;
    }
    if (slot < 0)
        return 0;
    struct gui_view *v = &gui_views[slot];
    v->id = r->id;
    v->kind = r->kind;
    v->busy = r->kind == GUI_CONSOLE && r->console_busy;
    v->caret = r->caret;
    v->cols=(int)r->cols;v->rows=(int)r->rows;
    v->editor_flags = r->editor_flags;
    if (r->kind == GUI_TABLE && !v->path[0] && (r->op == GUI_KEY || r->op == GUI_MOUSE) &&
        r->path[0])
    {
        v->drive = r->drive;
        v->media = r->media;
        dos_copy(v->path, r->path);
    }
    for (unsigned i = 0; i < GUI_CELLS; i++)
        v->cells[i] = r->cells[i];
    if (r->capture)
        gui_capture = slot;
    else if (gui_capture == slot)
        gui_capture = NONE;
    return 1;
}
/* A FORM.ReadModal is desktop-modal, but the GUI RPC is not blocked. */
static int gui_modal149(void)
{
    for (unsigned i = 0; i < GUI_LIMIT; i++)
        if (gui_views[i].id && gui_views[i].kind == GUI_DBASEC &&
            (gui_views[i].editor_flags & GUI_EDIT_MODAL))
            return (int)i;
    return NONE;
}
static int gui_open_oom143(void)
{
    return gui_request.op == GUI_OPEN && gui_request.kind == GUI_EDIT &&
           gui_request.search_result == -1;
}
static int gui_launch(u32 kind, u32 drive, u32 media, const char *path)
{
    gui_request.search_result = 0;
    int slot = NONE;
    for (unsigned i = 0; i < GUI_LIMIT; i++)
    {
        struct gui_view *v = &gui_views[i];
        if (v->id && v->kind == kind && kind != GUI_CONSOLE && kind != GUI_EDIT &&
            kind != GUI_DBASEC &&
            (kind != GUI_TABLE ||
             (v->drive == drive && v->media == media && length(v->path) == length(path) &&
              fmt_equal((const u8 *)v->path, path, length(path)))))
        {
            slot = (int)i;
            break;
        }
    }
    if (slot < 0)
        for (unsigned i = 0; i < GUI_LIMIT; i++)
            if (!gui_views[i].id)
            {
                slot = (int)i;
                break;
            }
    rede_gui *r = &gui_request;
    *r = (rede_gui){0};
    if (slot < 0 || (unsigned)length(path) >= GUI_PATH)
    {
        r->kind = kind;
        r->status = GUI_FAILED;
        r->field = slot < 0 ? GUI_ERR_SLOTS229 : 0;
        return 0;
    }
    r->version = GUI_ABI;
    r->op = GUI_OPEN;
    r->kind = kind;
    r->drive = drive;
    r->media = media;
    for (int i = 0; i <= length(path); i++)
        r->path[i] = path[i];
    if (kind == GUI_EDIT && !path[0]) dos_copy(r->cwd_c,dos.cwd);
    if (kind == GUI_CONSOLE || (kind == GUI_TABLE && !path[0]))
    {
        r->cwd_drive = cd_active56 ? 'D' : dos_usb_active69 ? 'E' : 'C';
        r->cwd_media = dos_usb69.fat;
        dos_copy(r->cwd_c, dos.cwd);
        cd_copy56(r->cwd_d, cd_cwd56);
        dos_copy(r->cwd_e, dos_usb_cwd69);
    }
    if (!gui_reply(slot))
        return 0;
    struct gui_view *v = &gui_views[slot];
    v->drive = drive;
    v->media = media;
    for (int i = 0; i <= length(path); i++)
        v->path[i] = path[i];
    gui_raise(slot);
    if (r->help)
        gui_help(r->help);
    return 1;
}
static int gui_has_table(u32 drive, u32 media, const char *parent)
{
    int n = length(parent);
    for (unsigned i = 0; i < GUI_LIMIT; i++)
    {
        struct gui_view *v = &gui_views[i];
        if (v->id && (v->kind == GUI_TABLE || v->kind == GUI_EDIT) && v->path[0] &&
            v->drive == drive && v->media == media && n <= length(v->path) &&
            fmt_equal((const u8 *)parent, v->path, n) && (!n || !v->path[n] || v->path[n] == '/'))
            return 1;
    }
    return 0;
}
static void gui_begin(int slot, u32 op)
{
    gui_request = (rede_gui){0};
    gui_request.version = GUI_ABI;
    gui_request.op = op;
    gui_request.id = gui_views[slot].id;
}
static void gui_finish(int slot)
{
    if (!gui_reply(slot))
        return;
    if (gui_request.help)
        gui_help(gui_request.help);
    if (gui_request.console_edit && gui_views[slot].kind == GUI_CONSOLE)
    {
        char path[GUI_PATH];
        dos_copy(path, gui_request.path);
        u32 drive = gui_request.drive, media = gui_request.media;
        u32 kind = gui_request.console_edit == GUI_CONSOLE_TBLEDIT ? GUI_TABLE
                   : gui_request.console_edit == GUI_CONSOLE_DBRUN ? GUI_DBASEC : GUI_EDIT;
        if (!gui_launch(kind, drive, media, path))
            open_modal(gui_open_oom143() ? M_MEMORY143 : M_GUI_ERROR);
    }
}
static void gui_display211(void)
{
    gui_capture=NONE;
    for (unsigned i=0;i<GUI_LIMIT;i++)
        if(gui_views[i].id && gui_dynamic217(gui_views[i].kind)) {
            gui_begin((int)i,GUI_DISPLAY211);
            gui_finish((int)i);
        }
}
static int gui_save142(int slot, u32 op, u32 drive, u32 media, const char *path, int confirmed)
{
    gui_begin(slot, op);
    gui_request.drive = drive;
    gui_request.media = media;
    gui_request.field = confirmed;
    if (path)
        dos_copy(gui_request.path, path);
    if (!gui_reply(slot))
        return -1;
    int result = gui_request.search_result;
    gui_views[slot].save_pending = result == 3;
    if (result == 1)
    {
        struct gui_view *v = &gui_views[slot];
        v->drive = gui_request.drive;
        v->media = gui_request.media;
        dos_copy(v->path, gui_request.path);
    }
    return result;
}
static int gui_target141(void)
{
    if (gui_focus >= 0)
        return gui_focus;
    if (s.menu >= 0 && gui_menu_target)
        for (unsigned i = 0; i < GUI_LIMIT; i++)
            if (gui_views[i].id == gui_menu_target)
                return (int)i;
    return NONE;
}
static void gui_next141(int slot)
{
    if (!gui_count)
        return;
    int i = 0;
    while (i < gui_count && gui_order[i] != slot)
        i++;
    gui_raise(gui_order[i > 0 ? i - 1 : gui_count - 1]);
}
static void gui_edit_action141(int slot, int op)
{
    gui_begin(slot, GUI_EDIT_ACTION);
    gui_request.field = op;
    gui_finish(slot);
}
static void gui_key_flags198(u32 scan, u32 ch, u32 flags)
{
    int slot = gui_focus;
    if (slot < 0)
        return;
    gui_begin(slot, GUI_KEY);
    gui_request.scan = scan;
    gui_request.ch = ch;
    gui_request.field = (int)flags;
    gui_finish(slot);
}
static void gui_key(u32 scan, u32 ch)
{
    gui_key_flags198(scan, ch, 0);
}
static int gui_hit(int slot, int x, int y)
{
    u16 c;
    if (slot < 0 || x < 0 || x >= W || y < 1 || y >= H - 1)
        return 0;
    struct gui_view *v=&gui_views[slot];
    if(x>=v->cols||y>=v->rows-1)return 0;
    c=v->cells[y*v->cols+x];
    return c && c != GUI_SHADOW;
}
static int gui_mouse(int x, int y, int pressed, int held, int wheel, int right)
{
    int slot = gui_capture;
    if (slot < 0)
    {
        if (!pressed && !wheel && !right)
            return 0;
        for (int i = gui_count - 1; i >= 0; i--)
            if (gui_hit(gui_order[i], x, y))
            {
                slot = gui_order[i];
                break;
            }
    }
    if (slot < 0)
    {
        if (pressed || right)
            gui_focus = NONE;
        return 0;
    }
    if (pressed || right)
        gui_raise(slot);
    gui_begin(slot, GUI_MOUSE);
    gui_request.x = x;
    gui_request.y = y;
    gui_request.pressed = pressed;
    gui_request.held = held;
    gui_request.wheel = wheel;
    gui_request.right = right;
    gui_request.field = (int)gui_mouse_sequence;
    gui_finish(slot);
    return 1;
}
static void gui_tick140(void)
{
    for (unsigned i = 0; i < GUI_LIMIT; i++)
        if (gui_views[i].id)
        {
            if (gui_views[i].kind == GUI_CONSOLE && gui_views[i].busy)
            {
                gui_begin(i, GUI_TICK);
                gui_finish(i);
                s.dirty = 1;
            }
            else if (gui_views[i].kind == GUI_EDIT && gui_views[i].save_pending)
            {
                int rc = gui_save142(i, GUI_SAVE, 0, 0, 0, 0);
                if (rc != 3)
                {
                    s.dirty = 1;
                    if (rc < 0 || rc == 2)
                    {
                        gui_views[i].save_pending = 0;
                        open_modal(M_SAVE_ERROR142);
                    }
                }
            }
        }
}
static void gui_draw_modal149(void)
{
    int slot = gui_modal149();
    if (slot < 0)
        return;
    struct gui_view *v = &gui_views[slot];
    for (int j = W; j < W * (H - 1); j++)
    {
        int x=j%W,y=j/W;
        u16 c=(x<v->cols&&y<v->rows-1)?v->cells[y*v->cols+x]:0;
        if (c == GUI_SHADOW)
            s.frame[j] = (u16)((s.frame[j] & 255) | GUI_SHADOW);
        else if (c)
            s.frame[j] = c;
    }
    s.caret = v->caret<0||!v->cols||v->caret%v->cols>=W||v->caret/v->cols>=H-1?NONE:(v->caret/v->cols)*W+v->caret%v->cols;
}
static void gui_draw(void)
{
    for (int i = 0; i < gui_count; i++)
    {
        struct gui_view *v = &gui_views[gui_order[i]];
        for (int j = W; j < W * (H - 1); j++)
        {
            int x=j%W,y=j/W;
        u16 c=(x<v->cols&&y<v->rows-1)?v->cells[y*v->cols+x]:0;
            if (c == GUI_SHADOW)
                s.frame[j] = (u16)((s.frame[j] & 255) | GUI_SHADOW);
            else if (c)
                s.frame[j] = c;
        }
    }
    if (gui_focus >= 0){
        struct gui_view *v=&gui_views[gui_focus];
        s.caret=v->caret<0||!v->cols||v->caret%v->cols>=W||v->caret/v->cols>=H-1?NONE:(v->caret/v->cols)*W+v->caret%v->cols;
    }
}

/* Snapshot the active editor using explicit chunks, without using or modifying
 * the user's clipboard. Parsing and FORM ownership stay in DBASEC.EXE. */
static int gui_run_target144(void)
{
    if (gui_focus >= 0 && gui_views[gui_focus].kind == GUI_EDIT)
        return gui_focus;
    for (unsigned i = 0; i < GUI_LIMIT; i++)
        if (gui_views[i].id && gui_views[i].id == gui_last_editor144 &&
            gui_views[i].kind == GUI_EDIT)
            return (int)i;
    for (int i = gui_count - 1; i >= 0; i--)
        if (gui_views[gui_order[i]].kind == GUI_EDIT)
            return gui_order[i];
    return NONE;
}
/* Only the editor compiler can accept GUI_SOURCE_APPEND. A console-launched
   DBRUN owns its own log and VM even while F2 is used in another editor. */
static int gui_log145(void)
{
    for (unsigned i = 0; i < GUI_LIMIT; i++)
        if (gui_views[i].id && gui_views[i].kind == GUI_DBASEC && !gui_views[i].path[0])
            return (int)i;
    return NONE;
}
/* Keep the failure reason before closing a partial interpreter process. */
static int gui_run_error229;
static const char *gui_run_detail229(void)
{
    switch(gui_run_error229) {
    case 1:return "Select a program in the editor first.";
    case 2:return "Unable to read the editor source.";
    case 3:return "Unable to transfer program to DBASEC.";
    case 4:return "DBASEC failed while running the program.";
    case GUI_ERR_SLOTS229:return "No free application/process slot.";
    case GUI_ERR_SOURCE229:return "Cannot read or verify DBASEC.EXE.";
    case GUI_ERR_PE229:return "Invalid DBASEC PE32 image or metadata.";
    case GUI_ERR_MEMORY229:return "Not enough loader memory for DBASEC.";
    case GUI_ERR_IMPORT229:return "Unable to load/bind required DLLs.";
    case GUI_ERR_MAPPING229:return "Unable to map DBASEC image or stack.";
    case GUI_ERR_STACK229:return "Unable to allocate interpreter stack.";
    case GUI_ERR_CALL229:return "DBASEC entry call failed.";
    case GUI_ERR_REPLY229:return "Invalid DBASEC GUI response.";
    default:return "Check DBASEC.EXE and boot ISO version.";
    }
}
static int gui_run_reason229(int fallback)
{
    int code=gui_request.field;
    return gui_request.status==GUI_FAILED && code>=GUI_ERR_SLOTS229 && code<=GUI_ERR_REPLY229 ? code : fallback;
}
static int direct267;
static int gui_run144(int editor_slot)
{
    gui_run_error229=0;
    int dst = gui_log145(), reuse = dst >= 0, transfer = 0;
    if (gui_modal149() >= 0)
    {
        gui_raise(gui_modal149());
        return 1;
    }
    if (editor_slot < 0 || gui_views[editor_slot].kind != GUI_EDIT)
    {
        if (!reuse) {gui_run_error229=1;return 0;}
        gui_begin(dst, GUI_REFRESH);
        gui_request.pressed = 1;
        if (!gui_reply(dst)) {gui_run_error229=gui_run_reason229(4);return 0;}
        gui_raise(dst);
        return 1;
    }
    if (!reuse)
        for (unsigned i = 0; i < GUI_LIMIT; i++)
            if (!gui_views[i].id)
            {
                dst = (int)i;
                break;
            }
    if (dst < 0) {gui_run_error229=GUI_ERR_SLOTS229;return 0;}
    static u8 chunk[GUI_CLIP_CAP];
    int offset = 0, more = 1;
    while (more)
    {
        gui_run_error229=2;
        gui_begin(editor_slot, GUI_SOURCE);
        gui_request.field = offset;
        gui_request.pressed = offset == 0 && !reuse;
        if (!gui_reply(editor_slot))
            goto fail;
        int result = gui_request.search_result;
        unsigned n = gui_request.cliplen;
        if (result < 1 || result > 2 || n > GUI_CLIP_CAP || (!n && result == 2) ||
            offset > 0x7fffffff - (int)n)
            goto fail;
        for (unsigned i = 0; i < n; i++)
            chunk[i] = gui_request.clip[i];
        more = result == 2;
        if (!offset && !reuse)
        {
            int x = gui_request.x, y = gui_request.y + gui_request.held, w = gui_request.pressed;
            gui_request = (rede_gui){0};
            gui_request.version = GUI_ABI;
            gui_request.op = GUI_OPEN;
            gui_request.kind = GUI_DBASEC;
            gui_request.x = x;
            gui_request.y = y;
            gui_request.pressed = w;
            if (!gui_reply(dst)) {gui_run_error229=gui_run_reason229(0);return 0;}
            gui_raise(dst);
        }
        gui_begin(dst, GUI_SOURCE_APPEND);
        gui_request.pressed = offset == 0;
        if(!offset){
            struct gui_view *src218=&gui_views[editor_slot];
            gui_request.cwd_drive=src218->drive?src218->drive:'C';
            gui_request.cwd_media=src218->media;
            dos_copy(gui_request.cwd_c,src218->path);
            dos_copy(gui_request.cwd_d,src218->drive=='D'?cd_cwd56:src218->drive=='E'?dos_usb_cwd69:dos.cwd);
            gui_request.scan=menu_clock152;
            gui_request.field=direct267?2:!!(src218->editor_flags & GUI_EDIT_DIRTY220);
        }
        if(direct267) { more=0; n=0; }
        gui_request.cliplen = n;
        transfer = 1;
        for (unsigned i = 0; i < n; i++)
            gui_request.clip[i] = chunk[i];
        if (!gui_reply(dst)) {gui_run_error229=gui_run_reason229(3);goto fail;}
        if (gui_request.search_result < 0)
        {
            more = 0;
            break;
        }
        offset += (int)n;
    }
    gui_begin(dst, GUI_RUN);
    if (!gui_reply(dst)) {gui_run_error229=gui_run_reason229(4);goto fail;}
    gui_raise(dst);
    gui_run_error229=0;
    return 1;
fail:
    if ((!reuse || transfer) && gui_views[dst].id)
    {
        gui_begin(dst, GUI_CLOSE);
        gui_finish(dst);
    }
    return 0;
}

#ifdef REDE_PRINT207
#include "../../userland/printing/editor_print207.h"
/* Return -1 if staging fails, -2 if a complete job cannot be dispatched. */
static int gui_print207(int slot)
{
    if(slot<0||gui_views[slot].kind!=GUI_EDIT)return -1;
    if((unsigned)gui_count>=GUI_LIMIT)return -1;
    gui_begin(slot,GUI_PRINT207);
    if(!gui_reply(slot)||gui_request.search_result!=1)return -1;
    char path[22];
    if(!editor_print_path207((unsigned)gui_request.field,path))return -1;
    return gui_launch(GUI_CONSOLE,0,0,path)?1:-2;
}
#endif
