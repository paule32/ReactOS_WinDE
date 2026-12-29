#ifdef REDE_SHELL54
#include "../../common/dos21_288.h"
#include "../../userland/shell32/nc296.h"
#include "../../userland/shell32/gui.h"
static nc_state296 nc_text296_state;
static unsigned nc_text_cols296=78,nc_text_rows296=22;
static void nc_text_put296(void *ctx,unsigned x,unsigned y,char c,unsigned a)
{int *o=ctx;cell(o[0]+(int)x,o[1]+(int)y,(u8)c,(u8)a);}
#endif
#if defined(REDE_SHELL54) || defined(REDE_DOS_HOST)
#define REDE_DOS_BATCH 1
#endif
/* DOS command console, separate from editor documents. FORMAT targets only
 * the primary IDE slave C:. Removable volumes are routed via KERNEL32. */
#include "format.h"
extern int fat_dos_attr(fat32 *, const char *, u8, u8, u8 *);
#define DOS_COLS (W - 2)
#define DOS_STORAGE_COLS (MAX_W213 - 2)
#define DOS_SCROLLBACK 32
#define DOS_ROWS (DOS_SCROLLBACK+1) /* completed lines plus active prompt */
#define DOS_VIEW (H - 3)
#define DOS_HISTORY 32
#define DOS_LINE 256
#define DOS_INPUT 512
struct dos_state
{
    char lines[DOS_ROWS][DOS_STORAGE_COLS];
    char input[DOS_INPUT], cwd[DOS_LINE];
    char history[DOS_HISTORY][DOS_INPUT], draft[DOS_INPUT];
    int hist_next, hist_count, hist_pos;
    int head, count, col, scroll, len, pos, open, confirm;
    u32 capacity;
#ifdef REDE_DOS_BATCH
    u32 errorlevel;
    int echo_off, paused;
#endif
    u8 confirm_sector[512];
    int write_locked;
};
static struct dos_state dos;
#ifndef REDE_SHELL54
static ata_disk dos_disk;

static sector_io dos_read, dos_write;
static void *dos_ctx;
#ifndef REDE_TEXTUI_MODULE
/* Host tests attach an isolated test image, never issue I/O instructions. */
static u32 dos_host_capacity;
void textui_dos_attach(void *ctx, sector_io r, sector_io w, u32 n)
{
    dos_ctx = ctx;
    dos_read = r;
    dos_write = w;
    dos_host_capacity = n;
}
#endif
static int dos_probe(void)
{
#ifdef REDE_TEXTUI_MODULE
    dos_disk = (ata_disk){0x1f0, 0x3f6, 1, 1, 0};
    if (ata_pio_identify(&dos_disk))
        return -1;
    dos_ctx = &dos_disk;
    dos_read = ata_pio_read;
    dos_write = ata_pio_write;
    dos.capacity = dos_disk.sectors;
#else
    (void)dos_disk;
    dos.capacity = dos_host_capacity;
#endif
    return dos_read && dos_write && dos.capacity ? 0 : -1;
}
#endif /* !REDE_SHELL54 */
static fat32 dos_fs;
#ifdef REDE_SHELL54
static fat32 dos_usb69;
static int dos_usb_active69;
static char dos_usb_cwd69[DOS_LINE];
static int usb_prefix69(const char *p)
{
    return (p[0] == 'E' || p[0] == 'e') && p[1] == ':';
}
#endif
#define DOS_PIPE_CAP 8192
static char dos_pipe[2][DOS_PIPE_CAP];
static int pipe_out = -1, pipe_in = -1, pipe_size[2], pipe_overflow, pipe_col;
#ifdef REDE_DOS_BATCH
typedef struct {
    char *data;
    unsigned size, capacity, depth;
    int column, error, rejected;
    struct dos_batch_state *caller;
} dos_command_output;

static dos_command_output *dos_capture;
static void dos_capture_put(int ch);
#endif

