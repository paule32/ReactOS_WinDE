/* One executable per application role. All original editor/settings actions
 * run in this process, not in SHELL32. The shell receives only cells/caret. */
#include "../../userland/shell32/gui.h"
#if defined(REDE_PRINT207) && (GUI_ROLE==7 || GUI_ROLE==8)
#include "../../userland/printing/editor_print207.h"
#include "../../userland/printing/rich215.h"
#endif
#ifndef GUI_ROLE
#error GUI_ROLE is required
#endif
#if GUI_ROLE==6
/* Search non-deleted records, including the currently edited record. Save
 * only when navigation is required, as with ordinary cursor navigation. */
static struct
{
    u32 next;
    int active, field, len;
    char term[GUI_PATH];
} find140;
static int db_find_step140(void)
{
    if (!find140.active)
        return -1;
    int field = find140.field, n = find140.len, width = db.f[field].width, off = db.f[field].off;
    /* Bounded work per cooperative callback, even on large DBF files. */
    for (unsigned step = 0; step < 32 && find140.next < db.count; step++)
    {
        u32 row = find140.next++;
        u8 *data = db.data;
        if (row != (u32)db.row)
        {
            if (db_read(db.head + row * (u32)db.rec, db.scratch, db.rec))
            {
                find140.active = 0;
                return -1;
            }
            data = db.scratch;
        }
        if (data[0] != ' ')
            continue;
        for (int j = 0; j <= width - n; j++)
            if (fmt_equal(data + off + j, find140.term, n))
            {
                find140.active = 0;
                if (row != (u32)db.row && (db_save() || db_load((int)row)))
                    return -1;
                db.col = field;
                db.pos = j;
                db_visible();
                db.msg = "Text found.";
                return 1;
            }
    }
    if (find140.next < db.count)
        return 2;
    find140.active = 0;
    return 0;
}
static int db_find140(int field, const char *term)
{
    int n = length(term);
    find140.active = 0;
    if (field < 0 || field >= db.fields || !n || (unsigned)n >= GUI_PATH)
        return -1;
    if (n > db.f[field].width)
        return 0;
    find140.active = 1;
    find140.next = 0;
    find140.field = field;
    find140.len = n;
    for (int i = 0; i <= n; i++)
        find140.term[i] = term[i];
    return db_find_step140();
}

