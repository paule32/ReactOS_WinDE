/* Native C64 screen editor: screen RAM, color RAM and logical 80-column lines.
 * Included in retro.c to keep the existing native module ABI. */
#define C64_COLS 40
#define C64_ROWS 25
#define C64_X 80
#define C64_Y 100
#define C64_N (C64_COLS*C64_ROWS)
static const u16 c64_palette[16] = {BLACK,
                                    WHITE,
                                    RGB(136, 0, 0),
                                    RGB(170, 255, 238),
                                    RGB(204, 68, 204),
                                    RGB(0, 204, 85),
                                    RGB(64, 58, 215),
                                    RGB(238, 238, 119),
                                    RGB(221, 136, 85),
                                    RGB(102, 68, 0),
                                    RGB(255, 119, 119),
                                    RGB(68, 68, 68),
                                    RGB(119, 119, 119),
                                    RGB(170, 255, 102),
                                    RGB(160, 160, 255),
                                    RGB(187, 187, 187)};
static const u8 *c64_rom;
static int c64_active, c64_cx, c64_cy, c64_cursor_on, c64_bank, c64_reverse, c64_ctrl, c64_full,
    c64_pending_wrap;
static u8 c64_cells[C64_N], c64_colors[C64_N], c64_dirty[C64_N], c64_cont[C64_ROWS];
static u8 c64_current_color, c64_bg, c64_border;
static void c64_mark(int x, int y)
{
    c64_dirty[y * 40 + x] = 1;
}
static void c64_all(void)
{
    for (int i = 0; i < C64_N; i++)
        c64_dirty[i] = 1;
}
#include "c64_chips186.inc"
static void c64_present(void);
#include "c64_mouse191.inc"
static void c64_draw_cell(int col, int row)
{
    int i = row * 40 + col, x = C64_X + col * 16, y = C64_Y + row * 16;
    u8 code = c64_cells[i], ink = c64_colors[i] & 15u;
    if (!c64_graphics191() && c64_cursor_on && col == c64_cx && row == c64_cy)
    {
        code ^= 128u;
        ink = c64_current_color;
    }
    int fast=(vic[17]&0x70)==16 && !(vic[22]&16) && !vic[21] && c64_video_base()==1024 && ((vic[24]&14)==4||(vic[24]&14)==6);
    const u8 *g=c64_rom+(c64_bank*256u+code)*8u;
    for (int j = 0; j < 8; j++)
        for (int k = 0; k < 8; k++)
        {
            u16 v = c64_palette[fast?((g[j]&(128u>>k))?ink:c64_bg):c64_pixel186((unsigned)i,(unsigned)k,(unsigned)j,code,ink,c64_bg)];
            u16 *p = scene + (y + j * 2) * W + x + k * 2;
            p[0] = p[1] = p[W] = p[W + 1] = v;
        }
    if (c64_graphics191() && c64_mouse_intersects191(col,row))
        c64_mouse_blit191(x,y,16,16,1);
    else
        for (int j = 0; j < 16; j++)
            for (int k = 0; k < 16; k++)
                screen[(u32)(y + j) * stride + x + k] = scene[(y + j) * W + x + k];
}
static void c64_present(void)
{
    int graphics = c64_graphics191();
    int changed = c64_full;
    if (c64_mouse_drawn191 && !graphics)
    {
        c64_mouse_erase191();
        c64_rx191=c64_ry191=0;
    }
    if (c64_full)
    {
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++)
            {
                u16 v = c64_palette[c64_border];
                scene[y * W + x] = v;
                screen[(u32)y * stride + x] = v;
            }
        c64_full = 0;
        c64_all();
    }
    for (int i = 0; i < C64_N; i++)
        if (c64_dirty[i])
        {
            c64_dirty[i] = 0;
            c64_draw_cell(i % 40, i / 40);
        }
    if (graphics && (!c64_mouse_drawn191 || changed))
        c64_mouse_overlay191();
}
static void c64_clear_row(int r)
{
    for (int x = 0; x < 40; x++)
    {
        int i = r * 40 + x;
        c64_cells[i] = 32;
        c64_colors[i] = c64_current_color;
        c64_dirty[i] = 1;
    }
    c64_cont[r] = 0;
}
static void c64_clear(void)
{
    for (int r = 0; r < 25; r++)
        c64_clear_row(r);
    c64_cx = c64_cy = c64_pending_wrap = 0;
}
static void c64_copy_row(int d, int s)
{
    for (int x = 0; x < 40; x++)
    {
        c64_cells[d * 40 + x] = c64_cells[s * 40 + x];
        c64_colors[d * 40 + x] = c64_colors[s * 40 + x];
        c64_dirty[d * 40 + x] = 1;
    }
    c64_cont[d] = c64_cont[s];
}
static void c64_scroll(void)
{
    for (int y = 1; y < 25; y++)
        c64_copy_row(y - 1, y);
    c64_clear_row(24);
    c64_cont[0] = 0;
}
static void c64_down(void)
{
    if (c64_cy < 24)
        c64_cy++;
    else
        c64_scroll();
}
static void c64_newline(void)
{
    c64_pending_wrap = 0;
    c64_cx = 0;
    if (c64_cy < 24 && c64_cont[c64_cy + 1])
        c64_down();
    c64_down();
    c64_reverse = 0;
}
static void c64_right(void)
{
    if (c64_cx < 39)
        c64_cx++;
    else
    {
        c64_cx = 0;
        c64_down();
    }
}
static void c64_left(void)
{
    if (c64_cx)
        c64_cx--;
    else if (c64_cy)
    {
        c64_cy--;
        c64_cx = 39;
    }
}
static void c64_advance(void)
{
    if (c64_cx < 39)
    {
        c64_cx++;
        return;
    }
    c64_cx = 0;
    if (c64_cont[c64_cy])
    {
        c64_cx = 39;
        c64_pending_wrap = 1;
        return;
    }
    if (c64_cy < 24 && c64_cont[c64_cy + 1])
    {
        c64_cy++;
        return;
    }
    /* Extend a logical line to 80 chars, preserving following screen rows. */
    if (c64_cy == 24)
    {
        c64_scroll();
        c64_cy = 23;
    }
    for (int y = 24; y > c64_cy + 1; y--)
        c64_copy_row(y, y - 1);
    c64_clear_row(++c64_cy);
    c64_cont[c64_cy] = 1;
}
static void c64_delete(int back)
{
    if (back && c64_pending_wrap)
    {
        c64_pending_wrap = 0;
        back = 0;
    }
    if (back)
    {
        if (!c64_cx && !c64_cont[c64_cy])
            return;
        c64_left();
    }
    int i = c64_cy * 40 + c64_cx, end = (c64_cy + 1) * 40;
    if (c64_cy < 24 && c64_cont[c64_cy + 1])
        end += 40;
    for (; i + 1 < end; i++)
    {
        c64_cells[i] = c64_cells[i + 1];
        c64_colors[i] = c64_colors[i + 1];
        c64_dirty[i] = 1;
    }
    c64_cells[i] = 32;
    c64_colors[i] = c64_current_color;
    c64_dirty[i] = 1;
}
static void c64_insert(void)
{
    int i = c64_cy * 40 + c64_cx, end = (c64_cy + 1) * 40;
    if (c64_cy < 24 && c64_cont[c64_cy + 1])
        end += 40;
    for (int j = end - 1; j > i; j--)
    {
        c64_cells[j] = c64_cells[j - 1];
        c64_colors[j] = c64_colors[j - 1];
        c64_dirty[j] = 1;
    }
    c64_cells[i] = 32;
    c64_colors[i] = c64_current_color;
    c64_dirty[i] = 1;
}
static int c64_petscii_screen(unsigned p)
{
    if (p >= 32 && p <= 63)
        return (int)p;
    if (p >= 64 && p <= 95)
        return (int)p - 64;
    if (p >= 96 && p <= 127)
        return (int)p - 32;
    if (p >= 160 && p <= 191)
        return (int)p - 64;
    if (p >= 192 && p <= 254)
        return (int)p - 128;
    if (p == 255)
        return 94;
    return -1;
}
static u8 c64_screen_petscii(u8 c)
{
    c &= 127u;
    if (c < 32)
        return c + 64;
    if (c < 64)
        return c;
    if (c < 96)
        return c + 32;
    return c + 64;
}
static const u8 c64_color_codes[16] = {144, 5,   28,  159, 156, 30,  31,  158,
                                       129, 149, 150, 151, 152, 153, 154, 155};
