/* Four desktop accessories, owned entirely by TVISION. */
typedef struct
{
    int kind, x, y, drag, dx, dy, ascii, year, month, day, cy, cm, cd, blank, moves, board[16];
    int op, fresh, frac, error, pressed;
    int value, acc;
} gadget_state63;
static gadget_state63 slots63[5];
static gadget_state63 *current63 = &slots63[0];
#define g62 (*current63)
static int order63[4], count63, focus63, capture63;
static int desktop_cols63 = 80, desktop_rows63 = 25;
static void select63(int k)
{
    current63 = &slots63[k];
}
static void raise63(int k)
{
    int i = 0;
    while (i < count63 && order63[i] != k)
        i++;
    if (i == count63)
        order63[count63++] = k;
    else
    {
        for (; i + 1 < count63; i++)
            order63[i] = order63[i + 1];
        order63[count63 - 1] = k;
    }
    focus63 = k;
    select63(k);
}
static void close63(void)
{
    int k = g62.kind;
    g62.kind = 0;
    g62.drag = 0;
    g62.pressed = -1;
    capture63 = 0;
    for (int i = 0; i < count63; i++)
        if (order63[i] == k)
        {
            for (int j = i; j + 1 < count63; j++)
                order63[j] = order63[j + 1];
            count63--;
            break;
        }
    focus63 = count63 ? order63[count63 - 1] : 0;
    select63(focus63);
}
static void cancel_capture63(void)
{
    if (capture63)
    {
        slots63[capture63].drag = 0;
        slots63[capture63].pressed = -1;
        capture63 = 0;
    }
}
TV_API void TGadgetBlur(void)
{
    cancel_capture63();
    focus63 = 0;
    select63(0);
}
TV_API int TGadgetCount(void)
{
    return count63;
}
TV_API int TGadgetFocus(int kind)
{
    if (kind < 1 || kind > 4 || !slots63[kind].kind)
        return 0;
    raise63(kind);
    return 1;
}

