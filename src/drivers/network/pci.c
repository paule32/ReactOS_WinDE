#include "rtl8139.h"
/* Scan every PCI bus, slot and advertised multifunction function. Do not
 * write BARs or touch I/O space while discovering devices. Prefer a usable
 * I/O BAR; preserve the first rejected candidate for diagnostics. */
int rtl8139_find_next105(u32 (*read)(u32), u32 after, u32 *address, u32 *bar)
{
    if (!read || !address || !bar)
        return -1;
    *address = 0xffffffffu;
    *bar = 0;
    for (u32 bus = 0; bus < 256; bus++)
        for (u32 slot = 0; slot < 32; slot++)
        {
            u32 base = (bus << 16) | (slot << 11), id = read(base);
            if ((id & 0xffffu) == 0xffffu)
                continue;
            u32 nf = (read(base + 12) & 0x800000u) ? 8 : 1;
            for (u32 fn = 0; fn < nf; fn++)
            {
                u32 a = base | (fn << 8);
                if (after != 0xffffffffu && a <= after)
                    continue;
                if ((fn ? read(a) : id) != 0x813910ecu)
                    continue;
                u32 b = read(a + 0x10);
                if (*address == 0xffffffffu)
                {
                    *address = a;
                    *bar = b;
                }
                if ((b & 3u) == 1u && b >= 0x101u && b <= 0xff01u)
                {
                    *address = a;
                    *bar = b;
                    return 0;
                }
            }
        }
    return *address == 0xffffffffu ? -1 : -4;
}

int rtl8139_find_pci92(u32 (*read)(u32), u32 *address, u32 *bar)
{
    return rtl8139_find_next105(read, 0xffffffffu, address, bar);
}