static void c64_putc(unsigned p)
{
    for (int i = 0; i < 16; i++)
        if (p == c64_color_codes[i])
        {
            c64_current_color = (u8)i;
            return;
        }
    if (p < 32 || p >= 128)
    {
        if (p != 13 && p != 141 && p != 20)
            c64_pending_wrap = 0;
    }
    switch (p)
    {
    case 13:
    case 141:
        c64_newline();
        return;
    case 17:
        c64_down();
        return;
    case 145:
        if (c64_cy)
            c64_cy--;
        return;
    case 29:
        c64_right();
        return;
    case 157:
        c64_left();
        return;
    case 19:
        c64_cx = c64_cy = 0;
        return;
    case 147:
        c64_clear();
        return;
    case 20:
        c64_delete(1);
        return;
    case 148:
        c64_insert();
        return;
    case 18:
        c64_reverse = 1;
        return;
    case 146:
        c64_reverse = 0;
        return;
    case 14:
        c64_bank = 1;
        c64_all();
        return;
    case 142:
        c64_bank = 0;
        c64_all();
        return;
    default:
        break;
    }
    int code = c64_petscii_screen(p);
    if (code < 0)
        return;
    if (c64_pending_wrap)
    {
        c64_pending_wrap = 0;
        c64_cx = 0;
        c64_down();
    }
    int i = c64_cy * 40 + c64_cx;
    c64_cells[i] = (u8)(code | (c64_reverse ? 128 : 0));
    c64_colors[i] = c64_current_color;
    c64_dirty[i] = 1;
    c64_advance();
}
static void c64_text(const char *s)
{
    while (*s)
        c64_putc((u8)*s++);
}
static void c64_write_at(int col, int row, const char *s)
{
    while (*s && col < 40)
    {
        int code = c64_petscii_screen((u8)*s++);
        if (code >= 0)
            c64_cells[row * 40 + col] = (u8)code;
        col++;
    }
}
static void c64_boot_text(void)
{
    c64_current_color = 14;
    c64_bg = 6;
    c64_border = 14;
    c64_bank = c64_reverse = c64_ctrl = 0;
    c64_clear();
    c64_write_at(4, 1, "**** COMMODORE 64 BASIC V2 ****");
    c64_write_at(1, 3, "64K RAM SYSTEM  38911 BASIC BYTES FREE");
    c64_write_at(0, 5, "READY.");
    c64_cx = 0;
    c64_cy = 6;
    c64_cursor_on = 1;
    c64_full = 1;
}