#endif
#if GUI_ROLE==7
#include "console_window.inc"
#elif GUI_ROLE==8
#include "editor_child.inc"
#endif
static u32 child_kind, child_id;
static int child_started;
static int child_open(rede_gui *r)
{
#if GUI_ROLE==1
    dns_show114();
    return 1;
#elif GUI_ROLE==2
    nic_show121(r->kind == GUI_NIC_B);
    return 1;
#elif GUI_ROLE==4
    ftp_show122();
    return 1;
#elif GUI_ROLE==5
    if (r->drive == 'D')
    {
        cd_active56 = 1;
        cd_copy56(cd_cwd56, r->path);
    }
    else if (r->drive == 'E')
    {
        if (shell_mount_drive69(&dos_usb69, &dos.capacity, 'E') || dos_usb69.fat != r->media)
            return 0;
        dos_usb_active69 = 1;
        of_copy(dos_usb_cwd69, r->path);
    }
    else if (r->drive == 'C')
        of_copy(dos.cwd, r->path);
    td_show();
    return 1;
#elif GUI_ROLE==6
    if (!r->path[0])
    {
        dos_copy(dos.cwd, r->cwd_c);
        cd_copy56(cd_cwd56, r->cwd_d[0] ? r->cwd_d : "D:/");
        dos_copy(dos_usb_cwd69, r->cwd_e);
        cd_active56 = r->drive == 'D';
        dos_usb_active69 = r->drive == 'E';
        dos_usb69.fat = r->media;
        of_show();
        return 1;
    }
    fatfile f = {0};
    fat32 *fs = &dos_fs;
    of_copy(db.path, r->path);
    if (r->drive == 'D')
    {
        rede_cd56 q;
        if (!cd_request56(&q, r->path) || RedeCdStat(&q) || (q.attr & 16))
            return 0;
        db_cd = 1;
        f.size = q.size;
    }
    else
    {
        if (r->drive == 'E')
        {
            if (shell_mount_drive69(&dos_usb69, &dos.capacity, 'E') || dos_usb69.fat != r->media)
                return 0;
            fs = &dos_usb69;
        }
        else if (dos_mount())
            return 0;
        if (fat_open(fs, r->path, &f))
            return 0;
    }
    return !db_open(r->path, f);
#elif GUI_ROLE==7
    dos_copy(dos.cwd, r->cwd_c);
    cd_copy56(cd_cwd56, r->cwd_d[0] ? r->cwd_d : "D:/");
    dos_copy(dos_usb_cwd69, r->cwd_e);
    cd_active56 = r->cwd_drive == 'D';
    dos_usb_active69 = 0;
    if (r->cwd_drive == 'E' && !shell_mount_drive69(&dos_usb69, &dos.capacity, 'E') &&
        dos_usb69.fat == r->cwd_media)
        dos_usb_active69 = 1;
    cw141.x = 4 + (int)((r->id - 1) % 5) * 2;
    cw141.y = 2 + (int)((r->id - 1) % 5);
    dos_show();
#ifdef REDE_NC296_START
    if((unsigned)r->field==GUI_NC_OPEN296){
        cw141.w=clamp(r->pressed,24,W);cw141.h=clamp(r->held,5,H-2);
        cw141.x=clamp(r->x,2-cw141.w,W-2);cw141.y=clamp(r->y,1,H-2);
    }
    nc_start296(&nc_text296_state,dos.cwd,cd_cwd56,cd_active56?'D':'C');
#endif
#ifdef REDE_PRINT207
    if (r->path[0])
    {
        char arg[64];
        if (!editor_print_command207(r->path,arg))return 0;
        dos_line("Print: local spool job retained for recovery.");
        dos_app_command70("SPOOLSV",arg);
    }
#endif
    return 1;
#elif GUI_ROLE==8
    return edit_open141(r);
#else
#error unknown GUI role
#endif
}
static int child_live(void)
{
#if GUI_ROLE==1
    return dnsui114.open;
#elif GUI_ROLE==2
    return nicui121.open;
#elif GUI_ROLE==4
    return ftpui122.open;
#elif GUI_ROLE==5
    return td.open;
#elif GUI_ROLE==6
    return db.open || of.open;
#elif GUI_ROLE==7
    return dos.open;
#elif GUI_ROLE==8
    return ed->open;
#else
    return db.open;
#endif
}
static void child_key(u32 scan, u32 ch, u32 flags)
{
    (void)flags;
#if GUI_ROLE==1
    dns_key114(scan, ch);
#elif GUI_ROLE==2
    nic_key121(scan, ch);
#elif GUI_ROLE==4
    ftp_key122(scan, ch);
#elif GUI_ROLE==5 || GUI_ROLE==6
    if (s.help_open)
    {
        help_key(scan, ch);
        return;
    }
    if (of.open)
        of_key(scan, ch);
    else
#if GUI_ROLE==5
        td_key(scan, ch);
#else
        db_key(scan, ch);
#endif
#elif GUI_ROLE==7
    if (scan == 0x3b && !dos.confirm
#ifdef REDE_DOS_BATCH
        && !dos.paused
#endif
    )
        gui_child_topic = 5;
    else
        dos_key(scan, ch);
#elif GUI_ROLE==8
    edit_key141(scan, ch, flags);
#else
    db_key(scan, ch);
#endif
}
static void child_mouse(rede_gui *r)
{
    int x = r->x, y = r->y, pressed = r->pressed, held = r->held, wheel = r->wheel;
#if GUI_ROLE==1
    (void)wheel;
    dns_mouse114(x, y, pressed, held);
#elif GUI_ROLE==2
    (void)wheel;
    nic_mouse121(x, y, pressed, held);
#elif GUI_ROLE==4
    ftp_mouse122(x, y, pressed, held, wheel);
#elif GUI_ROLE==5 || GUI_ROLE==6
    if (s.help_open)
    {
        int dx = x * 8 - s.mx, dy = y * 16 - s.my;
        help_mouse(x, y, dx, dy, pressed, held, wheel);
        s.mx = x * 8;
        s.my = y * 16;
    }
    else if (of.open)
    {
        if (r->right)
            of_right130(x, y);
        else
            of_mouse(x, y, pressed, held, wheel);
    }
    else
#if GUI_ROLE==5
        td_mouse(x, y, pressed, held, wheel);
#else
        db_mouse(x, y, pressed, held, wheel);
#endif
#elif GUI_ROLE==7
    cw_mouse141(x, y, pressed, held, wheel);
#elif GUI_ROLE==8
    edit_mouse141(r);
#else
    db_mouse(x, y, pressed, held, wheel);
#endif
}
static int child_capture(void)
{
#if GUI_ROLE==1
    return !!(dnsui114.drag || dnsui114.capture);
#elif GUI_ROLE==2
    return !!(nicui121.drag || nicui121.capture != NONE);
#elif GUI_ROLE==4
    return !!(ftpui122.drag || ftpui122.scroll || ftpui122.capture != NONE);
#elif GUI_ROLE==5
    return !!(td.drag || of.drag || of.scroll || of.button || s.drag || s.button_capture != NONE);
#elif GUI_ROLE==6
    return !!(db.drag || of.drag || of.scroll || of.button || s.drag || s.button_capture != NONE);
#elif GUI_ROLE==7
    return cw141.drag != 0;
#elif GUI_ROLE==8
    return !!(s.drag || s.context || s.modal || s.button_capture != NONE);
#else
    return !!db.drag;
#endif
}
static void child_draw(void)
{
    for (int i = 0; i < MAX_W213 * MAX_H211; i++)
        s.frame[i] = 0;
    s.caret = NONE;
    work_clip = 1;
#if GUI_ROLE==1
    s.float_focus123 = 3;
    dns_draw114();
#elif GUI_ROLE==2
    s.float_focus123 = 4 + nic_selected126;
    nic_draw121();
#elif GUI_ROLE==4
    s.float_focus123 = 1;
    ftp_draw122();
#elif GUI_ROLE==5
    td_draw();
    if (of.open)
        of_draw();
    if (s.help_open)
        draw_help();
#elif GUI_ROLE==6
    if (of.open)
        of_draw();
    else
        db_draw();
    if (s.help_open)
        draw_help();
#elif GUI_ROLE==7
    cw_draw141();
#elif GUI_ROLE==8
    editor(1);
    edit_title142();
    if (s.context)
        draw_context();
    if (s.modal)
        draw_modal();
#else
    db_draw();
#endif
    work_clip = 0;
}
int gui_entry(rede_gui *r)
{
    if (!r || r->version != GUI_ABI || r->op < GUI_OPEN || (r->op > GUI_RUN && r->op != GUI_PRINT207 && r->op != GUI_DISPLAY211) || !r->id)
        return -1;
    if (r->kind != GUI_ROLE && !(GUI_ROLE == 2 && r->kind == GUI_NIC_B))
        return -1;
    int rows211 = ((r->rows==43 || r->rows==50 || r->rows==60) && (GUI_ROLE==7 || GUI_ROLE==8)) ? (int)r->rows : 25;
    int cols213 = r->cols==132 && (GUI_ROLE==7 || GUI_ROLE==8) ? 132 : 80;
    int changed211 = rows211 != H || cols213 != W;
    display_cols213=cols213;
    display_rows211=rows211;
    if (r->op == GUI_OPEN)
    {
        if (child_started)
            return -1;
        child_started = 1;
        child_id = r->id;
        child_kind = r->kind;
        ed = &s.windows[0];
        s.active = NONE;
        s.menu = NONE;
        s.button_capture = NONE;
        s.caret = NONE;
        mo_open(&s.catalog, embedded_help, (u32)sizeof(embedded_help));
        if (!child_open(r))
        {
            r->status = GUI_FAILED;
            return 0;
        }
    }
    else if (!child_started || r->id != child_id || r->kind != child_kind)
        return -1;
    gui_child_topic = 0;
    if (changed211 && r->op!=GUI_OPEN) {
#if GUI_ROLE==8
        s.drag=DR_NONE;s.context=0;s.button_capture=NONE;
        if(edit_zoom151.maximized)geometry(0,1,W,H-2);
        else geometry(ed->x,ed->y,ed->w,ed->h);
        s.modaly=clamp(s.modaly,1,max(1,H-1-DIALOG_H));
#elif GUI_ROLE==7
        cw141.x=clamp(cw141.x,2-cw141.w,W-2);cw141.w=clamp(cw141.w,24,W);cw141.y=clamp(cw141.y,1,H-2);cw141.h=clamp(cw141.h,5,H-2);cw141.drag=0;
#endif
    }
#if GUI_ROLE==8
 #ifndef REDE_DYNAMIC_EDITOR
    if (r->cliplen > GUI_CLIP_CAP)
        return -1;
    s.cliplen = (int)r->cliplen;
    for (int i = 0; i < s.cliplen; i++)
        s.clip[i] = r->clip[i];
#endif
#endif
#if GUI_ROLE==6
    int choosing_table = of.open;
#endif
    if (r->op == GUI_KEY)
        child_key(r->scan, r->ch, (u32)r->field);
    else if (r->op == GUI_MOUSE)
    {
        if (r->x < 0 || r->x >= W || r->y < 0 || r->y >= H)
            return -1;
        child_mouse(r);
    }
    else if (r->op == GUI_CLOSE)
    {
#if GUI_ROLE==7
        cw_close141();
#elif GUI_ROLE==8
        edit_action141(GUI_ED_CLOSE);
#else
        child_key(0x3e, 27, 0);
#endif
    }
#if GUI_ROLE==7
    else if (r->op == GUI_TICK){
        dos_app_tick70();
#ifdef REDE_SHELL54
        nc_tick298(&nc_text296_state);
#endif
    }
#endif
#if GUI_ROLE==8
    else if (r->op == GUI_FIND)
        r->search_result = edit_find141(r->path);
    else if (r->op == GUI_EDIT_ACTION)
        edit_action141(r->field);
    else if (r->op == GUI_SAVE || r->op == GUI_SAVE_AS)
        r->search_result = edit_save142(r);
#ifdef REDE_PRINT207
    else if (r->op == GUI_PRINT207)
    {
        r->field = 0;
        r->search_result = 0;
        if (!s.modal && ed->len > 0 && (u32)ed->len <= PRINT207_MAX)
        {
            int n=length(document142.path);int rich=n>=4&&dos_eq(document142.path+n-4,".RPT");
            const u8 *data=edit_flat143(); unsigned len=(u32)ed->len,id=0;
            if(rich) id=editor_print214(data,len,1);
            else {
                int styled=0;(void)r215_dbase(data,len,0,0,&styled);
                if(!styled)id=editor_print214(data,len,0);
                else {char *markup=TEXT143_ALLOC(PRINT207_MAX);
                    if(markup){unsigned z=r215_dbase(data,len,markup,PRINT207_MAX,&styled);
                        if(z){rich=1;id=editor_print214((const u8*)markup,z,1);}
                        TEXT143_FREE(markup);
                    }
                }
            }
            r->field=(int)(id?(id|(rich?0x10000u:0)):0);
            r->search_result = r->field != 0;
        }
    }
#endif
    else if (r->op == GUI_SOURCE)
    {
        int off = r->field;
        r->cliplen = 0;
        r->search_result = -1;
        if (off >= 0 && off <= ed->len)
        {
            if (!off && r->pressed && !edit_zoom151.maximized)
            { /* Leave six log rows plus its bottom shadow. */
                int y = clamp(ed->y, 1, 17 - MINH);
                geometry(ed->x, y, ed->w, min(ed->h, 17 - y));
            }
            int n = min(ed->len - off, GUI_CLIP_CAP);
            const u8 *data = edit_flat143();
            for (int i = 0; i < n; i++)
                r->clip[i] = data[off + i];
            r->cliplen = (u32)n;
            r->search_result = off + n < ed->len ? 2 : 1;
            r->x = ed->x;
            r->y = ed->y;
            r->pressed = ed->w;
            r->held = ed->h;
        }
    }

 #ifdef REDE_DYNAMIC_EDITOR
    if (r->op != GUI_SOURCE)
        r->cliplen = 0;
    r->editor_flags = (edit_changed142() ? GUI_EDIT_DIRTY220 : 0) |
                      (selection() ? GUI_EDIT_SELECTED : 0) | (s.modal ? GUI_EDIT_MODAL : 0) |
                      (ed->large.cursor ? GUI_EDIT_UNDO : 0) |
                      (ed->large.cursor < ed->large.history_len ? GUI_EDIT_REDO : 0);
#else
    r->cliplen = (u32)s.cliplen;
    for (int i = 0; i < s.cliplen; i++)
        r->clip[i] = s.clip[i];
    r->editor_flags = (edit_changed142() ? GUI_EDIT_DIRTY220 : 0) |
                      (selection() ? GUI_EDIT_SELECTED : 0) | (s.modal ? GUI_EDIT_MODAL : 0);
#endif
#endif
#if GUI_ROLE==6
    else if (r->op == GUI_FIELDS)
    {
        r->field_count = db.fields;
        for (int i = 0; i < db.fields; i++)
            for (int j = 0; j < 12; j++)
                r->fields[i][j] = db.f[i].name[j];
        r->field = db.col;
    }
    else if (r->op == GUI_FIND)
    {
        r->search_result = db_find140(r->field, r->path);
    }
    else if (r->op == GUI_FIND_MORE) r->search_result = db_find_step140();
    else if (r->op == GUI_FIND_CANCEL)
    {
        find140.active = 0;
        r->search_result = 0;
    }
    if (choosing_table && db.open)
    {
        r->drive = of_cd ? 'D' : of_usb69 ? 'E' : 'C';
        r->media = of_usb69 ? of_usbfs69.fat : 0;
        dos_copy(r->path, db.path);
    }
#endif
#if GUI_ROLE==4
    else if (r->op == GUI_REFRESH) ftp_show122();
#endif
#if GUI_ROLE==7
    r->cwd_drive = cd_active56 ? 'D' : dos_usb_active69 ? 'E' : 'C';
    r->cwd_media = dos_usb69.fat;
    r->console_busy = dos_app_status70 != 0;
#ifdef REDE_SHELL54
    r->console_busy |= nc_job298.active != 0 || (nc_text296_state.active&&(nc_text296_state.queue300||nc_text296_state.last_job300));
#endif
    dos_copy(r->cwd_c, dos.cwd);
    cd_copy56(r->cwd_d, cd_cwd56);
    dos_copy(r->cwd_e, dos_usb_cwd69);
    r->console_edit = console_edit142;
    console_edit142 = 0;
    if (r->console_edit)
    {
        r->drive = console_edit_drive142;
        r->media = console_edit_media142;
        dos_copy(r->path, console_edit_path142);
        if(r->console_edit==GUI_NC296){r->x=cw141.x;r->y=cw141.y;r->pressed=cw141.w;r->held=cw141.h;}
    }
#endif
    r->help = gui_child_topic;
    r->capture = 0;
    r->caret = NONE;
    if (!child_live())
    {
        r->status = GUI_CLOSED;
        return 0;
    }
    child_draw();
    r->status = GUI_LIVE;
    r->capture = child_capture();
    r->caret = s.caret >= W && s.caret < W * (H - 1) ? s.caret : NONE;
    for (unsigned i = 0; i < GUI_CELLS; i++)
        r->cells[i] = i<(unsigned)(W*H)?s.frame[i]:0;
    return 0;
}
