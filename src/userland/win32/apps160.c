/* Independent PE32 models, using only the file/syscall interface. */
#include "apps160.h"
#ifdef REDE_GFXMON296
#include "gfxmon302.h"
static gfx302_history history302;
static video292_sample previous296;
#endif
#ifdef REDE_DEVMGR295
#include "devmgr301.h"
static unsigned devpage295, devopen301, devdetail301;
#endif
#include "../shell32/fsproxy.h"
#include "../shell32/heap.h"
#ifndef APP160_ROLE
#error APP160_ROLE required
#endif
static void cp(char *d, unsigned cap, const char *s)
{
    unsigned i = 0;
    while (i + 1 < cap && s[i])
    {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
static int eq160(const char *a, const char *b)
{
    while (*a && *b)
    {
        char x = *a++, y = *b++;
        if (x >= 'a' && x <= 'z')
            x -= 32;
        if (y >= 'a' && y <= 'z')
            y -= 32;
        if (x != y)
            return 0;
    }
    return !*a && !*b;
}
static unsigned len(const char *s)
{
    unsigned n = 0;
    while (s[n])
        n++;
    return n;
}
static void zero160(void *p, unsigned n)
{
    unsigned char *b = p;
    while (n--)
        *b++ = 0;
}
static void add(char *d, unsigned cap, const char *s)
{
    unsigned n = len(d);
    if (n < cap)
        cp(d + n, cap - n, s);
}
static void dec(char *d, unsigned v)
{
    char b[11];
    unsigned n = 0;
    do
    {
        b[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        *d++ = b[--n];
    *d = 0;
}
static void reset_view(panel159_wire *w)
{
    w->mode = w->adapter = w->available = w->automatic = w->focus = w->help = w->selected = 0;
    zero160(w->fields, sizeof w->fields);
    zero160(w->lines, sizeof w->lines);
    w->status[0] = 0;
}
#ifdef REDE_DISPLAY350
#include "display_panel350.h"
#endif
#if APP160_ROLE==6 || APP160_ROLE==8
static char path[256], names[12][256];
static unsigned attrs[12], sizes[12], page, count, sel, cd, preview;
static unsigned last_click, last_tick;
#if APP160_ROLE==8
/* Enumerate the immutable ISO directory once per viewer instance. Keep the
 * names and sizes in Ring 3, not in the window manager or kernel heap. */
struct font_file237 { char name[256]; unsigned size; };
static struct font_file237 *font_files237;
static unsigned font_total237, font_rows237=12;
static int font_index237(void)
{
    if (font_files237) HeapFree(GetProcessHeap(), 0, font_files237);
    font_files237 = HeapAlloc(GetProcessHeap(), 0, FONT237_LIMIT * sizeof *font_files237);
    font_total237=0;
    if (!font_files237) return 0;
    rede_cd56 r = {0};
    r.version=REDE54_ABI; r.op=R56_NEXT;
    cp(r.path, sizeof r.path, path);
    while (font_total237 < FONT237_LIMIT) {
        if (RedeCdNext(&r)) { font_total237=0; return 0; }
        if (!r.result) break;
        unsigned n=len(r.name);
        if ((r.attr & 16) || n<4 || !eq160(r.name+n-4, ".ttf")) continue;
        cp(font_files237[font_total237].name, 256, r.name);
        font_files237[font_total237++].size=r.size;
    }
    return 1;
}
static unsigned font_max237(void)
{
    return font_total237>font_rows237 ? font_total237-font_rows237 : 0;
}
#endif
static int cat(char *d, unsigned cap, const char *base, const char *name)
{
    unsigned n = len(base), m = len(name);
    if (n + m + 2 > cap)
        return 0;
    cp(d, cap, base);
    if (n && d[n - 1] != '/')
        d[n++] = '/';
    cp(d + n, cap - n, name);
    return 1;
}
static void shortname160(char *d, const char *s)
{
    unsigned n = 0;
    for (unsigned i = 0; i < 8 && s[i] != ' '; i++)
        d[n++] = s[i];
    if (s[8] != ' ')
    {
        d[n++] = '.';
        for (unsigned i = 8; i < 11 && s[i] != ' '; i++)
            d[n++] = s[i];
    }
    d[n] = 0;
}
static int fat_command160(char *out, unsigned cap, const char *base, const char *name)
{
    cp(out, cap, "C:/");
    for (const char *p = base; *p;)
    {
        char n[16];
        shortname160(n, p);
        if (len(out) + len(n) + 2 > cap)
            return 0;
        add(out, cap, n);
        add(out, cap, "/");
        p += 11;
        if (*p == '/')
            p++;
        else if (*p)
            return 0;
    }
    char n[16];
    shortname160(n, name);
    if (len(out) + len(n) + 1 > cap)
        return 0;
    add(out, cap, n);
    return 1;
}
static int list160(void)
{
    count = 0;
#if APP160_ROLE==8
    if (page>font_max237()) page=font_max237();
    while (font_files237 && count<font_rows237 && page+count<font_total237) {
        cp(names[count], 256, font_files237[page+count].name);
        attrs[count]=0;
        sizes[count]=font_files237[page+count].size;
        count++;
    }
    if (sel>=count) sel=count?count-1:0;
    return font_files237 != 0;
#else
    if (cd)
    {
        rede_cd56 r = {0};
        r.version = REDE54_ABI;
        r.op = R56_NEXT;
        cp(r.path, sizeof r.path, path);
        unsigned skip = page * 12;
        while (count < 12)
        {
            if (RedeCdNext(&r))
                return 0;
            if (!r.result)
                break;
            if (skip)
            {
                skip--;
                continue;
            }
            cp(names[count], 256, r.name);
            attrs[count] = r.attr;
            sizes[count++] = r.size;
        }
    }
    else
    {
        rede_request54 r = {0};
        r.version = REDE54_ABI;
        r.op = R54_MOUNT;
        if (RedeFsCall(&r))
            return 0;
        rede_dirent54 e[12];
        zero160(&r, sizeof r);
        r.version = REDE54_ABI;
        r.op = R54_LIST;
        r.offset = page * 12;
        r.length = 12;
        r.buffer = (uint32_t)(uintptr_t)e;
        cp(r.path, sizeof r.path, path);
        if (RedeFsCall(&r) || r.result > 12)
            return 0;
        count = r.result;
        for (unsigned i = 0; i < count; i++)
        {
            cp(names[i], 256, e[i].name);
            attrs[i] = e[i].attr;
            sizes[i] = e[i].size;
        }
    }
    if (sel >= count)
        sel = count ? count - 1 : 0;
    return 1;
#endif
}
static void parent160(void)
{
    unsigned n = len(path), root = cd ? 3 : 0;
    if (n <= root)
        return;
    while (n > root && path[n - 1] != '/')
        n--;
    path[n > root ? n - 1 : root] = 0;
    page = sel = preview = 0;
}
static int read160(const char *name, void *b, unsigned n, unsigned offset, unsigned *got)
{
    char full[256];
    if (!cat(full, sizeof full, path, name))
        return 0;
    if (cd)
    {
        rede_cd56 r = {0};
        r.version = REDE54_ABI;
        r.op = R56_READ;
        r.offset = offset;
        r.length = n;
        r.buffer = (uint32_t)(uintptr_t)b;
        cp(r.path, 256, full);
        if (RedeCdRead(&r) || r.result > n)
            return 0;
        *got = r.result;
        return 1;
    }
    rede_request54 r = {0};
    r.version = REDE54_ABI;
    r.op = R54_READ;
    r.offset = offset;
    r.length = n;
    r.buffer = (uint32_t)(uintptr_t)b;
    cp(r.path, 256, full);
    if (RedeFsCall(&r) || r.result > n)
        return 0;
    *got = r.result;
    return 1;
}
#endif
#if APP160_ROLE==6
#include "../shell32/nc296.h"
#include "explorer168.h"
#endif
#if APP160_ROLE==8
static raster_work workspace;
static unsigned char *font_data;
static unsigned font_size, character = 'A', glyph_ready, glyph_char;
static ttf face;
static unsigned char glyph_mask[4096];
static unsigned char samples168[3][FONT168_H][FONT168_STRIDE];
static void font_samples168(void);
static int memread(void *c, u32 pos, void *out, u32 n)
{
    (void)c;
    if (pos > font_size || n > font_size - pos)
        return -1;
    for (u32 i = 0; i < n; i++)
        ((u8 *)out)[i] = font_data[pos + i];
    return 0;
}
static int load_font(void)
{
    glyph_ready = 0;
    glyph_char = 0;
    if (!count || attrs[sel] & 16 || !sizes[sel])
        return 0;
    unsigned size = sizes[sel];
    unsigned char *p = HeapAlloc(GetProcessHeap(), 0, size);
    if (!p)
        return 0;
    for (unsigned i = 0; i < size;)
    {
        unsigned n = size - i;
        if (n > 4096)
            n = 4096;
        unsigned got;
        if (!read160(names[sel], p + i, n, i, &got) || got != n)
        {
            HeapFree(GetProcessHeap(), 0, p);
            return 0;
        }
        i += n;
    }
    if (font_data)
        HeapFree(GetProcessHeap(), 0, font_data);
    font_data = p;
    font_size = size;
    if (ttf_open(&face, 0, memread, font_size))
    {
        HeapFree(GetProcessHeap(), 0, font_data);
        font_data = 0;
        font_size = 0;
        return 0;
    }
    font_samples168();
    return 1;
}
static void font_samples168(void)
{
    static const char sentence[] = "The quick Fox jumps over the lazy brown bear.";
    static const unsigned px[3] = {12, 18, 26};
    unsigned char alpha[32 * 32], box[10];
    zero160(samples168, sizeof samples168);
    for (unsigned k = 0; k < 3; k++)
    {
        unsigned x = 0;
        for (unsigned i = 0; sentence[i] && x < FONT168_W; i++)
        {
            u32 g, off, n;
            u16 adv;
            if (ttf_glyph(&face, (unsigned char)sentence[i], &g) || ttf_advance(&face, g, &adv))
                continue;
            if (!ttf_outline(&face, g, &off, &n) && n >= 10 && !memread(0, off, box, 10) &&
                !ttf_raster_simple(&face, g, px[k], alpha, 32, 32, &workspace))
            {
                int ymax = (int16_t)((unsigned)box[8] * 256 + box[9]);
                int xmin = (int16_t)((unsigned)box[2] * 256 + box[3]);
                int y0 = (int)px[k] - ymax * (int)px[k] / (int)face.units;
                int x0 = (int)x + xmin * (int)px[k] / (int)face.units;
                for (int y = 0; y < 32; y++)
                    for (int j = 0; j < 32; j++)
                    {
                        int xx = x0 + j, yy = y0 + y;
                        if (xx >= 0 && xx < (int)FONT168_W && yy >= 0 && yy < (int)FONT168_H &&
                            alpha[y * 32 + j] >= 96)
                            samples168[k][yy][xx / 8] |= (unsigned char)(1u << (xx & 7));
                    }
            }
            x += ((unsigned)adv * px[k] + face.units / 2) / face.units;
        }
    }
}
#endif
#if APP160_ROLE==7
/* Compile the existing DOS command model for Ring 3, not the native kernel
 * network/device code. All FAT operations below use checked syscalls. */
#include "../shell32/app.h"
#define REDE_GUI_CONSOLE160 1
#include "../../native/console.h"
static char gui_network_prompt169[32];
static unsigned gui_drive164(void);
static char *gui_prompt164(con_state *, char *);
static int gui_command164(con_state *, fat32 *, const char *, const char *);
static int gui_dbrun268(con_state *, const char *);
static int gui_nc296(con_state *,const char *,const char *);
#include "../../native/console.c"
#include "dos164.inc"
#include "../shell32/nc296.h"
static nc_state296 nc_gui296;
static unsigned nc_request296;
#ifdef REDE_NC296_START
static unsigned nc_nested296;
static char nc_init_c296[256],nc_init_d296[256];
#endif
static int gui_nc296(con_state *s,const char *cmd,const char *arg)
{
    if(!nc_command296(cmd,2))return 0;
    if(*arg)con_output(s,"Usage: NC32");
    else {
#ifdef REDE_NC296_START
        nc_start296(&nc_gui296,s->path,dos_cd164,dos_drive164);
#else
        nc_request296=1;
#endif
    }
    return 1;
}
static void nc_gui_put296(void *ctx,unsigned x,unsigned y,char ch,unsigned a)
{(void)a;dos164_wire *w=ctx;w->cells[y][x]=ch;}
static unsigned gui_drive164(void)
{
    return dos_drive164;
}
static con_state state;
static fat32 fs;
#include "fileargs261.h"
static unsigned net_status169, net_program169, net_used169, net_partial_used169;
static char net_input169[96], net_partial169[CON_LINE];
static const char *const net_names169[] = {"PING", "IPCONFIG", "FTP", "AUDIOTST", "MODPLAY", "SIDPLAY", "FORMAT", "DISKINFO", "CHKDSK", "PRINT", "SPOOLSV", "PRINTMGR", "ROUTE", "ARP", "TRACERT", "NSLOOKUP", "NETSTAT", "TELNET", "FTPSRV", "NETDUMP", COMMANDS261(SHORT261)};
static void net_wipe169(void *p, unsigned n)
{
    volatile unsigned char *d = p;
    while (n--)
        *d++ = 0;
}
static void net_clear_input169(void)
{
    net_wipe169(net_input169, sizeof net_input169);
    net_used169 = 0;
    net_wipe169(state.input, sizeof state.input);
    state.input_len = state.edit = 0;
}
static void net_view_input169(void)
{
    for (unsigned i = 0; i < net_used169; i++)
        state.input[i] = net_status169 == APP70_SECRET ? '*' : net_input169[i];
    state.input[net_used169] = 0;
    state.input_len = state.edit = net_used169;
}
static void net_flush169(void)
{
    if (net_partial_used169)
    {
        net_partial169[net_partial_used169] = 0;
        con_output(&state, net_partial169);
        net_partial_used169 = 0;
    }
}
static void net_receive169(panel159_wire *w, unsigned n, unsigned status)
{
    const char *data = (const char *)w->lines;
    for (unsigned i = 0; i < n; i++)
    {
        unsigned char ch = (unsigned char)data[i];
        if (ch == 13)
            continue;
        if (ch == 10)
        {
            if (net_partial_used169)
                net_flush169();
            else
                con_output(&state, "");
            continue;
        }
        if (net_partial_used169 == CON_LINE - 1)
            net_flush169();
        net_partial169[net_partial_used169++] = printable(ch) ? (char)ch : ch == 9 ? ' ' : '.';
    }
    if (status != APP70_RUNNING)
        net_flush169();
    unsigned next = status <= APP70_SECRET ? status : 0;
    if (next != net_status169)
        net_clear_input169();
    net_status169 = next;
    if (next == APP70_PROMPT || next == APP70_SECRET)
    {
        cp(gui_network_prompt169, sizeof gui_network_prompt169, w->status);
        if (!gui_network_prompt169[0])
            cp(gui_network_prompt169, sizeof gui_network_prompt169,
               next == APP70_SECRET ? "Password: " : "ftp> ");
        net_view_input169();
    }
    else
        gui_network_prompt169[0] = 0;
    state.job.phase = next == APP70_RUNNING ? 1 : 0;
    net_wipe169(w->status, sizeof w->status);
}
static void net_key169(panel159_wire *w, unsigned key)
{
    if (key == 3 || key == 27)
    {
        net_clear_input169();
        gui_network_prompt169[0] = 0;
        net_status169 = APP70_RUNNING;
        state.job.phase = 1;
        w->mode = 4;
        return;
    }
    if (net_status169 != APP70_PROMPT && net_status169 != APP70_SECRET)
        return;
    if (key == 8)
    {
        if (net_used169)
            net_input169[--net_used169] = 0;
    }
    else if (key == 13)
    {
        char echo[CON_LINE + 32];
        cp(echo, sizeof echo, gui_network_prompt169);
        if (net_status169 != APP70_SECRET)
            add(echo, sizeof echo, net_input169);
        con_output(&state, echo);
        cp(w->status, sizeof w->status, net_input169);
        w->mode = 5;
        net_clear_input169();
        gui_network_prompt169[0] = 0;
        net_status169 = APP70_RUNNING;
        state.job.phase = 1;
        return;
    }
    else if (printable(key) && net_used169 + 1 < sizeof net_input169)
    {
        net_input169[net_used169++] = (char)key;
        net_input169[net_used169] = 0;
    }
    net_view_input169();
    state.scroll = 0;
}
int fat_enum(fat32 *f, const char *p, u32 *cursor, char name[12], u8 *a)
{
    (void)f;
    rede_dirent54 e;
    rede_request54 r = {0};
    r.version = REDE54_ABI;
    r.op = R54_LIST;
    r.offset = *cursor;
    r.length = 1;
    r.buffer = (u32)(uintptr_t)&e;
    cp(r.path, 256, p);
    if (RedeFsCall(&r) || r.result > 1)
        return -1;
    if (!r.result)
        return 0;
    cp(name, 12, e.name);
    *a = e.attr;
    (*cursor)++;
    return 1;
}
#endif
#if APP160_ROLE==9
#include "calculator168.h"
#endif
uint32_t panel_entry159(panel159_wire *w)
{
    if (!w || w->version != PANEL159_ABI || w->kind != APP160_ROLE ||
        w->op > ((APP160_ROLE == 7 || APP160_ROLE == 6) ? 5u : 3u))
        return 1;
    unsigned op = w->op, a = w->a, b = w->b;
#if APP160_ROLE==7
    if (op == 4)
    {
        if (a > APP70_OUT || b < APP70_RUNNING || b > APP70_BACKGROUND)
            return 1;
        w->status[sizeof w->status - 1] = 0;
        net_receive169(w, a, b);
    }
#endif
#if APP160_ROLE==7 && defined(REDE_NC296_START)
    if(op==0){
        nc_nested296=a==NC296_NESTED;
        if(nc_nested296){
            ((char *)w->lines)[255]=((char *)w->lines)[511]=0;
            cp(nc_init_c296,256,(const char *)w->lines);
            cp(nc_init_d296,256,(const char *)w->lines+256);
        }
    }
#endif
    reset_view(w);
#if APP160_ROLE==6
    explorer_entry168((explorer168_wire *)w, op, a, b);
#elif APP160_ROLE==8
    if (op == 0)
    {
        page = count = sel = preview = last_click = 0;
        cd = 1;
        font_rows237=12;
        cp(path, sizeof path, "D:/WIN32/FONTS");
        if (!font_index237()) cp(w->status, 96, "Directory unavailable");
        list160();
    }
    if (op == 1 && b && !preview) {
        unsigned rows=font_rows_for_height237(b);
        if (rows!=font_rows237) {
            unsigned selected=page+sel;
            font_rows237=rows;
            if (selected>=page+rows) page=selected-rows+1;
            if (page>font_max237()) page=font_max237();
            sel=selected>=page?selected-page:0;
            list160();
            last_click=0;
        }
    }
    if (op==3 && a==27 && preview) {
        preview=0; last_click=0;
        /* The next geometry request will adjust the visible row count. */
    }
    int open = !preview && op==3 && a==13;
    if (!preview) {
        unsigned selected=page+sel, top=page;
        if (op==2 && a==30) top=b;
        else if (op==3 && b==0x48 && selected) {
            selected--; if (selected<top) top=selected;
        }
        else if (op==3 && b==0x50 && selected+1<font_total237) {
            selected++; if (selected>=top+font_rows237) top=selected-font_rows237+1;
        }
        else if (op==3 && b==0x49) { top=top>font_rows237?top-font_rows237:0; selected=top; }
        else if (op==3 && b==0x51) { top+=font_rows237; selected=top; }
        else if (op==3 && b==0x47) { top=selected=0; }
        else if (op==3 && b==0x4f && font_total237) { top=font_max237(); selected=font_total237-1; }
        if (top>font_max237()) top=font_max237();
        if (selected<top) selected=top;
        if (selected>=top+font_rows237) selected=top+font_rows237-1;
        if (top!=page) { page=top; sel=selected-page; list160(); last_click=0; }
        else sel=count?(selected-page<count?selected-page:count-1):0;
        if (op==2 && a>=10 && a<22 && a-10<count) {
            sel=a-10;
            open=last_click==a && b-last_tick<=50;
            last_click=a; last_tick=b;
        } else if (op==2 || op==3) last_click=0;
        if (open && count) {
            preview=load_font();
            if (!preview) cp(w->status,96,"Unsupported font or read failure");
        }
    }
#if APP160_ROLE==8
    font160_wire *fw = (font160_wire *)w;
    fw->ready = 0;
    fw->top=page; fw->total=font_total237; fw->rows=font_rows237; fw->visible=count;
    if (preview && font_data)
    {
        if (op == 3 && a >= 32 && a <= 126)
            character = a;
        if (glyph_char != character)
        {
            u32 glyph;
            glyph_char = character;
            glyph_ready = !ttf_glyph(&face, character, &glyph) &&
                          !ttf_raster_simple(&face, glyph, 48, glyph_mask, 64, 64, &workspace);
        }
        fw->ready = glyph_ready;
        for (unsigned j = 0; j < sizeof samples168; j++)
            ((unsigned char *)fw->samples)[j] = ((unsigned char *)samples168)[j];
        if (glyph_ready)
            for (unsigned j = 0; j < sizeof glyph_mask; j++)
                fw->mask[j] = glyph_mask[j];
        cp(w->lines[0], 48, names[sel]);
        cp(w->lines[1], 48, "Glyph: ");
        w->lines[1][7] = (char)character;
        w->lines[1][8] = 0;
        cp(w->lines[2], 48, "Units per em: ");
        dec(w->lines[2] + 14, face.units);
        cp(w->lines[3], 48, "Glyphs: ");
        dec(w->lines[3] + 8, face.count);
        cp(w->status, 96, "Type a character | Esc: list");
        w->mode = 1;
        return 0;
    }
#else
    if (preview)
    {
        unsigned char bytes[96];
        unsigned got = 0;
        cp(w->lines[0], 48, "File preview");
        if (!read160(names[sel], bytes, sizeof bytes, 0, &got))
            cp(w->lines[1], 48, "Read error");
        else
            for (unsigned i = 0; i < got; i++)
            {
                const char *h = "0123456789ABCDEF";
                unsigned r = i / 12 + 1, c = i % 12 * 3;
                w->lines[r][c] = h[bytes[i] >> 4];
                w->lines[r][c + 1] = h[bytes[i] & 15];
                w->lines[r][c + 2] = ' ';
            }
        w->mode = 1;
        cp(w->status, 96, "Esc: return to directory");
        return 0;
    }
#endif
    for (unsigned i = 0; i < count; i++)
    {
        char name[256];
        if (cd)
            cp(name, 256, names[i]);
        else
            shortname160(name, names[i]);
        cp(w->lines[i], 48, name);
    }
    w->selected = sel;
    if (!w->status[0])
        cp(w->status, 96,
           APP160_ROLE == 8 ? "Enter: preview | Wheel / PgUp / PgDn: scroll"
                            : "C/D: drive | Enter: open | Backspace: parent");
#elif APP160_ROLE==7
    if (op == 0)
    {
        dos_reset164();
        con_init(&state);
        net_status169 = net_program169 = net_partial_used169 = 0;
        gui_network_prompt169[0] = 0;
        net_clear_input169();
        nc_gui296.active=nc_request296=0;
#ifdef REDE_NC296_START
        if(nc_nested296){cp(state.path,sizeof state.path,nc_init_c296);cp(dos_cd164,sizeof dos_cd164,nc_init_d296);dos_drive164=b?'D':'C';}
        nc_start296(&nc_gui296,state.path,dos_cd164,dos_drive164);
#endif
    }
    if (op == 1 && a && b)
    {
        dos_cols164 = a < CON_LINE ? a : CON_LINE - 1;
        dos_rows164 = b <= CON_ROWS ? b : CON_ROWS;
    }
    if(nc_gui296.active){
        if(op==5)nc_tick298(&nc_gui296);
        if(op==3)nc_key296(&nc_gui296,b&255,a,dos_cols164,dos_rows164);
#ifdef REDE_NC296_START
        if(!nc_gui296.active&&nc_nested296)w->mode=1;
#endif
        else if(op==2&&(a==1||a==2))nc_key296(&nc_gui296,a==1?0x49:0x51,0,dos_cols164,dos_rows164);
        goto nc_view296;
    }
    if (op == 5)
        dos_step164(&state);
    if(op==2&&a==98)con_output(&state,"Cannot load NC32.EXE");
    if (op == 2 && a == 99)
        con_output(&state, "Program not found in WIN32/APPS catalog");
    else if (op == 2 && (a == 1 || a == 2))
        con_scroll(&state, (a == 1 ? 3 : -3) * (int)(b && b <= 128 ? b : 1));
    if (op == 2 && a == 3)
    {
        state.scroll = b;
        state.sel_active = 0;
    }
    if (op == 3)
    {
        unsigned key = a;
        if (!a)
        {
            switch (b)
            {
            case 0x48:
                key = CON_KEY_UP;
                break;
            case 0x50:
                key = CON_KEY_DOWN;
                break;
            case 0x4b:
                key = CON_KEY_LEFT;
                break;
            case 0x4d:
                key = CON_KEY_RIGHT;
                break;
            case 0x47:
                key = CON_KEY_HOME;
                break;
            case 0x4f:
                key = CON_KEY_END;
                break;
            case 0x53:
                key = CON_KEY_DELETE;
                break;
            case 0x49:
                con_scroll(&state, 3);
                break;
            case 0x51:
                con_scroll(&state, -3);
                break;
            }
        }
        if (net_status169)
        {
            net_key169(w, key);
        }
        else if (dos_job164.kind)
        {
            if (key == 3 || key == 27)
            {
                dos_stop164(&state);
                con_output(&state, "^C");
            }
        }
        else if (key)
        {
            int rc = con_key(&state, key, 0, &fs);
            if (rc == 1)
                w->mode = 1;
            else if (rc == 5)
            {
                w->mode = 2;
                cp(w->status, 96, state.draft);
            }
            else if (rc >= 6 && (unsigned)(rc - 6) < sizeof net_names169 / sizeof net_names169[0])
            {
                if ((unsigned)(rc - 6) >= FIRST_FILE261)
                {
                    if (!fileArguments261(w, (unsigned)(rc - 6), state.draft))
                        con_output(&state, "Invalid arguments. Use single 8.3 paths on C:, no wildcards.");
                    else
                    {
                        w->selected = net_program169 = (unsigned)(rc - 6);
                        w->mode = 3;
                    }
                }
                else if (len(state.draft) >= sizeof w->status)
                    con_output(&state, "Network arguments too long");
                else
                {
                    net_program169 = (unsigned)(rc - 6);
                    w->selected = net_program169;
                    w->mode = 3;
                    cp(w->status, 96, state.draft);
                }
            }
        }
    }
nc_view296:;
    dos164_wire *dw = (dos164_wire *)w;
    u32 meta[4];
    dw->cols = dos_cols164;
    dw->rows = dos_rows164;
    zero160(dw->cells, sizeof dw->cells);
    if(nc_gui296.active){
        nc_draw296(&nc_gui296,dw->cols,dw->rows,nc_gui_put296,dw);
        dw->scroll=dw->max_scroll=dw->caret_col=0;dw->caret_row=~0u;
        w->automatic=1;w->available=nc_job298.active||nc_gui296.queue300||nc_gui296.last_job300;cp(w->status,96,"NC32 | F3 View | F9 Queue | F10 Exit | Tab Panel");return 0;
    }
    con_view(&state, dw->cols, dw->rows, (char *)dw->cells, meta);
    dw->scroll = meta[0];
    dw->max_scroll = meta[1];
    dw->caret_col = meta[2];
    dw->caret_row = meta[3];
    w->available = (dos_job164.kind || net_status169) ? 1u : 0u;
    if(nc_request296){
        nc_request296=0;w->mode=NC296_MODE;w->adapter=dos_drive164=='D';
        cp((char *)w->lines,256,state.path);cp((char *)w->lines+256,256,dos_cd164);
        return 0;
    }
    if (w->mode == 0)
    {
        if (net_status169)
        {
            cp(w->status, 96, net_names169[net_program169]);
            add(w->status, 96,
                net_status169 == APP70_RUNNING ? " running | Ctrl+C: cancel"
                                               : " | Enter: submit | Ctrl+C: cancel");
        }
        else
            cp(w->status, 96,
               dos_job164.kind ? "Reading | Ctrl+C: cancel"
                               : "DOS Prompt | PgUp/PgDn: scroll | HELP: commands");
    }
#elif APP160_ROLE==9
    if (op == 0)
    {
        cal_reset168();
        cal_clear_memory168();
    }
    else if (op == 3)
        cal_input168(a);
    else if (op == 2 && a >= 100 && a < 130)
        cal_input168(cal_keys168[a - 100]);
    cal_view168(w);
#else
#if defined(REDE_DISPLAY350)
    display350_panel(w,op,a);
    return 0;
#elif defined(REDE_GFXMON296)
    const video292_sample *s=(const video292_sample *)(w+1);
    cp(w->lines[0],48,"Graphics performance | PIT 100 Hz");
    if(s->size!=60||s->abi!=1){cp(w->status,96,"Statistics unavailable");return 0;}
    unsigned dt=s->now-previous296.now,v;
    if(op==0||previous296.size!=60||dt>0x7fffffffu){previous296=*s;zero160(&history302,sizeof history302);cp(w->status,96,"Press R to sample again");return 0;}
    const uint32_t *aa[]={previous296.frames,previous296.bytes,previous296.rows};
    const uint32_t *bb[]={s->frames,s->bytes,s->rows};
    const char *labels[]={"Changed frames/s: ","Framebuffer bytes/s: ","Changed rows/s: "};
    for(unsigned i=0;i<3;i++){cp(w->lines[i+2],48,labels[i]);if(!gfx296_rate(aa[i],bb[i],dt,&v)){char n[16];dec(n,v);add(w->lines[i+2],48,n);}else add(w->lines[i+2],48,"n/a");}
    if(dt && !gfx296_rate(previous296.frames,s->frames,dt,&v))gfx302_push(&history302,v);
    cp(w->lines[5],48,"Mean publish ms: ");
    if(!gfx302_mean(&previous296,s,&v)&&dt){char n[16];dec(n,v);add(w->lines[5],48,n);}else add(w->lines[5],48,"n/a");
    cp(w->lines[6],48,"Lifetime min/max ms: ");
    if(s->min_ticks!=~0u&&s->min_ticks<=429496729u&&s->max_ticks<=429496729u){char n[16];dec(n,s->min_ticks*10);add(w->lines[6],48,n);add(w->lines[6],48," / ");dec(n,s->max_ticks*10);add(w->lines[6],48,n);}else add(w->lines[6],48,"n/a");
    cp(w->lines[8],48,"FPS history (10 FPS per level, max 90)");
    gfx302_plot(&history302,w->lines[9]);
    if(dt)previous296=*s;
    cp(w->status,96,"R: sample again | software writes, not refresh rate");return 0;
#elif defined(REDE_DEVMGR295)
    const dev295_snapshot *snap=(const dev295_snapshot *)(w+1);
    dev301_node nodes[71];
    const char *names[]={"Storage controllers","Network adapters","Display adapters","Multimedia","PCI bridges","Serial bus controllers","Other devices"};
    if(op==0){devpage295=0;devopen301=0;devdetail301=0;}
    unsigned n=dev301_tree(snap,devopen301,nodes);
    if(devpage295>=n)devpage295=n-1;
    if(op==3){
        if(a=='n'||a=='N'||a=='+'){if(devpage295+1<n)devpage295++;devdetail301=0;}
        if(a=='p'||a=='P'||a=='-'){if(devpage295)devpage295--;devdetail301=0;}
        if(a=='r'||a=='R')devdetail301=0;
        if(a=='e'||a=='E'||a==13){dev301_node t=nodes[devpage295];if(t.index==~0u){devopen301^=1u<<t.category;devdetail301=0;}else devdetail301^=1;}
    }
    n=dev301_tree(snap,devopen301,nodes);
    if(devpage295>=n)devpage295=n-1;
    dev301_node t=nodes[devpage295];
    if(devdetail301 && t.index!=~0u){
        const dev295_record *r=&snap->rows[t.index];
        cp(w->lines[0],48,"Device properties (read only)");
        dev295_row(w->lines[2],r);
        cp(w->lines[4],48,"Class/revision: ");dev295_hex(w->lines[4]+16,r->cls,8);w->lines[4][24]=0;
        cp(w->lines[5],48,"Status: PCI device detected");
        cp(w->lines[6],48,"Active driver: not verified");
        cp(w->lines[7],48,"BAR resources: not queried");
    }else{
        cp(w->lines[0],48,"Device Manager - PCI bus 0");
        unsigned start=(devpage295/10)*10;
        for(unsigned i=0;i<10&&start+i<n;i++){
            dev301_node v=nodes[start+i];char *line=w->lines[i+2];line[0]=start+i==devpage295?'>':' ';
            if(v.index==~0u){line[1]='[';line[2]=(devopen301&(1u<<v.category))?'-':'+';line[3]=']';line[4]=' ';cp(line+5,43,names[v.category]);}
            else {line[1]=' ';line[2]=' ';dev295_row(line+3,&snap->rows[v.index]);}
        }
    }
    cp(w->status,96,snap->truncated?"Partial inventory | N/P: select E: open R: refresh":"N/P: select | E: expand/properties | R: refresh");
    return 0;
#elif APP160_ROLE==10
    cp(w->lines[0], 48, "ReactOS DE 2026 / IA-32");
    cp(w->lines[1], 48, "Desktop: 800 x 600 RGB565");
    cp(w->lines[2], 48, "Independent PE32 process");
#elif APP160_ROLE==11
    cp(w->lines[0], 48, "Independent application window");
#elif APP160_ROLE==12
    cp(w->lines[0], 48, "Network Neighborhood");
    cp(w->lines[1], 48, "Use SETTINGS for adapter configuration.");
#else
    cp(w->lines[0], 48, "Recycle Bin");
    cp(w->lines[1], 48, "No recycle service is installed.");
#endif
    cp(w->status, 96, "Ready");
    (void)op;
    (void)a;
    (void)b;
#endif
    return 0;
}
