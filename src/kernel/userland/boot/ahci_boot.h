/* Boot-only PCI configuration mechanism 1 and supervisor MMIO mapping.
 * Does not touch SATA hard-disk ports. Polling, no interrupts or hotplug. */
#define AHCI_VA56 0x56400000u
static void pci_out32(ul16 port, ul32 v)
{
    __asm__ volatile("outl %0,%1" ::"a"(v), "Nd"(port));
}
static ul32 pci_in32(ul16 port)
{
    ul32 v;
    __asm__ volatile("inl %1,%0" : "=a"(v) : "Nd"(port));
    return v;
}
static ul32 pci_read56(ul32 dev, ul32 reg)
{
    pci_out32(0xcf8, dev | reg);
    return pci_in32(0xcfc);
}
static void pci_cmd56(ul32 dev, ul16 cmd)
{
    pci_out32(0xcf8, dev | 4);
    __asm__ volatile("outw %0,%1" ::"a"(cmd), "Nd"((ul16)0xcfc));
}
static volatile ul32 *ahci_map56(boot_env50 *e, ul32 bar)
{
    if (!bar || bar > 0xffffd000u || e->directory[AHCI_VA56 >> 22])
        return 0;
    ul32 table = e->pa(e), *pt = phys(e, table);
    if (!table)
        return 0;
    if (!pt)
    {
        e->pf(e, table);
        return 0;
    }
    zero(pt, 4096);
    for (unsigned i = 0; i < 3; i++)
        pt[i] = ((bar & ~4095u) + 4096u * i) | 0x1bu;
    e->directory[AHCI_VA56 >> 22] = table | 3;
    flush();
    return (volatile ul32 *)(AHCI_VA56 + (bar & 4095u));
}
static void ahci_unmap56(boot_env50 *e)
{
    ul32 table = e->directory[AHCI_VA56 >> 22] & ~4095u;
    if (table)
    {
        e->directory[AHCI_VA56 >> 22] = 0;
        flush();
        e->pf(e, table);
    }
}
/* A timed-out DMA engine is never allowed to reuse its page. */
static void ahci_release56(boot_env50 *e, ahci56 *d)
{
    if (d->pa && ahci_stop56(d))
    {
        e->pf(e, d->pa);
        d->pa = 0;
        d->dma = 0;
        d->port = 0;
    }
    if (!d->pa)
        ahci_unmap56(e);
}
static int ahci_boot56(boot_env50 *e, ahci56 *d)
{
    for (ul32 bus = 0; bus < 256; bus++)
        for (ul32 slot = 0; slot < 32; slot++)
            for (ul32 fn = 0; fn < 8; fn++)
            {
                ul32 dev = 0x80000000u | (bus << 16) | (slot << 11) | (fn << 8),
                     id = pci_read56(dev, 0);
                if ((id & 65535u) == 65535u)
                {
                    if (!fn)
                        break;
                    continue;
                }
                if ((pci_read56(dev, 8) >> 8) != 0x010601u)
                    continue;
                ul32 bar = pci_read56(dev, 0x24);
                if ((bar & 7) || !(bar & ~15u))
                    continue;
                ul16 old = (ul16)pci_read56(dev, 4);
                volatile ul32 *h = ahci_map56(e, bar & ~15u);
                if (!h)
                    continue;
                pci_cmd56(dev, old | 6u);
                /* BIOS/OS handoff when advertised. */
                if (h[9] & 1u)
                {
                    h[10] |= 2u;
                    unsigned i;
                    for (i = 0; i < 2000000u; i++)
                        if (!(h[10] & 17u))
                            break;
                    if (i == 2000000u)
                        goto next;
                }
                h[1] |= 0x80000000u;
                if (!(h[1] & 0x80000000u))
                    goto next;
                ul32 pi = h[3];
                for (unsigned port = 0; port < 32; port++)
                    if (pi & (1u << port))
                    {
                        volatile ul32 *p = h + 64 + port * 32;
                        if (p[9] != 0xeb140101u || (p[10] & 0xf0f) != 0x103 || p[14] || p[13])
                            continue;
                        ul32 pa = e->pa(e);
                        ul8 *m = phys(e, pa);
                        if (!pa)
                            goto next;
                        if (!m)
                        {
                            e->pf(e, pa);
                            goto next;
                        }
                        *d = (ahci56){p, m, pa, 0, 0};
                        if (ahci_probe56(d))
                            return 1;
                        if (!ahci_stop56(d))
                            return 0;
                        e->pf(e, pa);
                        *d = (ahci56){0};
                    }
            next:
                pci_cmd56(dev, old);
                ahci_unmap56(e);
            }
    return 0;
}