static int dos_output_column(void)
{
    if (pipe_out >= 0)
        return pipe_col;
#ifdef REDE_DOS_BATCH
    if (dos_capture)
        return dos_capture->column;
#endif
    return dos.col;
}
static void pipe_put(int ch)
{
    if (pipe_size[pipe_out] < DOS_PIPE_CAP)
        dos_pipe[pipe_out][pipe_size[pipe_out]++] = (char)ch;
    else
        pipe_overflow = 1;
}
static void dos_nl(void)
{
    if (pipe_out >= 0)
    {
        pipe_put('\n');
        pipe_col = 0;
        return;
    }
#ifdef REDE_DOS_BATCH
    if (dos_capture)
    {
        dos_capture_put('\n');
        return;
    }
#endif
    dos.head = (dos.head + 1) % DOS_ROWS;
    if (dos.count < DOS_ROWS)
        dos.count++;
    dos.col = 0;
    for (int i = 0; i < DOS_STORAGE_COLS; i++)
        dos.lines[dos.head][i] = ' ';
}
static void dos_put(int ch)
{
    if (ch == '\r')
        return;
    if (pipe_out >= 0)
    {
        pipe_put(ch);
        pipe_col = ch == '\n' ? 0 : pipe_col + 1;
        return;
    }
#ifdef REDE_DOS_BATCH
    if (dos_capture)
    {
        dos_capture_put(ch);
        return;
    }
#endif
    if (ch == '\n')
    {
        dos_nl();
        return;
    }
    if (dos.col >= DOS_COLS)
        dos_nl();
    dos.lines[dos.head][dos.col++] = (char)(printable((u8)ch) ? ch : '?');
}
static void dos_print(const char *p)
{
    while (*p)
        dos_put((u8)*p++);
}
static void dos_line(const char *p)
{
    dos_print(p);
    dos_nl();
}
#ifdef REDE_SHELL54
static void dos21_text_line288(void *ctx,const char *p){(void)ctx;dos_line(p);}
#endif
static void dos_uint(u32 v)
{
    char b[10];
    int n = 0;
    do
    {
        b[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        dos_put(b[--n]);
}
static int dos_upper(int c)
{
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}
static int dos_eq(const char *a, const char *b)
{
    while (*a && dos_upper(*a) == dos_upper(*b))
    {
        a++;
        b++;
    }
    return !*a && !*b;
}
static char *dos_skip(char *p)
{
    while (*p == ' ' || *p == '\t')
        p++;
    return p;
}
static char *dos_token(char *p, char **rest)
{
    p = dos_skip(p);
    char *q = p;
    while (*q && *q != ' ' && *q != '\t')
        q++;
    if (*q)
        *q++ = 0;
    *rest = dos_skip(q);
    return p;
}
/* Root-relative DOS 8.3 path to the native FAT driver's padded name format.
 * No wildcards, parent traversal, device aliases or non-C drive letters. */
static int dos_short_path(const char *p, char out[DOS_LINE], int root_ok)
{
    int n = 0;
    if (p[0] && p[1] == ':')
    {
        if (dos_upper(p[0]) != 'C')
            return -1;
        p += 2;
    }
    if (*p == '\\' || *p == '/')
        p++;
    if (!*p)
    {
        out[0] = 0;
        return root_ok ? 0 : -1;
    }
    while (*p)
    {
        if (n + 12 >= DOS_LINE)
            return -1;
        int start = n, k = 0, ext = 0;
        for (int i = 0; i < 11; i++)
            out[n++] = ' ';
        while (*p && *p != '/' && *p != '\\')
        {
            int c = dos_upper((u8)*p++);
            if (c == '.' && !ext && k)
            {
                ext = 1;
                k = 0;
                continue;
            }
            if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-') ||
                k >= (ext ? 3 : 8))
                return -1;
            out[start + (ext ? 8 : 0) + k++] = (char)c;
        }
        if (!k)
            return -1;
        /* Reject reserved DOS device names (even with extensions). */
        const char *q = out + start;
        if ((fmt_equal((const u8 *)q, "CON ", 4) || fmt_equal((const u8 *)q, "PRN ", 4) ||
             fmt_equal((const u8 *)q, "AUX ", 4) || fmt_equal((const u8 *)q, "NUL ", 4)) ||
            ((fmt_equal((const u8 *)q, "COM", 3) || fmt_equal((const u8 *)q, "LPT", 3)) &&
             q[3] >= '1' && q[3] <= '9' && q[4] == ' '))
            return -1;
        if (*p)
        {
            p++;
            if (!*p)
                return -1;
            out[n++] = '/';
        }
    }
    out[n] = 0;
    return 0;
}
/* Resolve a DOS path against the current directory; never traverse on-disk
 * dot entries. The canonical path contains only validated short components. */
static int dos_path(const char *p, char out[DOS_LINE], int root_ok)
{
    int n = 0;
    if (p[0] && p[1] == ':')
    {
        if (dos_upper(p[0]) != 'C')
            return -1;
        p += 2;
    }
    if (!*p && !root_ok)
        return -1;
    if (*p == '/' || *p == '\\')
        p++;
    else
    {
        while (dos.cwd[n])
        {
            out[n] = dos.cwd[n];
            n++;
        }
    }
    while (*p)
    {
        char part[13], shortname[DOS_LINE];
        int k = 0;
        while (*p && *p != '/' && *p != '\\')
        {
            if (k == 12 || *p == ':')
                return -1;
            part[k++] = *p++;
        }
        part[k] = 0;
        if (!k)
            return -1;
        if (dos_eq(part, ".."))
        {
            if (n)
            {
                n -= 11;
                if (n)
                    n--;
            }
        }
        else if (!dos_eq(part, "."))
        {
            if (dos_short_path(part, shortname, 0) || length(shortname) != 11 || n + 12 >= DOS_LINE)
                return -1;
            if (n)
                out[n++] = '/';
            for (int i = 0; i < 11; i++)
                out[n++] = shortname[i];
        }
        if (*p)
            p++;
    }
    out[n] = 0;
    return n || root_ok ? 0 : -1;
}
static int dos_valid_date(u32 y, u32 m, u32 d)
{
    static const u8 days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return y >= 1980 && y <= 2107 && m >= 1 && m <= 12 && d >= 1 &&
           d <= (u32)days[m - 1] + (m == 2 && y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
}
#ifdef REDE_SHELL54
static u16 dos_today(void)
{
    return (u16)RedeGetDate();
}
#elif defined(REDE_TEXTUI_MODULE)
/* Same NMI-enabled policy as HAL cmos_read; guard the index/data pair. */
static u8 dos_cmos(u8 reg)
{
    __asm__ volatile("pushfl; cli; outb %%al,$0x70; inb $0x71,%%al; popfl"
                     : "+a"(reg)::"memory", "cc");
    return reg;
}
static u32 dos_bcd(u8 v, u8 mode)
{
    return mode & 4 ? v : ((v >> 4) > 9 || (v & 15) > 9 ? 255 : (u32)(v >> 4) * 10 + (v & 15));
}
static u16 dos_today(void)
{
    /* Bounded double sampling avoids midnight/update-in-progress races. */
    for (int i = 0; i < 10000; i++)
    {
        if (dos_cmos(10) & 128)
            continue;
        u8 d = dos_cmos(7), m = dos_cmos(8), y = dos_cmos(9), cent = dos_cmos(0x32),
           mode = dos_cmos(11);
        if (dos_cmos(10) & 128 || d != dos_cmos(7) || m != dos_cmos(8) || y != dos_cmos(9) ||
            cent != dos_cmos(0x32) || mode != dos_cmos(11) || dos_cmos(10) & 128)
            continue;
        u32 year = dos_bcd(y, mode), month = dos_bcd(m, mode), day = dos_bcd(d, mode);
        u32 century = dos_bcd(cent, mode);
        year += century >= 19 && century <= 21 ? century * 100 : (year >= 80 ? 1900 : 2000);
        if (dos_valid_date(year, month, day))
            return (u16)((year - 1980) * 512 + month * 32 + day);
        break;
    }
    return 0;
}
#else
static u16 dos_host_date;
void textui_dos_set_date(u16 date)
{
    dos_host_date = date;
}
static u16 dos_today(void)
{
    return dos_host_date;
}
#endif
static void dos_date(u16 date)
{
    u32 y = 1980 + (date >> 9), m = (date >> 5) & 15, d = date & 31;
    if (!dos_valid_date(y, m, d))
    {
        dos_print("----------");
        return;
    }
    dos_uint(y);
    dos_put('-');
    dos_put('0' + m / 10);
    dos_put('0' + m % 10);
    dos_put('-');
    dos_put('0' + d / 10);
    dos_put('0' + d % 10);
}
/* 64-bit totals, without compiler runtime division on freestanding i386. */
static void dos_bytes(uint64_t v)
{
    static const uint64_t powers[] = {1000000000000000000ULL,
                                      100000000000000000ULL,
                                      10000000000000000ULL,
                                      1000000000000000ULL,
                                      100000000000000ULL,
                                      10000000000000ULL,
                                      1000000000000ULL,
                                      100000000000ULL,
                                      10000000000ULL,
                                      1000000000ULL,
                                      100000000ULL,
                                      10000000ULL,
                                      1000000ULL,
                                      100000ULL,
                                      10000ULL,
                                      1000ULL,
                                      100ULL,
                                      10ULL,
                                      1ULL};
    int started = 0;
    for (int i = 0; i < 19; i++)
    {
        int digit = 0;
        while (v >= powers[i])
        {
            v -= powers[i];
            digit++;
        }
        if (digit || started || i == 18)
        {
            if (started && (19 - i) % 3 == 0)
                dos_put('.');
            dos_put('0' + digit);
            started = 1;
        }
    }
    dos_print(" Bytes");
}
#ifdef REDE_SHELL54
static void disk_error115(u32 code)
{
    static const char *const text[] = {"OK",
                                       "ATA IDENTIFY failed",
                                       "Boot sector read failed",
                                       "Unknown volume signature",
                                       "Unsupported partition offset",
                                       "Volume capacity mismatch",
                                       "Invalid FAT32 geometry",
                                       "FAT mirror mismatch",
                                       "FAT metadata read failed",
                                       "Invalid root cluster",
                                       "Invalid FAT allocation entry",
                                       "Format confirmation pending",
                                       "Invalid root directory chain",
                                       "Blank boot sector",
                                       "DMA audit failed"};
    dos_print("C: ");
    dos_line(code < sizeof text / sizeof *text ? text[code] : "Filesystem service failed");
}
static int dos_mount290(int explicit_mount, int report)
{
    if (explicit_mount ? shell_mount_drive69(&dos_fs, &dos.capacity, 'C') :
                         shell_mount54(&dos_fs, &dos.capacity))
    {
        if (report)
            disk_error115(shell_mount_error115());
        return -1;
    }
    if (dos.write_locked)
        dos_fs.write = 0;
    return 0;
}
#else
static int dos_mount290(int explicit_mount, int report)
{
    (void)explicit_mount;
    u8 b[512];
    if (dos_probe() || dos_read(dos_ctx, 0, b) || !fmt_equal(b + 3, "REDE2026", 8) ||
        fmtget(b + 67) != 0x52454445u || fmtget(b + 28) != 0 || fmtget(b + 32) != dos.capacity ||
        fat_mount(&dos_fs, dos_ctx, dos_read, dos_write, dos.capacity))
    {
        if (report)
            dos_line("C: not mounted (blank, unsupported or FAT error).");
        return -1;
    }
    if (dos.write_locked)
        dos_fs.write = 0;
    return 0;
}
#endif
static int dos_mount(void) { return dos_mount290(0, 1); }
static void dos_name(const char *n)
{
    for (int i = 0; i < 8 && n[i] != ' '; i++)
        dos_put(n[i]);
    if (n[8] != ' ')
    {
        dos_put('.');
        for (int i = 8; i < 11 && n[i] != ' '; i++)
            dos_put(n[i]);
    }
}
static void dos_attr_print(u8 a)
{
    dos_put(a & 32 ? 'A' : '-');
    dos_put(a & 1 ? 'R' : '-');
    dos_put(a & 2 ? 'H' : '-');
    dos_put(a & 4 ? 'S' : '-');
    dos_put(' ');
}
#ifdef REDE_SHELL54
#include "cd.inc"
#endif
static void dos_display_path(void)
{
#ifdef REDE_SHELL54
    if (cd_active56)
    {
        char display[DOS_LINE];
        cd_display56(display, cd_cwd56);
        dos_print(display);
        return;
    }
#endif
    const char *cwd = dos.cwd;
    char drive = 'C';
#ifdef REDE_SHELL54
    if (dos_usb_active69)
    {
        cwd = dos_usb_cwd69;
        drive = 'E';
    }
#endif
    dos_put(drive);
    dos_print(":\\");
    for (int i = 0; cwd[i]; i += 12)
    {
        dos_name(cwd + i);
        if (cwd[i + 11])
            dos_put('\\');
        else
            break;
    }
}
static char dos_current_drive(void)
{
#ifdef REDE_SHELL54
    if (cd_active56)
        return 'D';
    if (dos_usb_active69)
        return 'E';
#endif
    return 'C';
}
static unsigned dos_cwd_string(char *pbuf, char drive)
{
    const char *cwd = drive == 'C' ? dos.cwd : "";
#ifdef REDE_SHELL54
    if (drive == 'D')
    {
        cd_display56(pbuf, cd_cwd56);
        return (unsigned)length(pbuf);
    }
    if (drive == 'E')
        cwd = dos_usb_cwd69;
#endif
    unsigned pn = 3;
    pbuf[0] = drive;
    pbuf[1] = ':';
    pbuf[2] = '\\';
    for (int i = 0; cwd[i]; i += 12)
    {
        for (int j = 0; j < 8 && cwd[i + j] != ' '; j++)
            pbuf[pn++] = cwd[i + j];
        if (cwd[i + 8] != ' ')
        {
            pbuf[pn++] = '.';
            for (int j = 8; j < 11 && cwd[i + j] != ' '; j++)
                pbuf[pn++] = cwd[i + j];
        }
        if (!cwd[i + 11])
            break;
        pbuf[pn++] = '\\';
    }
    pbuf[pn] = 0;
    return pn;
}
static void dos_prompt_string(char *pbuf)
{
    unsigned pn = dos_cwd_string(pbuf, dos_current_drive());
    pbuf[pn++] = '>';
    pbuf[pn] = 0;
}
/* Shared word wrapping for the active editor and committed command echo.
 * A row break is virtual except for explicitly entered continuation lines. */
struct dos_layout
{
    int row, col, cr, cc;
    int draw, first, top;
};
static void dos_layout_nl(struct dos_layout *l)
{
    if (!l->draw)
        dos_nl();
    l->row++;
    l->col = 0;
}
static void dos_layout_put(struct dos_layout *l, int ch)
{
    if (l->col == DOS_COLS)
        dos_layout_nl(l);
    if (l->draw == 1 && l->row >= l->first && l->top + l->row - l->first < H - 1)
        cell(1 + l->col, l->top + l->row - l->first, vga_char((u8)ch), 0x07);
    else if (!l->draw)
        dos_put(ch);
    l->col++;
}
static void dos_layout_run(struct dos_layout *l, const char *prompt, const char *input, int cursor)
{
    while (*prompt)
        dos_layout_put(l, *prompt++);
    for (int i = 0;; i++)
    {
        int ch = (u8)input[i];
        if (l->col == DOS_COLS)
            dos_layout_nl(l);
        if (ch && ch != ' ' && ch != '\n' &&
            (i == 0 || input[i - 1] == ' ' || input[i - 1] == '\n'))
        {
            int n = 0;
            while (input[i + n] && input[i + n] != ' ' && input[i + n] != '\n')
                n++;
            if (n <= DOS_COLS && n > DOS_COLS - l->col && l->col)
                dos_layout_nl(l);
        }
        if (i == cursor)
        {
            l->cr = l->row;
            l->cc = l->col;
        }
        if (!ch)
            break;
        if (ch == '\n')
        {
            if (l->col)
                dos_layout_nl(l);
            else if (i == 0 || input[i - 1] == '\n')
                dos_layout_nl(l);
            continue;
        }
        dos_layout_put(l, ch);
    }
}
static void dos_echo_command(const char *line)
{
    char p[DOS_INPUT];
    dos_prompt_string(p);
    struct dos_layout l = {0};
    dos_layout_run(&l, dos.confirm ? "Confirm> " : p, line, -1);
    if (l.col)
        dos_nl();
}

static void dos_dir_attr(u8 a)
{
    dos_put(a & 32 ? 'A' : ' ');
    dos_put(a & 1 ? 'R' : ' ');
    dos_put(a & 2 ? 'H' : ' ');
    dos_put(a & 4 ? 'S' : ' ');
}
/* Wildcards apply only to the final component; never to directory traversal.
 * Match bounded short names with iterative star backtracking, no recursion. */
static int dos_glob(const char *p, const char *n)
{
    const char *star = 0, *retry = 0;
    while (*n)
    {
        if (*p == '?' || (*p && dos_upper((u8)*p) == dos_upper((u8)*n)))
        {
            p++;
            n++;
        }
        else if (*p == '*')
        {
            star = ++p;
            retry = n;
        }
        else if (star)
        {
            p = star;
            n = ++retry;
        }
        else
            return 0;
    }
    while (*p == '*')
        p++;
    return !*p;
}
static int dos_dir_match(const char *p, const char *n)
{
    char base[9], ext[4], full[13], pat[13];
    int i = 0, j = 0, k = 0;
    while (i < 8 && n[i] != ' ')
    {
        base[i] = n[i];
        full[i] = n[i];
        i++;
    }
    base[i] = 0;
    k = i;
    while (j < 3 && n[8 + j] != ' ')
    {
        ext[j] = n[8 + j];
        j++;
    }
    ext[j] = 0;
    if (j)
    {
        full[k++] = '.';
        for (int a = 0; a < j; a++)
            full[k++] = ext[a];
    }
    full[k] = 0;
    i = 0;
    while (p[i] && p[i] != '.')
    {
        pat[i] = p[i];
        i++;
    }
    if (!p[i])
        return dos_glob(p, full);
    pat[i] = 0;
    return dos_glob(pat, base) && dos_glob(p + i + 1, ext);
}
static int dos_dir_mask(const char *name, char mask[13])
{
    unsigned k = 0, dots = 0;
    for (const char *p = name; *p; p++)
    {
        int c = dos_upper((u8)*p);
        if (k == 12 || !((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' ||
                         c == '*' || c == '?' || c == '.'))
            return -1;
        if (c == '.' && ++dots > 1)
            return -1;
        mask[k++] = (char)c;
    }
    mask[k] = 0;
    return 0;
}

static int dos_dir_path(const char *arg, char path[DOS_LINE], char mask[13])
{
    const char *last = arg, *p = arg;
    int wild = 0;
    mask[0] = 0;
    if (p[0] && p[1] == ':')
    {
        last = p += 2;
    }
    for (; *p; p++)
    {
        if (*p == '*' || *p == '?')
            wild = 1;
        if (*p == '/' || *p == '\\')
        {
            if (wild)
                return -1;
            last = p + 1;
        }
    }
    if (!wild)
        return dos_path(arg, path, 1);
    if (dos_dir_mask(last, mask))
        return -1;
    char prefix[DOS_LINE];
    int len = (int)(last - arg);
    if (len >= DOS_LINE)
        return -1;
    for (int a = 0; a < len; a++)
        prefix[a] = arg[a];
    prefix[len] = 0;
    return dos_path(prefix, path, 1);
}
struct dos_dir_total
{
    uint64_t used;
    u32 count;
    const char *mask;
    int show_hidden;
};
static void dos_dir_entry(void *ctx, const char *name, u8 a, u16 date, u32 size)
{
    struct dos_dir_total *t = ctx;
    if ((a & 2) && !t->show_hidden)
        return;
    if (*t->mask && !dos_dir_match(t->mask, name))
        return;
    dos_date(date);
    dos_print("  ");
    dos_dir_attr(a);
    dos_put(' ');
    int col = dos_output_column();
    dos_name(name);
    while (dos_output_column() < col + 13)
        dos_put(' ');
    if (a & 16)
        dos_print("<DIR>");
    else
    {
        dos_bytes(size);
        t->used += size;
    }
    dos_nl();
    t->count++;
}
static void dos_listing_fs69(fat32 *fs, const char *path, const char *mask, int show_hidden)
{
    struct dos_dir_total t = {0, 0, mask, show_hidden};
    u32 free;
    if (fat_dos_list(fs, path, dos_dir_entry, &t))
    {
        dos_line("Directory or disk read error; total unavailable.");
        return;
    }
    if (!t.count)
        dos_line(*mask ? "No matching files or directories." : "Directory is empty.");
    if (pipe_out < 0 && t.count > DOS_ROWS - 5
#ifdef REDE_DOS_BATCH
        && !dos_capture
#endif
    )
        dos_line("Long listing: scrollback retains only the latest lines.");
    dos_print("Directory used: ");
    dos_bytes(t.used);
    dos_nl();
    dos_print("Disk free:      ");
    if (fat_free_clusters(fs, &free))
        dos_line("unavailable (FAT read error).");
    else
    {
        dos_bytes((uint64_t)free * fs->spc * 512);
        dos_nl();
    }
}
static void dos_attr_entry(void *ctx, const char *name, u8 a, u16 date, u32 size)
{
    (void)ctx;
    (void)date;
    (void)size;
    if (a & 16)
        return;
    dos_attr_print(a);
    dos_name(name);
    dos_nl();
}
#ifdef REDE_SHELL54
/* Use the selected removable volume's cookie. Never remount a replacement
 * implicitly during a file operation. E: is an explicit remount action. */
static int dos_usb_mount69(void)
{
    u32 cap, old = dos_usb69.fat;
    if (shell_mount_drive69(&dos_usb69, &cap, 'E'))
    {
        dos_line("E: USB unavailable.");
        return -1;
    }
    if (old != dos_usb69.fat)
        dos_usb_cwd69[0] = 0;
    return 0;
}
static int dos_usb_path69(const char *arg, char *path, int root, char *mask)
{
    char saved[DOS_LINE];
    cd_copy56(saved, dos.cwd);
    cd_copy56(dos.cwd, dos_usb_cwd69);
    if (usb_prefix69(arg))
        arg += 2;
    else if (arg[0] && arg[1] == ':')
    {
        cd_copy56(dos.cwd, saved);
        return -1;
    }
    int rc = mask ? dos_dir_path(arg, path, mask) : dos_path(arg, path, root);
    cd_copy56(dos.cwd, saved);
    return rc;
}
static int dos_use_usb69(const char *p)
{
    return usb_prefix69(p) || (dos_usb_active69 && !c_prefix56(p) && !cd_prefix56(p));
}
static int dos_usb_ready69(void)
{
    if (!dos_usb69.fat)
    {
        dos_line("E: Select E: to mount USB media.");
        return 0;
    }
    return 1;
}
#endif
#ifdef REDE_NETWORK70
#include "netconsole.inc"
#endif
#if defined(REDE_GUI_CHILD) && GUI_ROLE==7
#include "../../common/dbarg268.h"
static int console_edit142;
static u32 console_edit_drive142, console_edit_media142;
static char console_edit_path142[DOS_LINE];
static void console_launch142(const char *arg, u32 launch)
{
    if (pipe_in >= 0 || pipe_out >= 0)
    {
        if (launch == GUI_CONSOLE_TBLEDIT)
            dos.errorlevel = 1;
        dos_line(launch == GUI_CONSOLE_TBLEDIT ? "TBLEDIT cannot be used in a pipe."
                 : launch == GUI_CONSOLE_DBRUN ? "DBRUN cannot be used in a pipe."
                                               : "EDIT cannot be used in a pipe.");
        return;
    }
    u32 drive = cd_prefix56(arg) || (!c_prefix56(arg) && !usb_prefix69(arg) && cd_active56) ? 'D'
                : dos_use_usb69(arg)                                                        ? 'E'
                                                                                            : 'C';
    console_edit_path142[0] = 0;
    if (*arg)
    {
        int bad = drive == 'D'   ? !cd_path56(arg, console_edit_path142, 0)
                  : drive == 'E' ? dos_usb_path69(arg, console_edit_path142, 0, 0)
                                 : dos_path(arg, console_edit_path142, 0);
        if (bad)
        {
            if (launch == GUI_CONSOLE_TBLEDIT)
                dos.errorlevel = 1;
            dos_line(launch == GUI_CONSOLE_TBLEDIT ? "TBLEDIT: invalid path."
                     : launch == GUI_CONSOLE_DBRUN ? "DBRUN: invalid path."
                                                   : "Invalid editor filename.");
            return;
        }
    }
    console_edit_drive142 = drive;
    console_edit_media142 = drive == 'E' ? dos_usb69.fat : 0;
    console_edit142 = launch;
}
#endif
#ifdef REDE_DOS_BATCH
#include "dos_env.inc"
#include "batch.inc"
#endif
#if defined(REDE_GUI_CHILD) && GUI_ROLE==7
static int dos_table_program(const char *command)
{
    if (dos_eq(command, "TBLEDIT") || dos_eq(command, "TBLEDIT.EXE"))
        return 1;
    if (!cd_prefix56(command) && (!cd_active56 || !dos_qualified(command)))
        return 0;
    char path[DOS_LINE];
    return cd_path56(command, path, 0) &&
           (dos_eq(path, "D:/DBASE/TUI/TBLEDIT.EXE") || dos_eq(path, "D:/DBASE/TBLEDIT.EXE"));
}

static void dos_table_launch(char *arg)
{
    if (dos_capture)
    {
        dos_capture->rejected = 1;
        return;
    }
    if (*arg)
    {
        char *name = dos_batch_argument(&arg);
        unsigned n = name ? (unsigned)length(name) : 0;
        if (n >= 2 && *name == '"' && name[n - 1] == '"')
        {
            name[--n] = 0;
            name++;
            n--;
        }
        if (n < 5 || *dos_skip(arg) || !dos_eq(name + n - 4, ".DBF"))
        {
            dos.errorlevel = 1;
            dos_line("Usage: TBLEDIT [table.dbf]");
            return;
        }
        arg = name;
    }
    dos.errorlevel = 0;
    console_launch142(arg, GUI_CONSOLE_TBLEDIT);
}
#endif
static void dos_command(char *line)
{
    char *arg, *cmd;
#ifdef REDE_DOS_BATCH
    char *loop = dos_keyword(dos_skip(line), "FOR");
    if (loop)
    {
        dos_for_start(loop);
        return;
    }
    int supplied_argument;
    char expanded[DOS_INPUT];
    for (const char *p = line; *p; p++)
        if (*p == '%')
        {
            if (!dos_expand_batch(expanded, line))
            {
                dos.errorlevel = 1;
                dos_line("Expanded DOS command is too long.");
                return;
            }
            line = expanded;
            break;
        }
    for (;;)
    {
        const char *word_end = dos_skip(line);
        while (*word_end && *word_end != ' ' && *word_end != '\t')
            word_end++;
        supplied_argument = *word_end != 0;
        cmd = dos_token(line, &arg);
        if (!dos_eq(cmd, "IF"))
            break;
        if (pipe_in >= 0 || pipe_out >= 0)
        {
            dos_line("IF cannot be used in a pipe.");
            return;
        }
        line = dos_if_branch(arg);
        if (!line)
            return;
    }
    if (dos_capture && (dos_eq(cmd, "PAUSE") || dos_eq(cmd, "CLS") ||
                        dos_eq(cmd, "FORMAT") ||
                        (dos_batch == dos_capture->caller &&
                         (dos_eq(cmd, "GOTO") || dos_eq(cmd, "SHIFT")))))
    {
        dos_capture->rejected = 1;
        return;
    }
    if (dos_eq(cmd, "REM"))
        return;
    if (dos_eq(cmd, "SET"))
    {
        dos_set(arg);
        return;
    }
    if (dos_eq(cmd, "FOR"))
    {
        dos_for_start(arg);
        return;
    }
    if (dos_eq(cmd, "PAUSE"))
    {
        dos_pause(arg);
        return;
    }
    if (dos_eq(cmd, "ERRORLEVEL"))
    {
        if (*arg)
            dos_line("Usage: ERRORLEVEL");
        else
        {
            dos_uint(dos.errorlevel);
            dos_nl();
        }
        return;
    }
    if (dos_eq(cmd, "GOTO"))
    {
        dos_batch_goto(arg);
        return;
    }
    if (dos_eq(cmd, "CALL"))
    {
        dos_batch_call(arg);
        return;
    }
    if (dos_eq(cmd, "SHIFT"))
    {
        dos_batch_shift(arg);
        return;
    }
    if (dos_batch_name(cmd))
    {
        if (dos_batch)
        {
            dos.errorlevel = 1;
            dos_line("Use CALL to run a batch file from another batch file.");
        }
        else
            dos_batch_run(cmd, arg);
        return;
    }
#else
    cmd = dos_token(line, &arg);
#endif
    if (!*cmd)
        return;
    char path[DOS_LINE];
    int show_hidden = 0;
    if (dos_eq(cmd, "DIR"))
    {
        if (arg[0] == '/' && dos_upper(arg[1]) == 'A' && (!arg[2] || arg[2] == ' '))
        {
            show_hidden = 1;
            arg = dos_skip(arg + 2);
        }
        else
        {
            int n = length(arg);
            while (n && arg[n - 1] == ' ')
                arg[--n] = 0;
            if (n > 2 && arg[n - 3] == ' ' && arg[n - 2] == '/' && dos_upper(arg[n - 1]) == 'A')
            {
                show_hidden = 1;
                arg[n - 3] = 0;
            }
        }
    }

#ifdef REDE_SHELL54
    if(nc_command296(cmd,3)){
        if(dos_capture){dos_capture->rejected=1;return;}
        if(*arg||pipe_in>=0||pipe_out>=0)dos_line("Usage: NC32 (without pipes)");
        else {
#if defined(REDE_GUI_CHILD) && GUI_ROLE==7 && !defined(REDE_NC296_START)
            console_edit142=GUI_NC296;console_edit_drive142=cd_active56?'D':'C';console_edit_media142=0;console_edit_path142[0]=0;
#else
            nc_start296(&nc_text296_state,dos.cwd,cd_cwd56,cd_active56?'D':'C');
#endif
        }
        return;
    }
#endif
#if defined(REDE_GUI_CHILD) && GUI_ROLE==7
    if (dos_eq(cmd, "EDIT") || dos_eq(cmd, "EDIT.EXE"))
    {
        if(dos_capture){dos_capture->rejected=1;return;}
        console_launch142(arg, GUI_CONSOLE_EDIT);
        return;
    }
    if (dos_eq(cmd, "DBRUN") || dos_eq(cmd, "DBRUN.EXE"))
    {
        if(dos_capture){dos_capture->rejected=1;return;}
        if (!db_argument268(arg, path, sizeof path))
            dos_line("Usage: DBRUN file.pro | DBRUN file.wfo");
        else
            console_launch142(path, GUI_CONSOLE_DBRUN);
        return;
    }
    if (dos_table_program(cmd))
    {
        dos_table_launch(arg);
        return;
    }
#endif
#ifdef REDE_NETWORK70
    /* Bare disk diagnostics use the kernel directly, also without a CD.
  * Explicit .EXE names use the trusted PE application loader. */
    if (!dos_eq(cmd, "DISKINFO") && !dos_eq(cmd, "CHKDSK"))
    {
#ifdef REDE_DOS_BATCH
        if (dos_capture && dos_app_name70(cmd))
        {
            dos_capture->rejected = 1;
            return;
        }
        if (dos_batch && dos_app_name70(cmd))
        {
            dos.errorlevel = 1;
            dos_line("This program needs an interactive prompt.");
            return;
        }
#endif
        if (dos_app_command70(cmd, arg))
            return;
    }
#endif
    if (dos_eq(cmd, "CD..") || dos_eq(cmd, "CD\\"))
    {
        if (*arg)
        {
            dos_line("Usage: CD [path].");
            return;
        }
        arg = cmd + 2;
        cmd = (char *)"CD";
    }
#ifdef REDE_SHELL54
    if(dos_eq(cmd,"DOS21")){
        unsigned env=dos21_environment287();
        if(!env){dos_line("INT 21h service unavailable.");return;}
        dos_line(env==DOS21_TEXT287?"ReactOS DE / INT 21h resident / DOS32":"ReactOS DE / INT 21h resident");
        const char *run=dos21_subcommand288(arg,"RUN");
        if(run&&*run&&env==DOS21_TEXT287){
            char target[DOS_LINE];
            unsigned subsystem;
            if(dos_find_program(run,target,&subsystem)==DOS21_DOS32_PE287){
                dos.errorlevel=dos21_run_report288(target,0,dos21_text_line288);
                return;
            }
        }
        if(dos21_command288(arg,0,dos21_text_line288,&dos.errorlevel))return;
        if(*arg){
            unsigned sub=dos21_probe287(arg);
            dos_line(sub==DOS21_WIN32_PE287?"PE32: WIN32 graphical application":sub==DOS21_DOS32_PE287?"PE32: DOS32/console application":"PE32: not found or unsupported");
        }
        return;
    }
#endif
    if (dos_eq(cmd, "EXIT"))
    {
#ifdef REDE_DOS_BATCH
        if (dos_capture)
        {
            if (dos_batch != dos_capture->caller && dos_batch_exit(arg))
                return;
            dos_capture->rejected = 1;
            return;
        }
        if (dos_batch_exit(arg))
            return;
#endif
        dos.open = 0;
        return;
    }
    if (dos_eq(cmd, "CLS"))
    {
        dos.count = 0;
        dos.head = DOS_ROWS - 1;
        dos_nl();
        return;
    }
    if (dos_eq(cmd, "HELP"))
    {
        dos_line("FORMAT C:  DIR [/A] [path/mask]  CD [path]  MKDIR path  RMDIR path  DEL file");
        dos_line("ATTRIB [+R|-R|+H|-H|+S|-S|+A|-A] file  ECHO text  TYPE file");
        dos_line("CLS  HELP  EXIT   ECHO text > newfile (no overwrite).");
#ifdef REDE_DOS_BATCH
        dos_line("ECHO ON/OFF  ERRORLEVEL  IF [NOT] ERRORLEVEL n command");
        dos_line("CALL file.BAT [args]  SHIFT  GOTO label  EXIT /B [code]");
        dos_line("IF left==right command  FOR %i IN (items) DO command");
        dos_line("FOR /L %i IN (start,step,end) DO command");
        dos_line("FOR /R [path] %i IN (file patterns) DO command");
        dos_line("FOR /D %i IN (directory patterns) DO command");
        dos_line("FOR /D /R [path] %i IN (directory patterns) DO command");
        dos_line("FOR /F [options] %i IN (files, \"text\", or 'command') DO command");
        dos_line("FOR variables: %~fA full path, %~dpA directory, %~nxA file name");
        dos_line("FOR metadata: %~zA bytes, %~tA modified date/time, %~aA attributes");
        dos_line("FOR combination: %~ftzaA joins path, time, size and attributes");
        dos_line("PAUSE [> NUL:]  SET name=value  ECHO %CD%");
#endif
        dos_line("^ + Enter: continue input. &&: run commands in sequence.");
        dos_line("|: pipe output to next command. CAT or TYPE reads pipe input.");
#ifdef REDE_SHELL54
        dos_line("DOS21 [EXE] | RUN EXE | CALL [n] | UNLOAD pid");
        dos_line("MOUNT C:  DISKINFO C:  CHKDSK C: (read-only check)");
        dos_line("C: / D: / E: switch drive. EJECT E: safely removes USB media.");
#ifdef REDE_NETWORK70
        dos_line("PING IPCONFIG NETSTAT TRACERT ARP ROUTE NSLOOKUP NETDUMP");
        dos_line("EDIT [file]  MEM [/P|/D|/F|/?]");
#if defined(REDE_GUI_CHILD) && GUI_ROLE==7
        dos_line("DBRUN file.pro | DBRUN file.wfo");
        dos_line("TBLEDIT [table.dbf]");
#endif
        dos_line("MODLIST MODINFO MODDEPS MODLOAD MODUNLOAD MODSTART MODSTOP PEINFO DRVLIST");
#endif
#endif
        return;
    }
    if (dos_eq(cmd, "CAT") || (dos_eq(cmd, "TYPE") && !*arg && pipe_in >= 0))
    {
        if (*arg || pipe_in < 0)
        {
            dos_line("Usage: command | CAT (or TYPE).");
            return;
        }
        for (int i = 0; i < pipe_size[pipe_in]; i++)
            dos_put((u8)dos_pipe[pipe_in][i]);
        return;
    }
#ifdef REDE_SHELL54
    if (dos_eq(cmd, "MOUNT") || dos_eq(cmd, "DISKINFO") || dos_eq(cmd, "CHKDSK"))
    {
        if (dos_eq(cmd, "DISKINFO") && dos_eq(arg, "/DMA"))
        {
            rede_request54 r;
            int rc = shell_diskinfo115(&r, 2);
            dos_print("NIC DMA regions: ");
            dos_uint(r.offset);
            dos_nl();
            dos_print("Audit flags: ");
            dos_uint(r.flags);
            dos_nl();
            dos_line(rc         ? "DMA audit failed or unavailable."
                     : r.offset ? "DMA range/ownership/mapping checks passed."
                                : "No active NIC DMA regions.");
            return;
        }
        if (*arg && !dos_eq(arg, "C:"))
        {
            dos_line("Usage: MOUNT|DISKINFO|CHKDSK C:");
            return;
        }
        if (dos_eq(cmd, "MOUNT"))
        {
            if (!dos_mount290(1, 1))
            {
                dos.cwd[0] = 0;
                dos_usb_active69 = cd_active56 = 0;
                dos_line("C: mounted.");
            }
            return;
        }
        rede_request54 r;
        int check = dos_eq(cmd, "CHKDSK"), rc = shell_diskinfo115(&r, check);
        dos_line("C: Primary IDE slave; read-only diagnostic");
        dos_print("Sectors: ");
        dos_uint(r.offset);
        dos_nl();
        if (rc)
        {
            disk_error115(r.result);
            if (r.result == D115_CAPACITY || r.result == D115_OFFSET)
            {
                dos_print(r.result == D115_CAPACITY ? "BPB sectors: " : "BPB hidden sectors: ");
                dos_uint(r.buffer);
                dos_nl();
            }
            if (r.result == D115_MIRROR || r.result == D115_FATIO || r.result == D115_SCAN ||
                r.result == D115_ROOT_CHAIN)
            {
                dos_print(r.result == D115_MIRROR || r.result == D115_FATIO ? "Failure LBA: "
                                                                            : "Invalid cluster: ");
                dos_uint(r.buffer);
                dos_nl();
            }
            if (r.flags)
            {
                dos_print("ATA cmd/status/error/reason (decimal): ");
                for (int i = 0; i < 4; i++)
                {
                    if (i)
                        dos_put('/');
                    dos_uint((r.flags >> (i * 8)) & 255);
                }
                dos_nl();
                dos_print("ATA phase: ");
                dos_uint(r.attr);
                dos_nl();
            }
            dos_line("Volume unchanged.");
            return;
        }
        dos_line("Boot sector, FAT geometry and mirrors: OK");
        dos_print("Sectors/cluster: ");
        dos_uint(r.length);
        dos_print("  FAT copies: ");
        dos_uint(r.attr);
        dos_nl();
        if (check)
        {
            dos_print("Free clusters: ");
            dos_uint(r.size);
            dos_nl();
            dos_line("FAT entries and root chain OK (not full CHKDSK).");
        }
        dos_line("Volume unchanged.");
        return;
    }
    if (dos_eq(cmd, "E:") && !*arg)
    {
        if (!dos_usb_mount69())
        {
            dos_usb_active69 = 1;
            cd_active56 = 0;
        }
        return;
    }
    if (dos_eq(cmd, "EJECT"))
    {
        if (!dos_eq(arg, "E:") || !dos_usb_ready69() || shell_eject69(&dos_usb69))
        {
            dos_line("E: Eject failed; media may still be busy.");
            return;
        }
        dos_usb_active69 = 0;
        dos_usb_cwd69[0] = 0;
        dos_line("E: Safe to remove USB media.");
        return;
    }
    if (dos_eq(cmd, "C:") && !*arg)
        dos_usb_active69 = 0;
    if (!usb_prefix69(arg) && cd_command56(cmd, arg, show_hidden))
    {
        if (cd_active56)
            dos_usb_active69 = 0;
        return;
    }

#endif
    if (dos_eq(cmd, "ECHO"))
    {
#ifdef REDE_DOS_BATCH
        if (dos_eq(arg, "ON") || dos_eq(arg, "OFF"))
        {
            dos.echo_off = dos_eq(arg, "OFF");
            return;
        }
        if (!*arg)
        {
            if (supplied_argument)
                dos_nl();
            else
                dos_line(dos.echo_off ? "ECHO is off." : "ECHO is on.");
            return;
        }
#endif
        char *redir = arg;
        while (*redir && *redir != '>')
            redir++;
        if (!*redir)
        {
            dos_line(arg);
            return;
        }
        char *dest = dos_skip(redir + 1);
#ifdef REDE_SHELL54
        if (cd_prefix56(dest) || (cd_active56 && !c_prefix56(dest) && !usb_prefix69(dest)))
        {
            dos_line("D: CD-ROM is read-only.");
            return;
        }
#endif
        fat32 *fs = &dos_fs;
#ifdef REDE_SHELL54
        if (dos_use_usb69(dest))
        {
            if (!dos_usb_ready69())
                return;
            fs = &dos_usb69;
            if (dos_usb_path69(dest, path, 0, 0))
            {
                dos_line("Invalid E: path.");
                return;
            }
        }
        else
#endif
            if (dos_path(dest, path, 0))
        {
            dos_line("Invalid output path.");
            return;
        }
        *redir = 0;
        while (redir > arg && redir[-1] == ' ')
            *--redir = 0;
        if (fs == &dos_fs && dos_mount())
            return;
        fatfile f;
        u32 done, n = (u32)length(arg);
        static const char crlf[2] = {'\r', '\n'};
        fat_dos_date(dos_today());
        if (fat_create(fs, path, &f))
        {
            dos_line("Cannot create file (exists or disk error).");
            return;
        }
        if (fat_write_extend(&f, arg, n, &done) || done != n ||
            fat_write_extend(&f, crlf, 2, &done) || done != 2)
        {
            if (fs == &dos_fs)
                dos.write_locked = 1;
            dos_line("Write failed; file may be incomplete.");
            return;
        }
        dos_line("OK");
        return;
    }
    if (dos_eq(cmd, "FORMAT"))
    {
        if (!dos_eq(arg, "C:"))
        {
            dos_line("Usage: FORMAT C: (only IDE primary slave is supported).");
            return;
        }
#ifdef REDE_SHELL54
        if (shell_format54(R54_FORMAT_PREPARE, &dos.capacity))
        {
            dos_line("FORMAT refused: missing, unsupported or protected disk.");
            return;
        }
#else
        u8 b[512];
        u32 spc, spf;
        if (dos_probe() || format_geometry(dos.capacity, &spc, &spf) || dos_read(dos_ctx, 0, b) ||
            !format_allowed(b))
        {
            dos_line("FORMAT refused: missing, unsupported or protected disk.");
            return;
        }
#endif
        dos_line("WARNING: ALL FILES on C: (IDE primary slave) will be lost!");
        dos_print("Disk capacity: ");
        dos_uint(dos.capacity / 2048);
        dos_line(" MiB (rounded down).");
        dos_line("Quick FAT32 format. Type YES or JA and Enter to confirm.");
#ifndef REDE_SHELL54
        for (int i = 0; i < 512; i++)
            dos.confirm_sector[i] = b[i];
#endif
        dos.confirm = 1;
        return;
    }
    int cd = dos_eq(cmd, "CD") || dos_eq(cmd, "CHDIR"), dir = dos_eq(cmd, "DIR"),
        mkdir = dos_eq(cmd, "MKDIR"), rmdir = dos_eq(cmd, "RMDIR"), del = dos_eq(cmd, "DEL"),
        attr = dos_eq(cmd, "ATTRIB"), type = dos_eq(cmd, "TYPE");
    if (!(cd || dir || mkdir || rmdir || del || attr || type))
    {
#if defined(REDE_SHELL54)
        if(dos21_environment287()==DOS21_TEXT287){
            char target[DOS_LINE];
            unsigned sub;
            unsigned eligible=dos_find_program(cmd,target,&sub);
            if(eligible==DOS21_DOS32_PE287&&!*arg){
                dos.errorlevel=dos21_run_report288(target,0,dos21_text_line288);
                return;
            }
            if(sub==DOS21_WIN32_PE287){
                dos.errorlevel=11;
                dos_line("ReactOS DE detected: WIN32 application.");
                dos_line("Start the GUI Desktop to run this program.");
                return;
            }
            if(sub==DOS21_DOS32_PE287){
                dos.errorlevel=11;
                dos_line("DOS32 application detected; unsupported standalone format or arguments.");
                return;
            }
        }
#endif
#ifdef REDE_DOS_BATCH
        dos.errorlevel = 1;
        int n = length(cmd);
        if (n > 4 && dos_eq(cmd + n - 4, ".EXE"))
        {
            dos_print("Program not found: ");
            dos_line(cmd);
            return;
        }
#endif
        dos_line("Bad command or file name.");
        return;
    }
    u8 set = 0, clear = 0;
    if (attr)
    {
        while (*arg == '+' || *arg == '-')
        {
            char *next;
            char *flag = dos_token(arg, &next);
            int bit = dos_upper(flag[1]);
            bit = bit == 'A' ? 32 : bit == 'R' ? 1 : bit == 'H' ? 2 : bit == 'S' ? 4 : 0;
            if (!bit || flag[2])
            {
                dos_line("Invalid attribute.");
                return;
            }
            if (*flag == '+')
            {
                set |= bit;
                clear &= (u8)~bit;
            }
            else
            {
                clear |= bit;
                set &= (u8)~bit;
            }
            arg = next;
        }
    }
    fat32 *fs = &dos_fs;
    char *cwd = dos.cwd;
#ifdef REDE_SHELL54
    int usb = dos_use_usb69(arg);
    if (usb)
    {
        if (!dos_usb_ready69())
            return;
        fs = &dos_usb69;
        cwd = dos_usb_cwd69;
    }
#endif
    if (attr && !*arg)
    {
        if (set || clear)
        {
            dos_line("Specify a file to change attributes.");
            return;
        }
        if ((fs != &dos_fs || !dos_mount()) && fat_dos_list(fs, cwd, dos_attr_entry, 0))
            dos_line("Directory read error.");
        return;
    }
    char mask[13];
#ifdef REDE_SHELL54
    if (usb ? dos_usb_path69(arg, path, cd || dir, dir ? mask : 0)
            : (dir ? dos_dir_path(arg, path, mask) : dos_path(arg, path, cd)))
#else
    if (dir ? dos_dir_path(arg, path, mask) : dos_path(arg, path, cd))
#endif
    {
        dos_line(fs == &dos_fs ? "Invalid C: path (use short 8.3 names)."
                               : "Invalid E: path (use short 8.3 names).");
        return;
    }
    if (fs == &dos_fs && dos_mount())
        return;
    int rc = -1;
    if (dir)
    {
        dos_listing_fs69(fs, path, mask, show_hidden);
        return;
    }
    if (cd)
    {
        if (fat_dos_directory(fs, path))
        {
            dos_line("Directory not found.");
            return;
        }
        for (int i = 0; i <= length(path); i++)
            cwd[i] = path[i];
#ifdef REDE_SHELL54
        if (usb)
        {
            dos_usb_active69 = 1;
            cd_active56 = 0;
        }
#endif
        if (!*arg)
        {
            dos_display_path();
            dos_nl();
        }
        return;
    }
    if (rmdir)
    {
        int n = length(path);
        if (n <= length(cwd) && fmt_equal((const u8 *)path, cwd, n) && (!cwd[n] || cwd[n] == '/'))
        {
            dos_line("Cannot remove current directory or its parent.");
            return;
        }
    }
    if (mkdir)
    {
        fat_dos_date(dos_today());
        rc = fat_mkdir(fs, path);
    }
    else if (rmdir)
        rc = fat_rmdir(fs, path);
    else if (del)
        rc = fat_delete(fs, path);
    else if (attr)
    {
        u8 a;
        rc = fat_dos_attr(fs, path, set, clear, &a);
        if (!rc)
        {
            dos_attr_print(a);
            dos_line(arg);
            return;
        }
    }
    else if (type)
    {
        fatfile f;
        u8 b[512];
        u32 got, remaining = 65536;
        rc = fat_open(fs, path, &f);
        if (!rc)
        {
            while (remaining && f.pos < f.size)
            {
                u32 n = remaining < sizeof(b) ? remaining : sizeof(b);
                if (fat_read(&f, b, n, &got) || !got)
                {
                    rc = -1;
                    break;
                }
                for (u32 i = 0; i < got; i++)
                    dos_put(b[i]);
                remaining -= got;
            }
            dos_nl();
            if (f.pos < f.size && !rc)
                dos_line("TYPE output limited to 64 KiB.");
        }
    }
    if (fs == &dos_fs && !dos_fs.write)
        dos.write_locked = 1;
    dos_line(rc ? "File or disk operation failed." : "OK");
}
#if defined(REDE_TEXTUI_MODULE) && !defined(REDE_SHELL54)
static void dos_hex(u8 v)
{
    const char *h = "0123456789ABCDEF";
    dos_print("0x");
    dos_put(h[v >> 4]);
    dos_put(h[v & 15]);
}
static void dos_draw(void);
static void dos_busy(const char *msg)
{
    dos_draw();
    int y = 1 + min(DOS_VIEW, dos.count);
    fill(0, y, W, 1, ' ', 0x07);
    text(1, y, msg, 0x07, W);
    volatile u16 *vga = (volatile u16 *)0xb8000;
    for (int i = W; i < 24 * W; i++)
        vga[i] = s.frame[i];
}
static void dos_format_progress(const format_report *r)
{
    char msg[] = "Formatting C: 000% - do not reset or power off!";
    u32 percent = r->total ? r->done * 100 / r->total : 0;
    msg[14] = (char)('0' + percent / 100);
    msg[15] = (char)('0' + percent / 10 % 10);
    msg[16] = (char)('0' + percent % 10);
    dos_busy(msg);
}
#endif
#ifdef REDE_SHELL54
static void dos_draw(void);
static void dos_busy(const char *msg)
{
    dos_draw();
    int y = 1 + min(DOS_VIEW, dos.count);
    fill(0, y, W, 1, ' ', 0x07);
    text(1, y, msg, 0x07, W);
    (void)RedePresent(s.frame, -1);
}
#else
static void dos_format_error(void)
{
    dos_print("Phase: ");
    dos_line(fmt_report.phase);
    dos_print("Operation: ");
    dos_line(fmt_report.operation);
    dos_print("LBA: ");
    dos_uint(fmt_report.lba);
    dos_nl();
#ifdef REDE_TEXTUI_MODULE
    const ata_diagnostic *d = ata_pio_diagnostic();
    if (d->reason)
    {
        dos_print("ATA CMD=");
        dos_hex(d->command);
        dos_print(" STATUS=");
        dos_hex(d->status);
        dos_print(" ERROR=");
        dos_hex(d->error);
        dos_nl();
        dos_print("ATA LBA: ");
        dos_uint(d->lba);
        dos_print(" phase: ");
        dos_uint(d->phase);
        dos_print(" reason: ");
        dos_uint(d->reason);
        dos_nl();
    }
#endif
}
#endif
static void dos_clear_input(void)
{
    dos.len = dos.pos = 0;
    dos.input[0] = 0;
    dos.hist_pos = 0;
    dos.draft[0] = 0;
    dos.scroll = 0;
}
static void dos_copy(char *dest, const char *src)
{
    int i = 0;
    while ((dest[i] = src[i]) != 0)
        i++;
}
static void dos_history_add(const char *line)
{
    if (!*line)
        return;
    dos_copy(dos.history[dos.hist_next], line);
    dos.hist_next = (dos.hist_next + 1) % DOS_HISTORY;
    if (dos.hist_count < DOS_HISTORY)
        dos.hist_count++;
}
/* Commit exactly once, then detach the input before any command produces output. */
static int dos_pipe_forbidden(const char *p, int n)
{
    char word[8];
    int i = 0;
    while (n && *p == ' ')
    {
        p++;
        n--;
    }
    while (n && *p != ' ' && i < 7)
    {
        word[i++] = *p++;
        n--;
    }
    word[i] = 0;
    return dos_eq(word, "FORMAT") || dos_eq(word, "CLS") || dos_eq(word, "EXIT")
#ifdef REDE_DOS_BATCH
        || dos_eq(word, "PAUSE") ||
           dos_eq(word, "CALL") || dos_eq(word, "FOR")
#endif
        ;
}
static int dos_chain_for_file(char *p)
{
#ifdef REDE_DOS_BATCH
    char *arg = dos_keyword(dos_skip(p), "FOR");
    return arg && arg[0] == '/' && dos_upper((u8)arg[1]) == 'F' &&
           (arg[2] == ' ' || arg[2] == '\t');
#else
    (void)p;
    return 0;
#endif
}

/* The quoted source in FOR /F IN (...) has its own command separators. */
static int dos_chain_separator(char **cursor, int *quoted, int for_file)
{
    char *p = *cursor;
    if (*p == '"')
        *quoted = !*quoted;
#ifdef REDE_DOS_BATCH
    if (for_file && !*quoted && *p == '(')
    {
        char *end = dos_for_command_end(p);
        if (end)
        {
            *cursor = end;
            return 0;
        }
    }
#else
    (void)for_file;
#endif
    return !*quoted && *p == '|' ? 1 : !*quoted && p[0] == '&' && p[1] == '&' ? 2 : 0;
}

static void dos_execute_chain(char *line, const char *original, int echo)
{
    char *p = line;
    int for_file = dos_chain_for_file(p);
    int quoted = 0, has = 0, chain = 0, group_pipe = 0, prev_pipe = 0;
    /* Validate all separators and forbid interactive/control commands in pipes. */
    for (char *q = line;; q++)
    {
        int sep = dos_chain_separator(&q, &quoted, for_file);
        if (!*q || sep)
        {
            if (!has || quoted)
            {
#ifdef REDE_DOS_BATCH
                dos.errorlevel = 1;
#endif
                dos_line("Invalid command chain or unmatched quote.");
                return;
            }
            if ((prev_pipe || sep == 1) && dos_pipe_forbidden(p, (int)(q - p)))
            {
#ifdef REDE_DOS_BATCH
                dos.errorlevel = 1;
                dos_line("FORMAT, CLS and EXIT cannot be piped. PAUSE, CALL and FOR also require a direct command.");
#else
                dos_line("FORMAT, CLS and EXIT cannot be piped.");
#endif
                return;
            }
            if (!*q)
                break;
            chain = 1;
            has = 0;
            prev_pipe = sep == 1;
            if (sep == 2)
                q++;
            p = q + 1;
            for_file = dos_chain_for_file(p);
        }
        else if (*q != ' ')
            has = 1;
    }
    p = line;
    for_file = dos_chain_for_file(p);
    quoted = 0;
    pipe_in = pipe_out = -1;
    group_pipe = 0;
    /* Echo each && group once, before its output is captured. */
    for (char *q = line;; q++)
    {
        int sep = dos_chain_separator(&q, &quoted, for_file);
        if (!*q || sep)
        {
            int last = !*q;
            if (echo && !group_pipe)
            {
                char *end = q;
                int qt = 0;
                if (sep == 1)
                {
                    for (; *end; end++)
                        if (dos_chain_separator(&end, &qt, 0) == 2)
                            break;
                }
                char saved = *end;
                *end = 0;
                char *shown = dos_skip(p);
                int len = length(shown);
                while (len && shown[len - 1] == ' ')
                    len--;
                char tail = shown[len];
                shown[len] = 0;
                dos_echo_command(chain ? shown : original);
                shown[len] = tail;
                *end = saved;
            }
            if (sep)
                *q = 0;
            char *cmd = dos_skip(p);
            int n = length(cmd);
            while (n && cmd[n - 1] == ' ')
                cmd[--n] = 0;
            pipe_out = sep == 1 ? (pipe_in == 0 ? 1 : 0) : -1;
            if (pipe_out >= 0)
            {
                pipe_size[pipe_out] = 0;
                pipe_overflow = 0;
                pipe_col = 0;
            }
#ifdef REDE_DOS_BATCH
            dos_job *before = dos_jobs;
#endif
            dos_command(cmd);
#ifdef REDE_DOS_BATCH
            if (dos_capture && (dos_capture->error || dos_capture->rejected))
            {
                pipe_in = pipe_out = -1;
                return;
            }
            if (dos.paused || dos_jobs != before)
            {
                if (sep == 2 && dos.open && !dos.confirm)
                    dos_queue_chain(before, q + 2, echo);
                pipe_in = pipe_out = -1;
                return;
            }
#endif
            int next = pipe_out;
            pipe_out = -1;
            pipe_in = next;
            if (next >= 0 && pipe_overflow)
            {
                pipe_in = -1;
#ifdef REDE_DOS_BATCH
                if (dos_capture)
                {
                    dos_capture->error = 29;
                    return;
                }
#endif
                dos_line("Pipe buffer overflow (8 KiB); remaining commands cancelled.");
                return;
            }
            if (last || !dos.open
#ifdef REDE_DOS_BATCH
                || (dos_batch && dos_batch->jumped)
#endif
            )
            {
                pipe_in = -1;
                return;
            }
   #ifdef REDE_NETWORK70
            if (dos_app_status70)
            {
                pipe_in = -1;
                if (!last)
                    dos_line("Remaining commands cancelled: network program running.");
                return;
            }
   #endif
            if (dos.confirm)
            {
                pipe_in = -1;
                dos_line("Remaining commands cancelled: confirmation required.");
                return;
            }
            group_pipe = sep == 1;
            if (sep == 2)
                q++;
            p = q + 1;
            for_file = dos_chain_for_file(p);
        }
    }
}
static void dos_submit(void)
{
    char line[DOS_INPUT], original[DOS_INPUT];
#ifdef REDE_NETWORK70
    if (dos_app_status70)
    {
        if (dos_app_status70 != APP70_PROMPT && dos_app_status70 != APP70_SECRET)
            return;
        if ((unsigned)dos.len >= APP70_IN)
        {
            dos_line("Input too long.");
            return;
        }
        if (dos_app_status70 == APP70_PROMPT)
        {
            dos_print(dos_app_prompt70);
            dos_line(dos.input);
        }
        else
            dos_nl();
        dos_app_request70(APP70_INPUT, 0, dos.input);
        volatile u8 *w = (volatile u8 *)dos.input;
        for (unsigned i = 0; i < sizeof dos.input; i++)
            w[i] = 0;
        dos_clear_input();
        return;
    }
#endif
    if (!dos.confirm && dos.len && dos.pos == dos.len && dos.input[dos.len - 1] == '^')
    {
        int n = 0;
        for (int i = dos.len - 1; i >= 0 && dos.input[i] == '^'; i--)
            n++;
        if (n & 1)
        {
            if (dos.len < DOS_INPUT - 1)
            {
                dos.input[dos.len++] = '\n';
                dos.input[dos.len] = 0;
                dos.pos = dos.len;
            }
            else
                dos_line("Input limit reached; edit or press ESC.");
            return;
        }
    }
    dos_copy(original, dos.input);
    if (!dos.confirm)
        dos_history_add(dos.input);
    int n = 0;
    for (int i = 0; i < dos.len; i++)
    {
        if (dos.input[i] == '^' && dos.input[i + 1] == '\n')
        {
            i++;
            continue;
        }
        if (dos.input[i] == '\n')
        {
            line[n++] = ' ';
            continue;
        }
        line[n++] = dos.input[i];
    }
    line[n] = 0;
    if (dos.confirm)
        dos_echo_command(line);
    dos_clear_input();
    if (dos.confirm)
    {
        dos.confirm = 0;
        if (dos_eq(line, "YES") || dos_eq(line, "JA"))
        {
#ifdef REDE_SHELL54
            dos_busy("Formatting C: - do not reset or power off!");
            int rc = shell_format54(R54_FORMAT_COMMIT, &dos.capacity);
#else
            u32 expected = dos.capacity;
            u8 b[512];
#ifdef REDE_TEXTUI_MODULE
            /* Display a busy indication before synchronous PIO, even if the command
   * takes many seconds. Normal diff rendering restores the row afterward. */
            dos_busy("Formatting C: - do not reset or power off!");
#endif
            fmt_report = (format_report){"Confirmation recheck", "IDENTIFY", 0, 0, 0};
#ifdef REDE_TEXTUI_MODULE
            fmt_progress = dos_format_progress;
#endif
            int rc = -1;
            if (!dos_probe())
            {
                fmt_report.operation = "CAPACITY";
                if (expected == dos.capacity)
                {
                    fmt_report.operation = "READ SECTOR";
                    if (!dos_read(dos_ctx, 0, b))
                    {
                        fmt_report.operation = "COMPARE";
                        if (fmt_same(b, dos.confirm_sector))
                            rc = format_volume(dos_ctx, dos_read, dos_write, dos.capacity);
                    }
                }
            }
            fmt_progress = 0;
            if (rc)
                dos_format_error();
#endif
            dos.write_locked = rc != 0;
            if (!rc)
                dos.cwd[0] = 0;
            dos_line(rc ? "FORMAT FAILED. Disk may be incomplete; do not use it."
                        : "FORMAT complete. FAT32 verified, C: ready.");
        }
        else
        {
#ifdef REDE_SHELL54
            (void)shell_format54(R54_FORMAT_CANCEL, 0);
#endif
            dos_line("FORMAT cancelled. No sectors written.");
        }
    }
    else if (*dos_skip(line))
    {
#ifdef REDE_DOS_BATCH
        dos_prompt_budget = (dos_batch_budget){0, 0};
#endif
        dos_execute_chain(line, original, 1);
#ifdef REDE_DOS_BATCH
        dos_run_jobs();
#endif
    }
    else
        dos_echo_command(line);
}
static void dos_show(void)
{
    if (!dos.count)
    {
        dos.head = DOS_ROWS - 1;
        dos_nl();
        dos_line("ReactOS DE - DOS Command Prompt");
        dos_line("Type HELP for commands. EXIT returns to dBASE.");
    }
    dos.open = 1;
    dos.scroll = 0;
    s.drag = s.context = s.kmode = 0;
    s.menu = NONE;
}
static void dos_key(u32 scan, u32 ch)
{
#ifdef REDE_DOS_BATCH
    if (dos.paused)
    {
        if (scan || ch)
        {
            dos.paused = 0;
            dos.scroll = 0;
            dos_run_jobs();
        }
        return;
    }
#endif
#ifdef REDE_SHELL54
    if(nc_text296_state.active){
        nc_key296(&nc_text296_state,scan,ch,nc_text_cols296,nc_text_rows296);
#ifdef REDE_NC296_START
        if(!nc_text296_state.active)dos.open=0;
#endif
        return;
    }
#endif
#ifdef REDE_NETWORK70
    if (dos_app_status70 && (ch == 27 || ch == 3 || scan == 1))
    {
        dos_app_stop70();
        volatile u8 *w = (volatile u8 *)dos.input;
        for (unsigned i = 0; i < sizeof dos.input; i++)
            w[i] = 0;
        dos_clear_input();
        return;
    }
    if (dos_app_status70 == APP70_RUNNING)
        return;
#endif
    if (ch == 27 || scan == 1)
    {
        if (dos.confirm)
        {
            dos.confirm = 0;
#ifdef REDE_SHELL54
            (void)shell_format54(R54_FORMAT_CANCEL, 0);
#endif
            dos_line("FORMAT cancelled. No sectors written.");
        }
        dos_clear_input();
        return;
    }
    if (ch == 13)
    {
        dos_submit();
        return;
    }
    if (scan == 0x49)
    {
        dos.scroll = clamp(dos.scroll + DOS_VIEW, 0, max(0, dos.count - DOS_VIEW));
        return;
    }
    if (scan == 0x51)
    {
        dos.scroll = max(0, dos.scroll - DOS_VIEW);
        return;
    }
    dos.scroll = 0;
    if ((scan == 0x48 || scan == 0x50) && !dos.confirm
#ifdef REDE_NETWORK70
        && !dos_app_status70
#endif
    )
    {
        if (scan == 0x48)
        {
            if (!dos.hist_pos)
                dos_copy(dos.draft, dos.input);
            if (dos.hist_pos < dos.hist_count)
                dos.hist_pos++;
        }
        else
        {
            if (!dos.hist_pos)
                return;
            dos.hist_pos--;
        }
        dos_copy(dos.input,
                 dos.hist_pos
                     ? dos.history[(dos.hist_next - dos.hist_pos + DOS_HISTORY) % DOS_HISTORY]
                     : dos.draft);
        dos.len = dos.pos = length(dos.input);
        return;
    }
    if (scan == 0x4b)
    {
        dos.pos = max(0, dos.pos - 1);
        return;
    }
    if (scan == 0x4d)
    {
        dos.pos = min(dos.len, dos.pos + 1);
        return;
    }
    if (scan == 0x47)
    {
        dos.pos = 0;
        return;
    }
    if (scan == 0x4f)
    {
        dos.pos = dos.len;
        return;
    }
    if (ch == 8 && dos.pos)
    {
        dos.pos--;
        for (int i = dos.pos; i < dos.len; i++)
            dos.input[i] = dos.input[i + 1];
        dos.len--;
        return;
    }
    if (scan == 0x53 && dos.pos < dos.len)
    {
        for (int i = dos.pos; i < dos.len; i++)
            dos.input[i] = dos.input[i + 1];
        dos.len--;
        return;
    }
    if (printable(ch) && dos.len < DOS_INPUT - 1)
    {
        for (int i = dos.len; i >= dos.pos; i--)
            dos.input[i + 1] = dos.input[i];
        dos.input[dos.pos++] = (char)ch;
        dos.len++;
    }
}
static void dos_draw(void)
{
#ifdef REDE_SHELL54
    if(nc_text296_state.active){int o[2]={1,2};nc_text_cols296=DOS_COLS;nc_text_rows296=DOS_VIEW;nc_draw296(&nc_text296_state,nc_text_cols296,nc_text_rows296,nc_text_put296,o);s.caret=NONE;return;}
#endif
    fill(0, 1, W, H-2, ' ', 0x07);
#ifdef REDE_SHELL54
    text(1, 1,
         cd_active56        ? " MS-DOS Prompt - D:"
         : dos_usb_active69 ? " MS-DOS Prompt - E:"
                            : " MS-DOS Prompt - C:",
         0x70, W);
#else
    text(1, 1, " MS-DOS Prompt - C:", 0x70, W);
#endif
    text(45, 1, "[X]", 0x70, W);
    /* Completed lines and the active multi-row editor share the viewport. */
    if (dos.scroll)
    {
        int n = min(DOS_VIEW, dos.count - dos.scroll), first = dos.head - dos.scroll - n + 1;
        for (int j = 0; j < n; j++)
        {
            int r = (first + j + DOS_ROWS * 2) % DOS_ROWS;
            for (int i = 0; i < DOS_COLS; i++)
                cell(1 + i, 2 + j, vga_char((u8)(dos.lines[r][i]?dos.lines[r][i]:' ')), 0x07);
        }
        s.caret = NONE;
    }
    else
    {
        char p[DOS_INPUT];
        dos_prompt_string(p);
        const char *prompt = dos.confirm ? "Confirm> " : p;
        const char *shown = dos.input;
#ifdef REDE_NETWORK70
        char hidden[DOS_INPUT];
        if (dos_app_status70)
        {
            prompt =
                dos_app_status70 == APP70_RUNNING ? "[Running - Esc cancels]" : dos_app_prompt70;
            if (dos_app_status70 == APP70_SECRET)
            {
                for (int i = 0; i < dos.len; i++)
                    hidden[i] = '*';
                hidden[dos.len] = 0;
                shown = hidden;
            }
        }
#endif
#ifdef REDE_DOS_BATCH
        if (dos.paused)
            prompt = shown = "";
#endif
        struct dos_layout measure = {.draw = 2};
        dos_layout_run(&measure, prompt, shown, dos.pos);
        int rows = measure.row + 1, first = max(0, measure.cr - DOS_VIEW + 1);
        if (rows > DOS_VIEW && measure.cr >= rows - DOS_VIEW)
            first = rows - DOS_VIEW;
        int history = first ? 0 : min(dos.count - 1, max(0, DOS_VIEW - rows));
        for (int j = 0; j < history; j++)
        {
            int r = (dos.head - history + j + DOS_ROWS) % DOS_ROWS;
            for (int i = 0; i < DOS_COLS; i++)
                cell(1 + i, 2 + j, vga_char((u8)(dos.lines[r][i]?dos.lines[r][i]:' ')), 0x07);
        }
        struct dos_layout render = {.draw = 1, .first = first, .top = 2 + history};
        dos_layout_run(&render, prompt, shown, dos.pos);
        s.caret = (2 + history + measure.cr - first) * W + 1 + measure.cc;
#ifdef REDE_DOS_BATCH
        if (dos.paused)
            s.caret = NONE;
#endif
    }
    fill(0, H-1, W, 1, ' ', 0x30);
    text(1, H-1, "Esc Clear   PgUp/PgDn Scroll   Up/Down History   F1 Help   EXIT", 0x30, W);
}
