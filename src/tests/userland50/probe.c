/* Trusted freestanding test executable, private REDE INT 80h ABI. */
__declspec(dllimport) int parent(void);
static unsigned sys(unsigned n, unsigned a, unsigned b, unsigned c, unsigned d)
{
    unsigned r;
    __asm__ volatile("int $0x80"
                     : "=a"(r)
                     : "a"(n), "b"(a), "c"(b), "d"(c), "S"(d)
                     : "memory", "cc");
    return r;
}
int entry(void)
{
    static const char name[] = "EXTRA.DLL", symbol[] = "extra", path[] = "DATA    TXT";
    char text[4];
    unsigned pid = sys(0x101, 0, 0, 0, 0), m, fn;
    if (!pid || pid == 0xffffffffu || sys(0x7fffffff, 0, 0, 0, 0) != 0xffffffffu)
        return 11;
    if (sys(0x102, (unsigned)path, 0, (unsigned)text, 4) != 4 || text[0] != 'R' || text[1] != 'E' ||
        text[2] != 'D' || text[3] != 'E')
        return 12;
    if (sys(0x102, (unsigned)path, 0, 0x100000, 4) != 0xffffffffu)
        return 13;
    m = sys(0x104, (unsigned)name, 0, 0, 0);
    if (!m || m == 0xffffffffu)
        return 14;
    if (sys(0x107, (unsigned)name, 0, 0, 0) != m)
        return 15;
    fn = sys(0x106, m, (unsigned)symbol, 0, 0);
    if (!fn || fn == 0xffffffffu || ((int (*)(void))fn)() != 7)
        return 16;
    if (sys(0x105, m, 0, 0, 0) || sys(0x107, (unsigned)name, 0, 0, 0))
        return 17;
    return parent() == 42 ? 42 : 18;
}
