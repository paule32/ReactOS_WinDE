#ifdef REDE_GMP285
#include "calculator285.h"
#else
/* Signed 32-bit numeric range with four decimal places in a 64-bit
 * fixed-point accumulator. No floating-point or compiler divide helpers. */
#define CAL_SCALE168 10000u
#define CAL_MAX239 INT64_C(21474836470000)
#define CAL_MIN239 (-INT64_C(21474836480000))
static int64_t cal_value168, cal_left168, cal_memory168, cal_rhs168;
static unsigned cal_op168, cal_repeat168, cal_new168, cal_error168, cal_decimal168, cal_digits168,
    cal_entered168, cal_negative239;
/* Quotient and remainder without __udivdi3 on freestanding IA-32. */
static uint64_t cal_divmod239(uint64_t a, uint64_t b, uint64_t *rem)
{
    uint64_t q = 0;
    if (a <= UINT32_MAX && b <= UINT32_MAX)
    {
        uint32_t x = (uint32_t)a, y = (uint32_t)b;
        q = x / y;
        *rem = x % y;
        return q;
    }
    /* Align divisor only as far as the numerator permits. */
    uint64_t bit = 1;
    while (b <= (a >> 1)) { b <<= 1; bit <<= 1; }
    do {
        if (a >= b) { a -= b; q |= bit; }
        b >>= 1; bit >>= 1;
    } while (bit);
    *rem = a;
    return q;
}
static uint64_t cal_div168(uint64_t a, uint64_t b)
{
    uint64_t r;
    return cal_divmod239(a, b, &r);
}
static uint64_t cal_abs239(int64_t v)
{
    return v < 0 ? (uint64_t)-v : (uint64_t)v;
}
static int64_t cal_checked168(int64_t v)
{
    if (v > CAL_MAX239 || v < CAL_MIN239) { cal_error168 = 1; return 0; }
    return v;
}
static int64_t cal_signed239(uint64_t q, unsigned neg)
{
    if (q > (uint64_t)(neg ? -CAL_MIN239 : CAL_MAX239))
    { cal_error168 = 1; return 0; }
    return neg ? -(int64_t)q : (int64_t)q;
}
static int64_t cal_ratio168(int64_t a, int64_t b)
{
    if (!b) { cal_error168 = 1; return 0; }
    return cal_signed239(cal_div168(cal_abs239(a), cal_abs239(b)), (a < 0) != (b < 0));
}
/* a*b/d without overflowing the 64-bit intermediate. For d=10000 or
 * 1000000, split both operands: q*b + r*q2 + r*r2/d. */
static int64_t cal_muldiv239(int64_t a, int64_t b, uint32_t d)
{
    uint64_t x = cal_abs239(a), y = cal_abs239(b), r, r2;
    unsigned neg = (a < 0) != (b < 0);
    uint64_t limit = (uint64_t)(neg ? -CAL_MIN239 : CAL_MAX239);
    if (!x || !y) return 0;
    if (x <= UINT32_MAX && y <= UINT32_MAX)
        return cal_signed239(cal_div168(x*y,d),neg);
    uint64_t q = cal_divmod239(x,d,&r), q2 = cal_divmod239(y,d,&r2);
    if (q && y > cal_div168(limit,q)) { cal_error168 = 1; return 0; }
    uint64_t v = q*y;
    /* r*q2 <= y and r*r2 <= 10^12. */
    v += r*q2 + cal_div168(r*r2,d);
    return cal_signed239(v,neg);
}
static int64_t cal_apply168(int64_t a, int64_t b, unsigned op)
{
    switch (op)
    {
    case '+': return cal_checked168(a + b);
    case '-': return cal_checked168(a - b);
    case '*': return cal_muldiv239(a,b,CAL_SCALE168);
    case '/': return cal_ratio168(a * CAL_SCALE168,b);
    default: return b;
    }
}
static void cal_reset168(void)
{
    cal_value168 = cal_left168 = cal_rhs168 = 0;
    cal_op168 = cal_repeat168 = cal_new168 = cal_error168 = cal_decimal168 = cal_digits168 =
        cal_entered168 = cal_negative239 = 0;
}
static unsigned cal_keys168[30] = {0,   0,   0,   8,   'E', 'C', 'M', '7', '8', '9',
                                   '/', 'Q', 'R', '4', '5', '6', '*', '%', 'S', '1',
                                   '2', '3', '-', 'I', 'm', '0', 'N', '.', '+', '='};
