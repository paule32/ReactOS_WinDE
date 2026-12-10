/* Private Ring-3 calculator model: four decimal places, checked fixed point.
 * No floating point state or compiler runtime 64-bit divide needed. */
#define CAL_SCALE168 10000
#define CAL_LIMIT168 2147483647
static int32_t cal_value168, cal_left168, cal_memory168, cal_rhs168;
static unsigned cal_op168, cal_repeat168, cal_new168, cal_error168, cal_decimal168, cal_digits168,
    cal_entered168;
static uint64_t cal_div168(uint64_t a, uint32_t b)
{
    uint64_t q = 0, r = 0;
    for (int i = 63; i >= 0; i--)
    {
        r = (r << 1) | ((a >> i) & 1);
        if (r >= b)
        {
            r -= b;
            q |= (uint64_t)1 << i;
        }
    }
    return q;
}
static int32_t cal_checked168(int64_t v)
{
    if (v > CAL_LIMIT168 || v < -CAL_LIMIT168)
    {
        cal_error168 = 1;
        return 0;
    }
    return (int32_t)v;
}
static int32_t cal_ratio168(int64_t a, int32_t b)
{
    if (!b)
    {
        cal_error168 = 1;
        return 0;
    }
    unsigned neg = (a < 0) != (b < 0);
    uint64_t q =
        cal_div168(a < 0 ? (uint64_t)-a : (uint64_t)a, b < 0 ? 0u - (uint32_t)b : (uint32_t)b);
    if (q > CAL_LIMIT168)
    {
        cal_error168 = 1;
        return 0;
    }
    return neg ? -(int32_t)q : (int32_t)q;
}
static int32_t cal_apply168(int32_t a, int32_t b, unsigned op)
{
    switch (op)
    {
    case '+':
        return cal_checked168((int64_t)a + b);
    case '-':
        return cal_checked168((int64_t)a - b);
    case '*':
        return cal_ratio168((int64_t)a * b, CAL_SCALE168);
    case '/':
        return cal_ratio168((int64_t)a * CAL_SCALE168, b);
    default:
        return b;
    }
}
static void cal_reset168(void)
{
    cal_value168 = cal_left168 = cal_rhs168 = 0;
    cal_op168 = cal_repeat168 = cal_new168 = cal_error168 = cal_decimal168 = cal_digits168 =
        cal_entered168 = 0;
}
static unsigned cal_keys168[30] = {0,   0,   0,   8,   'E', 'C', 'M', '7', '8', '9',
                                   '/', 'Q', 'R', '4', '5', '6', '*', '%', 'S', '1',
                                   '2', '3', '-', 'I', 'm', '0', 'N', '.', '+', '='};
