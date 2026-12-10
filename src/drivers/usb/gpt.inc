/* Conservative GPT reader: primary header and full entry-array CRC, 512-byte
 * sectors, 32-bit LBA transport. Mount only one Microsoft Basic Data volume.
 * GPT mounts are read-only until backup-header validation is implemented. */
static uint32_t gpt_crc70(uint32_t c, const uint8_t *p, unsigned n)
{
    while (n--)
    {
        c ^= *p++;
        for (unsigned i = 0; i < 8; i++)
            c = (c >> 1) ^ ((0u - (c & 1u)) & 0xedb88320u);
    }
    return c;
}
static int gpt70(usb_volume67 *v)
{
    uint8_t b[512];
    static const uint8_t sig[8] = {'E', 'F', 'I', ' ', 'P', 'A', 'R', 'T'};
    static const uint8_t basic[16] = {0xa2, 0xa0, 0xd0, 0xeb, 0xe5, 0xb9, 0x33, 0x44,
                                      0x87, 0xc0, 0x68, 0xb6, 0xb7, 0x26, 0x99, 0xc7};
    if (rd(v, 1, b))
        return -1;
    for (unsigned i = 0; i < 8; i++)
        if (b[i] != sig[i])
            return -1;
    uint32_t size = le32(b + 12), crc = le32(b + 16);
    if (size < 92 || size > 512 || le32(b + 8) != 0x10000 || le32(b + 20) || le32(b + 24) != 1 ||
        le32(b + 28) || le32(b + 36) || le32(b + 44) || le32(b + 52) || le32(b + 76))
        return -1;
    for (unsigned i = 16; i < 20; i++)
        b[i] = 0;
    if ((~gpt_crc70(~0u, b, size)) != crc)
        return -1;
    uint32_t backup = le32(b + 32), first = le32(b + 40), last = le32(b + 48), table = le32(b + 72),
             n = le32(b + 80), es = le32(b + 84), want = le32(b + 88);
    if (backup != v->count - 1 || first > last || last >= backup || table < 2 || table >= first ||
        !n || n > 4096 || es != 128)
        return -1;
    uint32_t sectors = (n + 3) / 4;
    if (sectors > first - table)
        return -1;
    uint32_t c = ~0u, start = 0, count = 0;
    for (uint32_t s = 0; s < sectors; s++)
    {
        if (rd(v, table + s, b))
            return -1;
        unsigned entries = n - s * 4;
        if (entries > 4)
            entries = 4;
        c = gpt_crc70(c, b, entries * 128);
        for (unsigned j = 0; j < entries; j++)
        {
            const uint8_t *p = b + j * 128;
            unsigned k = 0;
            while (k < 16 && p[k] == basic[k])
                k++;
            if (k != 16)
                continue;
            uint32_t a = le32(p + 32), z = le32(p + 40);
            if (start || le32(p + 36) || le32(p + 44) || a < first || z > last || a > z)
                return -1;
            start = a;
            count = z - a + 1;
        }
    }
    if (~c != want || !start)
        return -1;
    v->start = start;
    v->count = count;
    return 0;
}
