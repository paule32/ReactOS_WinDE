/* Independent window geometry in the console process.  The DOS
 * renderer uses the current desktop width minus two border cells. */
static struct
{
    int x, y, w, h, left, drag, gx, gy;
} cw141 = {5, 3, 68, 19, 0, 0, 0, 0};
static u16 cw_surface141[MAX_W213 * MAX_H211];
static void cw_close141(void)
{
#ifdef REDE_SHELL54
    if(nc_job298.active){nc_cancel298(&nc_text296_state);return;}
    nc_text296_state.active=0;nc_text296_state.queue300=nc_text296_state.last_job300=0;
#endif
    if (dos.confirm)
    {
        (void)shell_format54(R54_FORMAT_CANCEL, 0);
        dos.confirm = 0;
    }
    dos_app_stop70();
    for (unsigned i = 0; i < sizeof dos.input; i++)
        dos.input[i] = 0;
    dos_clear_input();
#ifdef REDE_DOS_BATCH
    dos_jobs_cancel();
    dos_env_reset();
#endif
    dos.open = 0;
}
static void cw_mouse141(int x, int y, int pressed, int held, int wheel)
{
    int rx = x - cw141.x, ry = y - cw141.y;
    int rows = cw141.h - 2, cols = min(cw141.w - 2,DOS_COLS), limit = max(0, dos.count - rows);
    if (cw141.drag)
    {
        if (!held)
        {
            cw141.drag = 0;
            return;
        }
        if (cw141.drag == 1)
        {
            cw141.x = clamp(x - cw141.gx, 2 - cw141.w, W - 2);
            cw141.y = clamp(y - cw141.gy, 1, H - 2);
        }
        else
        {
            cw141.w = clamp(x - cw141.x + 1, 24, W);
            cw141.h = clamp(y - cw141.y + 1, 5, H - 2);
        }
        return;
    }
    if (wheel)
    {
        if(nc_text296_state.active){nc_key296(&nc_text296_state,wheel>0?0x49:0x51,0,cols,rows);return;}
        dos.scroll = clamp(dos.scroll - wheel * 3, 0, limit);
        return;
    }
    if (!pressed)
        return;
    if (ry == 0)
    {
        if (rx >= 1 && rx <= 3)
        {
            cw_close141();
            return;
        }
        cw141.drag = 1;
        cw141.gx = rx;
        cw141.gy = ry;
        return;
    }
    if (rx == cw141.w - 1 && ry == cw141.h - 1)
    {
        cw141.drag = 2;
        return;
    }
    if (rx == cw141.w - 1 && ry > 0 && ry < cw141.h - 1)
    {
        if (ry == 1)
            dos.scroll = min(limit, dos.scroll + 1);
        else if (ry == cw141.h - 2)
            dos.scroll = max(0, dos.scroll - 1);
        else
            dos.scroll = clamp((cw141.h - 3 - ry) * limit / max(1, cw141.h - 4), 0, limit);
        return;
    }
    if (ry == cw141.h - 1 && rx > 0 && rx < cw141.w - 1)
    {
        int m = max(0, DOS_COLS - cols);
        if (rx == 1)
            cw141.left = max(0, cw141.left - 1);
        else if (rx == cw141.w - 2)
            cw141.left = min(m, cw141.left + 1);
        else
            cw141.left = clamp((rx - 1) * m / max(1, cw141.w - 3), 0, m);
    }
}
static void cw_draw141(void)
{
    int x = cw141.x, y = cw141.y, w = cw141.w, h = cw141.h, rows = h - 2, cols = min(w - 2,DOS_COLS);
    int limit = max(0, dos.count - rows);
    dos.scroll = clamp(dos.scroll, 0, limit);
    cw141.left = clamp(cw141.left, 0, max(0, DOS_COLS - cols));
    if(nc_text296_state.active){
        s.caret=NONE;box_frame(x,y,w,h,0x07);text(x+1,y,"[x]",0x0f,x+w-1);
        text(x+5,y," NC32 - DOS Prompt ",0x0f,x+w-1);
        int o[2]={x+1,y+1};nc_text_cols296=cols;nc_text_rows296=rows;
        nc_draw296(&nc_text296_state,cols,rows,nc_text_put296,o);return;
    }
    dos_draw();
    int caret = s.caret;
    for (int i = 0; i < W * H; i++)
    {
        cw_surface141[i] = s.frame[i];
        s.frame[i] = 0;
    }
    s.caret = NONE;
    box_frame(x, y, w, h, 0x07);
    text(x + 1, y, "[x]", 0x0f, x + w - 1);
    text(x + max(5, (w - 12) / 2), y, " DOS Prompt ", 0x0f, x + w - 1);
    int first = 0;
    if (!dos.scroll && caret >= 0)
        first = max(0, caret / W - 2 - rows + 1);
    if (dos.scroll)
    {
        int n = min(rows, max(0, dos.count - dos.scroll)), start = dos.head - dos.scroll - n + 1;
        for (int j = 0; j < n; j++)
        {
            int r = (start + j + DOS_ROWS * 2) % DOS_ROWS;
            for (int i = 0; i < cols; i++)
                cell(x + 1 + i, y + 1 + j, vga_char((u8)(dos.lines[r][cw141.left+i]?dos.lines[r][cw141.left+i]:' ')), 0x07);
        }
    }
    else
    {
        for (int j = 0; j < rows && first + j < DOS_VIEW; j++)
            for (int i = 0; i < cols; i++)
            {
                u16 c = cw_surface141[(2 + first + j) * W + 1 + cw141.left + i];
                cell(x + 1 + i, y + 1 + j, c & 255, c >> 8);
            }
        if (caret >= 0)
        {
            int cx = caret % W - 1 - cw141.left, cy = caret / W - 2 - first;
            if (cx >= 0 && cx < cols && cy >= 0 && cy < rows && x + 1 + cx >= 0 && x + 1 + cx < W &&
                y + 1 + cy >= 1 && y + 1 + cy < H - 1)
                s.caret = (y + 1 + cy) * W + x + 1 + cx;
        }
    }
    for (int j = 1; j < h - 1; j++)
        cell(x + w - 1, y + j, 176, 0x07);
    for (int i = 1; i < w - 1; i++)
        cell(x + i, y + h - 1, 176, 0x07);
    cell(x + w - 1, y + 1, 30, 0x0f);
    cell(x + w - 1, y + h - 2, 31, 0x0f);
    cell(x + 1, y + h - 1, 17, 0x0f);
    cell(x + w - 2, y + h - 1, 16, 0x0f);
    cell(x + w - 1, y + h - 1, 217, 0x0f);
    if (h > 4)
        cell(x + w - 1, y + 2 + (h - 5) * (limit - dos.scroll) / max(1, limit), 219, 0x07);
    if (w > 4)
        cell(x + 2 + (w - 5) * cw141.left / max(1, DOS_COLS - cols), y + h - 1, 219, 0x07);
}