static void cal_clear_memory168(void)
{
    cal_memory168 = 0;
}
static void cal_input168(unsigned ch)
{
    if (ch == 'C' || ch == 'c')
    {
        cal_reset168();
        return;
    }
    if (ch == 'M')
    {
        cal_clear_memory168();
        return;
    }
    if (ch == 'E')
    {
        cal_value168 = 0;
        cal_error168 = cal_decimal168 = cal_digits168 = cal_negative239 = 0;
        cal_new168 = 0;
        cal_entered168 = 1;
        return;
    }
    if (cal_error168)
        return;
    if (ch == 'R')
    {
        cal_value168 = cal_memory168;
        cal_negative239 = cal_decimal168 = cal_digits168 = 0;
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
            cal_decimal168 = cal_digits168 = cal_new168 = cal_negative239 = 0;
        }
        cal_entered168 = 1;
        if (ch == '.')
        {
            cal_decimal168 = 1;
            return;
        }
        int32_t n = (int32_t)(ch - '0'), sgn = (cal_value168 < 0 || (!cal_value168 && cal_negative239)) ? -1 : 1;
        if (cal_decimal168)
        {
            static const int32_t step[] = {1000, 100, 10, 1};
            if (cal_digits168 < 4)
                cal_value168 =
                    cal_checked168((int64_t)cal_value168 + sgn * n * step[cal_digits168++]);
        }
        else
            cal_value168 = cal_checked168((int64_t)cal_value168 * 10 + (int64_t)sgn * n * CAL_SCALE168);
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
                cal_value168 = cal_ratio168(cal_value168, p) * p;
            }
            else if (cal_decimal168)
                cal_decimal168 = 0;
            else
                cal_value168 = cal_ratio168(cal_value168, CAL_SCALE168 * 10) * CAL_SCALE168;
        }
        return;
    }
    if (ch == 'N')
    {
        cal_value168 = cal_checked168(-cal_value168);
        cal_negative239 = cal_value168 < 0 || (!cal_value168 && !cal_negative239);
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
        uint64_t n = (uint64_t)cal_value168 * CAL_SCALE168;
        uint32_t lo = 0, hi = 463409536;
        while (lo < hi)
        {
            uint32_t mid = lo + (hi - lo + 1) / 2;
            if ((uint64_t)mid * mid <= n)
                lo = mid;
            else
                hi = mid - 1;
        }
        cal_value168 = lo;
        cal_negative239 = cal_decimal168 = cal_digits168 = 0;
        cal_new168 = cal_entered168 = 1;
        return;
    }
    if (ch == 'I')
    {
        cal_value168 = cal_ratio168((int64_t)CAL_SCALE168 * CAL_SCALE168, cal_value168);
        cal_negative239 = cal_decimal168 = cal_digits168 = 0;
        cal_new168 = cal_entered168 = 1;
        return;
    }
    if (ch == '%')
    {
        cal_value168 = cal_op168 == '+' || cal_op168 == '-'
                           ? cal_muldiv239(cal_left168, cal_value168, CAL_SCALE168 * 100)
                           : cal_ratio168(cal_value168, 100);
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
    cal_decimal168 = cal_digits168 = cal_entered168 = cal_negative239 = 0;
}
static void cal_view168(panel159_wire *w)
{
    cp(w->status, 96, "Ready");
    if (cal_memory168)
        cp(w->lines[1], 48, "M");
    if (cal_error168)
    {
        cp(w->lines[0], 48, "Arithmetic error");
        return;
    }
    char *d = w->lines[0];
    uint64_t r;
    uint32_t n = (uint32_t)cal_divmod239(cal_abs239(cal_value168), CAL_SCALE168, &r);
    if (cal_value168 < 0 || (!cal_value168 && cal_negative239))
        *d++ = '-';
    dec(d, n);
    d += len(d);
    uint32_t frac = (uint32_t)r;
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
}

#endif