static void cal_input168(unsigned ch)
{
    if (ch == 'C' || ch == 'c')
    {
        cal_reset168();
        return;
    }
    if (ch == 'M')
    {
        cal_memory168 = 0;
        return;
    }
    if (ch == 'E')
    {
        cal_value168 = 0;
        cal_error168 = cal_decimal168 = cal_digits168 = 0;
        cal_new168 = 0;
        cal_entered168 = 1;
        return;
    }
    if (cal_error168)
        return;
    if (ch == 'R')
    {
        cal_value168 = cal_memory168;
        cal_new168 = cal_entered168 = 1;
        return;
    }
    if (ch == 'S')
    {
        cal_memory168 = cal_value168;
        return;
    }
    if (ch == 'm')
    {
        cal_memory168 = cal_checked168((int64_t)cal_memory168 + cal_value168);
        return;
    }
    if (ch == '.' || (ch >= '0' && ch <= '9'))
    {
        if (cal_new168)
        {
            if (!cal_op168)
                cal_repeat168 = 0;
            cal_value168 = 0;
            cal_decimal168 = cal_digits168 = cal_new168 = 0;
        }
        cal_entered168 = 1;
        if (ch == '.')
        {
            cal_decimal168 = 1;
            return;
        }
        int32_t n = (int32_t)(ch - '0'), sgn = cal_value168 < 0 ? -1 : 1;
        if (cal_decimal168)
        {
            static const int32_t step[] = {1000, 100, 10, 1};
            if (cal_digits168 < 4)
                cal_value168 =
                    cal_checked168((int64_t)cal_value168 + sgn * n * step[cal_digits168++]);
        }
        else
            cal_value168 = cal_checked168((int64_t)cal_value168 * 10 + sgn * n * CAL_SCALE168);
        return;
    }
    if (ch == 8)
    {
        if (!cal_new168)
        {
            if (cal_decimal168 && cal_digits168)
            {
                static const int32_t step[] = {1000, 100, 10, 1};
                int32_t p = step[--cal_digits168] * 10;
                cal_value168 = cal_value168 / p * p;
            }
            else if (cal_decimal168)
                cal_decimal168 = 0;
            else
                cal_value168 = cal_value168 / CAL_SCALE168 / 10 * CAL_SCALE168;
        }
        return;
    }
    if (ch == 'N')
    {
        cal_value168 = -cal_value168;
        cal_entered168 = 1;
        return;
    }
    if (ch == 'Q')
    {
        if (cal_value168 < 0)
        {
            cal_error168 = 1;
            return;
        }
        uint64_t n = (uint64_t)(uint32_t)cal_value168 * CAL_SCALE168;
        uint32_t lo = 0, hi = 5000000;
        while (lo < hi)
        {
            uint32_t mid = lo + (hi - lo + 1) / 2;
            if ((uint64_t)mid * mid <= n)
                lo = mid;
            else
                hi = mid - 1;
        }
        cal_value168 = (int32_t)lo;
        cal_new168 = cal_entered168 = 1;
        return;
    }
    if (ch == 'I')
    {
        cal_value168 = cal_ratio168((int64_t)CAL_SCALE168 * CAL_SCALE168, cal_value168);
        cal_new168 = cal_entered168 = 1;
        return;
    }
    if (ch == '%')
    {
        cal_value168 = cal_op168 == '+' || cal_op168 == '-'
                           ? cal_ratio168((int64_t)cal_left168 * cal_value168, CAL_SCALE168 * 100)
                           : cal_value168 / 100;
        cal_entered168 = 1;
        return;
    }
    if (ch == 13)
        ch = '=';
    if (ch != '+' && ch != '-' && ch != '*' && ch != '/' && ch != '=')
        return;
    if (cal_op168)
    {
        if (cal_entered168 || ch == '=')
        {
            cal_rhs168 = cal_value168;
            cal_repeat168 = cal_op168;
            cal_value168 = cal_apply168(cal_left168, cal_value168, cal_op168);
        }
    }
    else if (ch == '=' && cal_repeat168)
        cal_value168 = cal_apply168(cal_value168, cal_rhs168, cal_repeat168);
    cal_left168 = cal_value168;
    cal_op168 = ch == '=' ? 0 : ch;
    cal_new168 = 1;
    cal_decimal168 = cal_digits168 = cal_entered168 = 0;
}
static void cal_view168(panel159_wire *w)
{
    if (cal_error168)
    {
        cp(w->lines[0], 48, "Arithmetic error");
        return;
    }
    char *d = w->lines[0];
    uint32_t n = cal_value168 < 0 ? 0u - (uint32_t)cal_value168 : (uint32_t)cal_value168;
    if (cal_value168 < 0)
        *d++ = '-';
    dec(d, n / CAL_SCALE168);
    d += len(d);
    uint32_t frac = n % CAL_SCALE168;
    if (frac || cal_decimal168)
    {
        *d++ = '.';
        unsigned digits = 4;
        while (digits > 1 && frac % 10 == 0 && !cal_decimal168)
        {
            frac /= 10;
            digits--;
        }
        if (cal_decimal168)
        {
            digits = cal_digits168;
            for (unsigned i = digits; i < 4; i++)
                frac /= 10;
        }
        for (unsigned i = digits; i; i--)
        {
            d[i - 1] = (char)('0' + frac % 10);
            frac /= 10;
        }
        d += digits;
        *d = 0;
    }
    if (cal_memory168)
        cp(w->lines[1], 48, "M");
    cp(w->status, 96, "Ready");
}
