#ifndef REDE_CLOCK152_H
#define REDE_CLOCK152_H
/* 0 = unavailable; 1..86400 = seconds since midnight plus one.
 * Pure helpers shared by the RTC bridge, SHELL32 and host tests. */
static inline unsigned clock_bcd152(unsigned v, unsigned mode)
{
    if (mode & 4u)
        return v;
    if ((v >> 4) > 9u || (v & 15u) > 9u)
        return 255u;
    return (v >> 4) * 10u + (v & 15u);
}
static inline unsigned clock_decode152(unsigned sec, unsigned min, unsigned hour, unsigned mode)
{
    unsigned pm = hour & 128u;
    if ((mode & 2u) && pm)
        return 0;
    sec = clock_bcd152(sec, mode);
    min = clock_bcd152(min, mode);
    hour = clock_bcd152(hour & 127u, mode);
    if (!(mode & 2u))
    {
        if (hour < 1u || hour > 12u)
            return 0;
        hour = hour % 12u + (pm ? 12u : 0u);
    }
    if (hour > 23u || min > 59u || sec > 59u)
        return 0;
    return 1u + hour * 3600u + min * 60u + sec;
}
static inline void clock_format152(unsigned value, char out[9])
{
    if (!value || value > 86400u)
    {
        for (unsigned i = 0; i < 8; i++)
            out[i] = (i == 2 || i == 5) ? ':' : '-';
        out[8] = 0;
        return;
    }
    unsigned v = value - 1u, h = v / 3600u, m = v / 60u % 60u, s = v % 60u;
    out[0] = (char)('0' + h / 10u);
    out[1] = (char)('0' + h % 10u);
    out[2] = ':';
    out[3] = (char)('0' + m / 10u);
    out[4] = (char)('0' + m % 10u);
    out[5] = ':';
    out[6] = (char)('0' + s / 10u);
    out[7] = (char)('0' + s % 10u);
    out[8] = 0;
}
#endif