static int gw62(void)
{
    return g62.kind == 1 ? 36 : g62.kind == 2 ? 26 : g62.kind == 3 ? 25 : 25;
}
static int gh62(void)
{
    return g62.kind == 1 ? 13 : g62.kind == 2 ? 15 : g62.kind == 3 ? 12 : 12;
}
static void position63(int x, int y)
{
    int right = desktop_cols63 - gw62(), bottom = desktop_rows63 - 1 - gh62();
    g62.x = x < 0 || right < 0 ? 0 : x > right ? right : x;
    g62.y = y < 1 || bottom < 1 ? 1 : y > bottom ? bottom : y;
}
TV_API void TGadgetSetDesktop(int cols, int rows)
{
    if (cols < 2 || rows < 3 || (cols == desktop_cols63 && rows == desktop_rows63))
        return;
    desktop_cols63 = cols;
    desktop_rows63 = rows;
    cancel_capture63();
    for (int i = 0; i < count63; i++)
    {
        select63(order63[i]);
        position63(g62.x, g62.y);
    }
    select63(focus63);
}
static void num62(char *s, unsigned n, int width)
{
    for (int i = width - 1; i >= 0; i--)
    {
        s[i] = (char)('0' + n % 10);
        n /= 10;
    }
    s[width] = 0;
}
static int leap62(int y)
{
    return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0);
}
static int days62(int y, int m)
{
    static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return d[m - 1] + (m == 2 && leap62(y));
}
static int dow62(int y, int m)
{
    int n = 0;
    for (int i = 1900; i < y; i++)
        n += 365 + leap62(i);
    for (int i = 1; i < m; i++)
        n += days62(y, i);
    return (n + 1) % 7;
}
static void move62(int p, int count)
{
    int b = g62.blank;
    if (p < 0 || p >= 16 ||
        !((p / 4 == b / 4 && (p == b - 1 || p == b + 1)) || p == b - 4 || p == b + 4))
        return;
    g62.board[b] = g62.board[p];
    g62.board[p] = 0;
    g62.blank = p;
    g62.moves += count;
}
static void puzzle62(void)
{
    static unsigned seed = 0x6271;
    unsigned r = seed;
    int prev = -1;
    for (int i = 0; i < 16; i++)
        g62.board[i] = (i + 1) % 16;
    g62.blank = 15;
    g62.moves = 0;
    for (int i = 0; i < 100; i++)
    {
        int b = g62.blank, p[4], n = 0;
        if (b % 4)
            p[n++] = b - 1;
        if (b % 4 < 3)
            p[n++] = b + 1;
        if (b >= 4)
            p[n++] = b - 4;
        if (b < 12)
            p[n++] = b + 4;
        r = r * 1664525u + 1013904223u;
        int k = (int)((r >> 16) % (unsigned)n);
        if (p[k] == prev)
            k = (k + 1) % n;
        prev = b;
        move62(p[k], 0);
    }
    seed = r;
}
TV_API void TGadgetOpen(int kind, unsigned date)
{
    if (kind == 0)
    {
        for (int i = 1; i <= 4; i++)
            slots63[i].kind = 0;
        count63 = focus63 = capture63 = 0;
        select63(0);
        return;
    }
    if (kind < 1 || kind > 4)
        return;
    if (slots63[kind].kind)
    {
        raise63(kind);
        return;
    }
    raise63(kind);
    g62.kind = kind;
    position63(kind <= 2 ? 5 : kind == 3 ? 35 : 53, kind == 2 ? 7 : 3);
    g62.drag = 0;
    g62.pressed = -1;
    g62.ascii = 0;
    g62.cy = 1980 + (int)(date >> 9);
    g62.cm = (date >> 5) & 15;
    g62.cd = date & 31;
    if (g62.cm < 1 || g62.cm > 12)
    {
        g62.cm = 1;
        g62.cd = 1;
    }
    g62.year = g62.cy;
    g62.month = g62.cm;
    g62.day = g62.cd;
    g62.op = 0;
    g62.value = g62.acc = 0;
    g62.fresh = 1;
    g62.frac = g62.error = 0;
    puzzle62();
}
TV_API int TGadgetActive(void)
{
    return focus63;
}
static void month62(int d)
{
    int m = g62.month + d, y = g62.year;
    if (m == 0)
    {
        m = 12;
        y--;
    }
    if (m == 13)
    {
        m = 1;
        y++;
    }
    if (y >= 1900 && y <= 9999)
    {
        g62.month = m;
        g62.year = y;
    }
}
/* Fixed-point thousandths; no FPU or CRT dependency. */
static unsigned long long div62(unsigned long long a, unsigned b)
{
    unsigned long long q = 0, r = 0;
    for (int i = 63; i >= 0; i--)
    {
        r = (r << 1) | ((a >> i) & 1);
        if (r >= b)
        {
            r -= b;
            q |= 1ull << i;
        }
    }
    return q;
}
static void calc62(int c)
{
    if (c == 'c' || c == 'C')
    {
        g62.value = g62.acc = 0;
        g62.op = g62.error = g62.frac = 0;
        g62.fresh = 1;
        return;
    }
    if (g62.error)
        return;
    if (c >= '0' && c <= '9')
    {
        if (g62.fresh)
        {
            g62.value = 0;
            g62.frac = 0;
            g62.fresh = 0;
        }
        int sign = g62.value < 0 ? -1 : 1;
        if (g62.frac)
        {
            static const int f[] = {0, 100, 10, 1};
            if (g62.frac <= 3)
            {
                g62.value += sign * (c - '0') * f[g62.frac];
                g62.frac++;
            }
        }
        else if (g62.value <= 99999999 && g62.value >= -99999999)
            g62.value = g62.value * 10 + sign * (c - '0') * 1000;
        return;
    }
    if (c == '.')
    {
        if (g62.fresh)
        {
            g62.value = 0;
            g62.fresh = 0;
            g62.frac = 0;
        }
        if (!g62.frac)
            g62.frac = 1;
        return;
    }
    if (c == 8)
    {
        g62.value = (g62.value / 10000) * 1000;
        g62.frac = 0;
        return;
    }
    if (c == '~')
    {
        g62.value = -g62.value;
        return;
    }
    if (c == '%')
    {
        g62.value /= 100;
        return;
    }
    if (c == '+' || c == '-' || c == '*' || c == '/' || c == '=' || c == 13)
    {
        if (g62.op && !g62.fresh)
        {
            long long v = 0;
            int a = g62.acc, b = g62.value;
            switch (g62.op)
            {
            case '+':
                v = (long long)a + b;
                break;
            case '-':
                v = (long long)a - b;
                break;
            case '*':
            case '/':
            {
                if (g62.op == '/' && !b)
                {
                    g62.error = 1;
                    return;
                }
                unsigned aa = (unsigned)(a < 0 ? -a : a), bb = (unsigned)(b < 0 ? -b : b);
                unsigned long long z = g62.op == '*' ? div62((unsigned long long)aa * bb, 1000)
                                                     : div62((unsigned long long)aa * 1000, bb);
                if (z > 999999999)
                {
                    g62.error = 1;
                    return;
                }
                v = (a < 0) != (b < 0) ? -(long long)z : (long long)z;
                break;
            }
            }
            if (v > 999999999 || v < -999999999)
            {
                g62.error = 1;
                return;
            }
            g62.value = (int)v;
        }
        g62.acc = g62.value;
        g62.op = c == '=' || c == 13 ? 0 : c;
        g62.fresh = 1;
        g62.frac = 0;
    }
}
static const char keys62[] = "C\b%~789/456*123-0.=+";
TV_API int TGadgetKey(unsigned scan, unsigned ch)
{
    if (!focus63)
        return 0;
    select63(focus63);
    if (ch == 27 || scan == 0x3e)
    {
        close63();
        return 1;
    }
    if (g62.kind == 1)
    {
        int d = scan == 0x4b ? -1 : scan == 0x4d ? 1 : scan == 0x48 ? -32 : scan == 0x50 ? 32 : 0;
        if (d)
            g62.ascii = (g62.ascii + d + 256) % 256;
        else if (ch && ch < 256)
            g62.ascii = (int)ch;
    }
    else if (g62.kind == 2)
        calc62((int)ch);
    else if (g62.kind == 3)
    {
        if (scan == 0x4b || scan == 0x49)
            month62(-1);
        if (scan == 0x4d || scan == 0x51)
            month62(1);
        if (ch == 't' || ch == 'T')
        {
            g62.year = g62.cy;
            g62.month = g62.cm;
        }
    }
    else
    {
        int b = g62.blank;
        if (scan == 0x4b && b % 4)
            move62(b - 1, 1);
        if (scan == 0x4d && b % 4 < 3)
            move62(b + 1, 1);
        if (scan == 0x48)
            move62(b - 4, 1);
        if (scan == 0x50)
            move62(b + 4, 1);
        if (ch == 'n' || ch == 'N')
            puzzle62();
    }
    return 1;
}
static int hit62(int x, int y)
{
    x -= g62.x;
    y -= g62.y;
    if (g62.kind == 2 && x >= 3 && x < 23 && y >= 4 && y <= 12 && !((y - 4) % 2) &&
        ((x - 3) % 5) < 4)
        return (y - 4) / 2 * 4 + (x - 3) / 5;
    return -1;
}
static int mouse_one63(int x, int y, int pressed, int held)
{
    if (!g62.kind)
        return 0;
    if (g62.drag)
    {
        if (!held)
            g62.drag = 0;
        else
            position63(x - g62.dx, y - g62.dy);
        return 1;
    }
    if (g62.pressed >= 0)
    {
        if (!held)
        {
            int p = g62.pressed;
            g62.pressed = -1;
            if (hit62(x, y) == p)
                calc62(keys62[p]);
        }
        return 1;
    }
    if (!pressed)
        return 1;
    int a = x - g62.x, b = y - g62.y;
    if (a < 0 || a >= gw62() || b < 0 || b >= gh62())
        return 1;
    if (b == 0)
    {
        if (a >= 1 && a <= 3)
            close63();
        else
        {
            g62.drag = 1;
            g62.dx = a;
            g62.dy = b;
        }
        return 1;
    }
    if (g62.kind == 1 && a >= 2 && a < 34 && b >= 2 && b < 10)
        g62.ascii = (b - 2) * 32 + a - 2;
    else if (g62.kind == 2)
        g62.pressed = hit62(x, y);
    else if (g62.kind == 3 && b == 2)
    {
        if (a <= 3)
            month62(-1);
        if (a >= 21)
            month62(1);
    }
    else if (g62.kind == 4 && a >= 2 && a < 18 && b >= 2 && b < 6)
        move62((b - 2) * 4 + (a - 2) / 4, 1);
    return 1;
}
TV_API int TGadgetMouse(int x, int y, int pressed, int held)
{
    if (capture63)
    {
        select63(capture63);
        mouse_one63(x, y, pressed, held);
        if (!held)
            capture63 = 0;
        select63(focus63);
        return 1;
    }
    if (!pressed)
        return 0;
    if (x >= 0 && x < desktop_cols63 && y >= 1 && y < desktop_rows63 - 1)
        for (int i = count63 - 1; i >= 0; i--)
        {
            int k = order63[i];
            select63(k);
            if (x >= g62.x && x < g62.x + gw62() && y >= g62.y && y < g62.y + gh62())
            {
                raise63(k);
                mouse_one63(x, y, pressed, held);
                if (focus63 == k && (g62.drag || g62.pressed >= 0))
                    capture63 = k;
                return 1;
            }
        }
    TGadgetBlur();
    return 0;
}
static void label62(tv_surface *f, int x, int y, const char *s, int a)
{
    TTextSurface(f, x, y, s, a, f->cols);
}
static void draw_one63(tv_surface *f)
{
    if (!g62.kind)
        return;
    int x = g62.x, y = g62.y, w = gw62(), h = gh62(),
        a = g62.kind <= 2   ? 0x70
            : g62.kind == 3 ? 0x3e
                            : 0x1e;
    char n[16];
    static const char *titles[] = {"", "ASCII Chart", "Pocket Calculator", "Calendar", "Puzzle"};
    TFillSurface(f, x + w, y + 1, 2, h, ' ', 0x00);
    TFillSurface(f, x + 2, y + h, w, 1, ' ', 0x00);
    tv_frame(f, (tv_rect){x, y, w, h}, titles[g62.kind], a);
    if (g62.kind == 1)
    {
        for (int i = 0; i < 256; i++)
            tv_put(f, x + 2 + i % 32, y + 2 + i / 32, i, i == g62.ascii ? 0x2f : a);
        label62(f, x + 2, y + 11, "Char:", a);
        tv_put(f, x + 8, y + 11, g62.ascii, a);
        label62(f, x + 11, y + 11, "Decimal:", a);
        num62(n, (unsigned)g62.ascii, 3);
        label62(f, x + 20, y + 11, n, a);
        label62(f, x + 24, y + 11, "Hex:", a);
        static const char hex[] = "0123456789ABCDEF";
        n[0] = hex[g62.ascii >> 4];
        n[1] = hex[g62.ascii & 15];
        n[2] = 0;
        label62(f, x + 29, y + 11, n, a);
    }
    else if (g62.kind == 2)
    {
        TFillSurface(f, x + 2, y + 2, 22, 1, ' ', 0x1f);
        if (g62.error)
            label62(f, x + 3, y + 2, "Error", 0x1f);
        else
        {
            unsigned v = (unsigned)(g62.value < 0 ? -g62.value : g62.value), whole = v / 1000,
                     frac = v % 1000;
            num62(n, whole, 9);
            int j = 0;
            while (j < 8 && n[j] == '0')
                j++;
            label62(f, x + 3, y + 2, g62.value < 0 ? "-" : " ", 0x1f);
            label62(f, x + 4, y + 2, n + j, 0x1f);
            int at = x + 4 + 9 - j;
            tv_put(f, at, y + 2, '.', 0x1f);
            num62(n, frac, 3);
            label62(f, at + 1, y + 2, n, 0x1f);
        }
        for (int i = 0; i < 20; i++)
        {
            char b[4] = {' ', keys62[i], ' ', 0};
            if (i == 1)
                b[1] = '<';
            if (i == 3)
                b[1] = '~';
            int bx = x + 3 + (i % 4) * 5, by = y + 4 + (i / 4) * 2;
            TButtonSurface(f, bx, by, 3, b, g62.pressed == i, 0x20, a);
        }
    }
    else if (g62.kind == 3)
    {
        static const char *months[] = {"January",   "February", "March",    "April",
                                       "May",       "June",     "July",     "August",
                                       "September", "October",  "November", "December"};
        tv_put(f, x + 2, y + 2, 27, a);
        tv_put(f, x + 22, y + 2, 26, a);
        label62(f, x + 4, y + 2, months[g62.month - 1], a);
        num62(n, (unsigned)g62.year, 4);
        label62(f, x + 16, y + 2, n, a);
        label62(f, x + 2, y + 3, "Su Mo Tu We Th Fr Sa", a);
        int start = dow62(g62.year, g62.month);
        for (int d = 1; d <= days62(g62.year, g62.month); d++)
        {
            int p = start + d - 1;
            num62(n, (unsigned)d, 2);
            if (d < 10)
                n[0] = ' ';
            label62(f, x + 2 + p % 7 * 3, y + 4 + p / 7, n,
                    g62.year == g62.cy && g62.month == g62.cm && d == g62.cd ? 0x2f : a);
        }
        label62(f, x + 2, y + 10, "T: Today", a);
    }
    else
    {
        for (int i = 0; i < 16; i++)
        {
            int p = g62.board[i];
            if (p)
            {
                char b[4] = {' ', (char)('A' + p - 1), ' ', 0};
                label62(f, x + 2 + (i % 4) * 4, y + 2 + i / 4, b, 0x71);
            }
        }
        label62(f, x + 2, y + 7, "Moves:", a);
        num62(n, (unsigned)g62.moves % 1000000, 6);
        label62(f, x + 9, y + 7, n, a);
        int solved = 1;
        for (int i = 0; i < 16; i++)
            if (g62.board[i] != (i + 1) % 16)
                solved = 0;
        label62(f, x + 2, y + 9, solved ? "Solved! N: New" : "N: New puzzle", a);
    }
}

TV_API void TGadgetDrawSurface(tv_surface *f)
{
    if (!f || !f->cells)
        return;
    for (int i = 0; i < count63; i++)
    {
        select63(order63[i]);
        draw_one63(f);
    }
    select63(focus63);
}
TV_API void TGadgetDraw(tv_cell *f)
{
    tv_surface surface = {f, 80, 25};
    TGadgetDrawSurface(&surface);
}
