#include "util181.h"
#ifndef AMIGA_UTIL_ROLE
#define AMIGA_UTIL_ROLE 0
#endif
#define LIMIT 999999999
#define SCALE 1000
static void copy181(char *d, const char *s)
{
    unsigned i = 0;
    while (i < 23 && s[i])
    {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
/* Unsigned long division with constant shifts, no compiler runtime helpers. */
static uint64_t divide181(uint64_t a, unsigned b)
{
    uint64_t q = 0, r = 0;
    for (int i = 0; i < 64; i++)
    {
        r = (r << 1) | (a >> 63);
        a <<= 1;
        q <<= 1;
        if (r >= b)
        {
            r -= b;
            q |= 1;
        }
    }
    return q;
}
static int arithmetic181(amiga_util181 *u)
{
    int64_t v = 0;
    int a = u->accum, b = u->value;
    switch (u->op)
    {
    case '+':
        v = (int64_t)a + b;
        break;
    case '-':
        v = (int64_t)a - b;
        break;
    case '*':
    {
        uint64_t n = (uint64_t)(a < 0 ? -a : a) * (unsigned)(b < 0 ? -b : b);
        v = (int64_t)divide181(n, SCALE);
        if ((a < 0) != (b < 0))
            v = -v;
        break;
    }
    case '/':
        if (!b)
            return 0;
        v = (int64_t)divide181((uint64_t)(a < 0 ? -a : a) * SCALE, (unsigned)(b < 0 ? -b : b));
        if ((a < 0) != (b < 0))
            v = -v;
        break;
    default:
        return 1;
    }
    if (v > LIMIT || v < -LIMIT)
        return 0;
    u->value = (int)v;
    return 1;
}
static void display181(amiga_util181 *u)
{
    if (u->error)
    {
        copy181(u->display, "Error");
        return;
    }
    unsigned v = (unsigned)(u->value < 0 ? -u->value : u->value), whole = v / SCALE,
             frac = v % SCALE;
    char tmp[12];
    unsigned n = 0, p = 0;
    if (u->value < 0)
        u->display[p++] = '-';
    do
    {
        tmp[n++] = (char)('0' + whole % 10);
        whole /= 10;
    } while (whole);
    while (n)
        u->display[p++] = tmp[--n];
    int digits = u->fresh ? 3 : u->decimals > 0 ? u->decimals - 1 : 0;
    if (u->fresh)
    {
        while (digits && frac % 10 == 0)
        {
            frac /= 10;
            digits--;
        }
    }
    else if (digits < 3)
    {
        for (int i = digits; i < 3; i++)
            frac /= 10;
    }
    if (digits || (!u->fresh && u->decimals))
    {
        u->display[p++] = '.';
        unsigned pow = digits == 3 ? 100 : digits == 2 ? 10 : 1;
        for (int i = 0; i < digits; i++)
        {
            u->display[p++] = (char)('0' + frac / pow % 10);
            pow /= 10;
        }
    }
    u->display[p] = 0;
}
static __attribute__((unused)) void calc181(amiga_util181 *u)
{
    int k = u->key;
    if (u->value > LIMIT || u->value < -LIMIT || u->accum > LIMIT || u->accum < -LIMIT ||
        u->decimals < 0 || u->decimals > 4)
    {
        u->error = 1;
        display181(u);
        return;
    }
    if (k == A181_KEY_RESET)
    {
        u->value = u->accum = u->op = u->fresh = u->decimals = u->error = 0;
    }
    else if (k == A181_KEY_CLEAR)
    {
        u->value = u->error = u->fresh = u->decimals = 0;
    }
    else if (!u->error)
    {
        if (k >= '0' && k <= '9')
        {
            if (u->fresh)
            {
                u->value = 0;
                u->fresh = u->decimals = 0;
            }
            int sign = u->value < 0 ? -1 : 1, d = k - '0';
            if (u->decimals)
            {
                if (u->decimals < 4)
                {
                    int f = u->decimals == 1 ? 100 : u->decimals == 2 ? 10 : 1;
                    u->value += sign * d * f;
                    u->decimals++;
                }
            }
            else if (u->value > LIMIT / 10 || u->value < -LIMIT / 10 ||
                     ((int64_t)u->value * 10 + sign * d * SCALE) > LIMIT ||
                     ((int64_t)u->value * 10 + sign * d * SCALE) < -LIMIT)
                u->error = 1;
            else
                u->value = u->value * 10 + sign * d * SCALE;
        }
        else if (k == '.')
        {
            if (u->fresh)
            {
                u->value = 0;
                u->fresh = u->decimals = 0;
            }
            if (!u->decimals)
                u->decimals = 1;
        }
        else if (k == A181_KEY_SIGN)
            u->value = -u->value;
        else if (k == A181_KEY_BACK)
        {
            if (!u->fresh)
            {
                if (u->decimals > 1)
                {
                    int f = u->decimals == 4 ? 10 : u->decimals == 3 ? 100 : 1000;
                    u->value = u->value / f * f;
                    u->decimals--;
                }
                else if (u->decimals)
                    u->decimals = 0;
                else
                    u->value = u->value / 10000 * 1000;
            }
        }
        else if (k == '+' || k == '-' || k == '*' || k == '/' || k == '=')
        {
            if (u->op && !u->fresh && !arithmetic181(u))
                u->error = 1;
            u->accum = u->value;
            u->op = k == '=' ? 0 : k;
            u->fresh = 1;
            u->decimals = 0;
        }
    }
    display181(u);
}
static __attribute__((unused)) void clock181(amiga_util181 *u)
{
    if (!u->rtc || u->rtc > 86400)
    {
        u->valid = 0;
        return;
    }
    unsigned t = u->rtc - 1, h = t / 3600, m = t / 60 % 60, s = t % 60;
    unsigned a = (h % 12) * 5 + m / 12;
    u->hx = amiga_sin181(a) * 52 / 1000;
    u->hy = -amiga_sin181(a + 15) * 52 / 1000;
    u->mx = amiga_sin181(m) * 76 / 1000;
    u->my = -amiga_sin181(m + 15) * 76 / 1000;
    u->sx = amiga_sin181(s) * 82 / 1000;
    u->sy = -amiga_sin181(s + 15) * 82 / 1000;
    u->pm = h >= 12;
    u->valid = 1;
}
int amiga_utility_entry(amiga_util181 *u)
{
    if (!u)
        return 1;
#if AMIGA_UTIL_ROLE==1
    clock181(u);
#elif AMIGA_UTIL_ROLE==2
    calc181(u);
#else
    if (u->key == -1)
        clock181(u);
    else
        calc181(u);
#endif
    return 0;
}
