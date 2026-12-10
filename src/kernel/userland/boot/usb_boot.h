/* Exclusive optional USB controller ownership. MMIO pages are supervisor,
 * uncacheable, and installed before creating user address spaces. The MMIO
 * page table remains allocated across detach/re-attach; user directories can
 * share its supervisor PDE. DMA pages are released only after halt. */
#define USB_VA69 0x56800000u
static boot_env50 *usb_env69;
static usb_ehci69 usb_ehci;
static int usb_backend69, usb_poison69;
static ul32 usb_pci69, usb_table69;
static ul16 usb_pci_old69;
static void usb_pci_write69(ul32 dev, ul32 reg, ul32 value)
{
    pci_out32(0xcf8, dev | reg);
    pci_out32(0xcfc, value);
}
static volatile ul32 *usb_map69(ul32 bar, unsigned size)
{
    boot_env50 *e = usb_env69;
    unsigned n = (size + (bar & 4095u) + 4095u) / 4096u;
    if (!bar || !n || n > 32 || bar > 0xffffffffu - size)
        return 0;
    if (!usb_table69)
    {
        if (e->directory[USB_VA69 >> 22])
            return 0;
        usb_table69 = e->pa(e);
        if (!usb_table69)
            return 0;
        ul32 *pt = phys(e, usb_table69);
        if (!pt)
        {
            e->pf(e, usb_table69);
            usb_table69 = 0;
            return 0;
        }
        zero(pt, 4096);
        e->directory[USB_VA69 >> 22] = usb_table69 | 3;
    }
    ul32 *pt = phys(e, usb_table69);
    zero(pt, 4096);
    for (unsigned i = 0; i < n; i++)
        pt[i] = ((bar & ~4095u) + i * 4096u) | 0x1bu;
    flush();
    return (volatile ul32 *)(USB_VA69 + (bar & 4095u));
}
static void usb_unmap69(void)
{
    if (usb_table69)
    {
        zero(phys(usb_env69, usb_table69), 4096);
        flush();
    }
}
static void usb_table_stop69(void)
{
    if (usb_table69 && !usb_poison69)
    {
        usb_env69->directory[USB_VA69 >> 22] = 0;
        flush();
        usb_env69->pf(usb_env69, usb_table69);
        usb_table69 = 0;
    }
}
static int ehci_handoff69(ul32 dev, ul32 hcc)
{
    unsigned off = (hcc >> 8) & 255u;
    for (unsigned i = 0; off && i < 32; i++)
    {
        if (off < 0x40 || off > 0xf8 || (off & 3))
            return 0;
        ul32 c = pci_read56(dev, off);
        if ((c & 255u) == 1)
        {
            usb_pci_write69(dev, off, c | 0x01000000u);
            unsigned j;
            for (j = 0; j < 8000000u; j++)
                if (!(pci_read56(dev, off) & 0x00010000u))
                    break;
            if (j == 8000000u)
                return 0;
            usb_pci_write69(dev, off + 4, 0xe0000000u);
            return 1;
        }
        off = (c >> 8) & 255u;
    }
    return !off;
}
static int usb_ehci_stop69(void)
{
    if (usb_ehci.pa)
    {
        if (!ehci_stop69(&usb_ehci))
        {
            usb_poison69 = 1;
            return 0;
        }
        usb_env69->pf(usb_env69, usb_ehci.pa);
        usb_ehci = (usb_ehci69){0};
    }
    if (usb_pci69)
    {
        pci_cmd56(usb_pci69, usb_pci_old69);
        usb_pci69 = 0;
    }
    usb_unmap69();
    return 1;
}
static usb_storage65 *usb_ehci_start69(void)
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
                if ((pci_read56(dev, 8) >> 8) != 0x0c0320u)
                    continue;
                ul32 bar = pci_read56(dev, 0x10);
                if ((bar & 1) || ((bar & 6) != 0 && (bar & 6) != 4) ||
                    ((bar & 6) == 4 && pci_read56(dev, 0x14)))
                    continue;
                volatile ul32 *h = usb_map69(bar & ~15u, 4096);
                if (!h)
                    continue;
                usb_pci69 = dev;
                usb_pci_old69 = (ul16)pci_read56(dev, 4);
                pci_cmd56(dev, usb_pci_old69 | 2u);
                unsigned len = h[0] & 255u, ports = h[1] & 15u;
                if (len < 0x10 || (len & 3) || !ports || !ehci_handoff69(dev, h[2]))
                {
                    usb_ehci_stop69();
                    continue;
                }
                ul32 pa = usb_env69->pa(usb_env69);
                void *m = phys(usb_env69, pa);
                if (!pa || !m)
                {
                    if (pa)
                        usb_env69->pf(usb_env69, pa);
                    usb_ehci_stop69();
                    return 0;
                }
                pci_cmd56(dev, usb_pci_old69 | 6u);
                if (ehci_init69(&usb_ehci, h + len / 4, ports, m, pa))
                {
                    usb_backend69 = 2;
                    message("USB69 EHCI STORAGE READY\n");
                    return &usb_ehci.bulk.storage;
                }
                if (!usb_ehci_stop69())
                    return 0;
            }
    return 0;
}
static usb_xhci69 usb_xhci;
static int xhci_handoff69(volatile ul32 *h, unsigned bytes)
{
    unsigned off = h[4] >> 16;
    for (unsigned i = 0; off && i < 64; i++)
    {
        if (off >= bytes / 4 - 1)
            return 0;
        ul32 c = h[off];
        if ((c & 255u) == 1)
        {
            h[off] = c | 0x01000000u;
            unsigned j;
            for (j = 0; j < 8000000u; j++)
                if (!(h[off] & 0x10000u))
                    break;
            if (j == 8000000u)
                return 0;
            h[off + 1] = 0xe0110000u;
        }
        unsigned next = (c >> 8) & 255u;
        if (!next)
            return 1;
        off += next;
    }
    return !off;
}
static int usb_xhci_stop69(void)
{
    if (usb_xhci.op && !xhci_stop69(&usb_xhci))
    {
        usb_poison69 = 1;
        return 0;
    }
    usb_xhci = (usb_xhci69){0};
    if (usb_pci69)
    {
        pci_cmd56(usb_pci69, usb_pci_old69);
        usb_pci69 = 0;
    }
    usb_unmap69();
    return 1;
}
static usb_storage65 *usb_xhci_start69(void)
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
                if ((pci_read56(dev, 8) >> 8) != 0x0c0330u)
                    continue;
                ul32 bar = pci_read56(dev, 0x10);
                if ((bar & 1) || ((bar & 6) != 0 && (bar & 6) != 4) ||
                    ((bar & 6) == 4 && pci_read56(dev, 0x14)))
                    continue;
                /* Determine the BAR aperture before mapping: no probing with memory decode
   * or bus master enabled. Restore the original BAR before re-enabling it. */
                usb_pci69 = dev;
                usb_pci_old69 = (ul16)pci_read56(dev, 4);
                pci_cmd56(dev, usb_pci_old69 & ~6u);
                usb_pci_write69(dev, 0x10, 0xffffffffu);
                ul32 mask = pci_read56(dev, 0x10) & ~15u;
                usb_pci_write69(dev, 0x10, bar);
                ul32 bytes = 0u - mask;
                if (bytes > 65536u)
                    bytes = 65536u;
                if (!mask || bytes < 4096u)
                {
                    usb_xhci_stop69();
                    continue;
                }
                volatile ul32 *h = usb_map69(bar & ~15u, bytes);
                if (!h)
                {
                    usb_xhci_stop69();
                    continue;
                }
                pci_cmd56(dev, (usb_pci_old69 & ~4u) | 2u);
                if (!xhci_handoff69(h, bytes))
                {
                    usb_xhci_stop69();
                    continue;
                }
                xhci_mem69 mem = {usb_env69, usb_env69->pa, usb_env69->pf, phys};
                pci_cmd56(dev, usb_pci_old69 | 6u);
                if (xhci_init69(&usb_xhci, h, bytes, &mem))
                {
                    usb_backend69 = 3;
                    message("USB69 XHCI STORAGE READY\n");
                    return &usb_xhci.bulk.storage;
                }
                if (!usb_xhci_stop69())
                    return 0;
            }
    return 0;
}
