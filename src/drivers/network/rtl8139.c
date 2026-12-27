#include "rtl8139.h"
_Static_assert(RTL_TX_OFFSET + 4u * 2048u <= RTL105_DMA_BYTES, "RTL8139 DMA layout");
#include "../../include/bootinfo.h"
/* PCI I/O BAR, QEMU-compatible RTL8139, polled single-owner driver.
 * DMA is physical, not a virtual heap address. No IRQ is unmasked. */
static u8 in8(u16 p)
{
    u8 v;
    __asm__ volatile("inb %1,%0" : "=a"(v) : "dN"(p) : "memory");
    return v;
}
static u16 in16(u16 p)
{
    u16 v;
    __asm__ volatile("inw %1,%0" : "=a"(v) : "dN"(p) : "memory");
    return v;
}
static u32 in32(u16 p)
{
    u32 v;
    __asm__ volatile("inl %1,%0" : "=a"(v) : "dN"(p) : "memory");
    return v;
}
static void out8(u16 p, u8 v)
{
    __asm__ volatile("outb %0,%1" ::"a"(v), "dN"(p) : "memory");
}
static void out16(u16 p, u16 v)
{
    __asm__ volatile("outw %0,%1" ::"a"(v), "dN"(p) : "memory");
}
static void out32(u16 p, u32 v)
{
    __asm__ volatile("outl %0,%1" ::"a"(v), "dN"(p) : "memory");
}
static u32 lock(void)
{
    u32 flags;
    __asm__ volatile("pushfl; popl %0; cli" : "=r"(flags)::"memory", "cc");
    return flags;
}
static void unlock(u32 flags)
{
    __asm__ volatile("pushl %0; popfl" ::"r"(flags) : "memory", "cc");
}
static u32 pci_read(u32 addr)
{
    u32 flags = lock(), prev = in32(0xcf8);
    out32(0xcf8, 0x80000000u | addr);
    u32 v = in32(0xcfc);
    out32(0xcf8, prev);
    unlock(flags);
    return v;
}
static void pci_command(u32 addr, u16 cmd)
{
    u32 flags = lock(), prev = in32(0xcf8);
    out32(0xcf8, 0x80000000u | addr | 4);
    out16(0xcfc, cmd);
    out32(0xcf8, prev);
    unlock(flags);
}
/* Check the same E820 map consumed by PMM. Fixed DMA region is inside
 * the first 2 MiB already reserved by PMM, but must be usable RAM. */
static int dma_ok(const u32 *b)
{
    if (!rede_bootinfo_header_valid(b) || !b[2] || b[2] > 128 || b[3] != 0x5000)
        return 0;
    const u32 *m = (const u32 *)(uintptr_t)b[3];
    int covered = 0;
    for (u32 i = 0; i < b[2]; i++, m += 6)
    {
        if (!(m[5] & 1) || m[1] || (!m[2] && !m[3]))
            continue;
        u32 start = m[0], end = start + m[2];
        if (end < start || m[3])
            end = 0xffffffffu;
        if (start >= RTL_DMA_END || end <= RTL_DMA_BASE)
            continue;
        if (m[4] != 1)
            return 0;
        if (start <= RTL_DMA_BASE && end >= RTL_DMA_END)
            covered = 1;
    }
    if (b[4] == 1)
    {
        u32 end = b[5] + b[6] * b[8];
        if (end < b[5] || (b[5] < RTL_DMA_END && end > RTL_DMA_BASE))
            return 0;
    }
    return covered;
}
static int reset(rtl8139 *d)
{
    u16 p = d->io;
    out16(p + 0x3c, 0);
    out8(p + 0x37, 0x10);
    for (u32 i = 0; i < 1000000; i++)
        if (!(in8(p + 0x37) & 0x10))
            return 0;
    return -1;
}
static void configure(rtl8139 *d)
{
    u16 p = d->io;
    volatile u8 *ram = (volatile u8 *)(uintptr_t)d->dma;
    for (u32 i = 0; i < RTL_DMA_END - RTL_DMA_BASE; i++)
        ram[i] = 0;
    d->rx_offset = d->tx_next = 0;
    out32(p + 0x30, d->dma);
    for (u32 i = 0; i < 4; i++)
        out32(p + 0x20 + i * 4, d->dma + RTL_TX_OFFSET + i * 2048);
    out16(p + 0x3e, 0xffff);
    out16(p + 0x38, 0xfff0);
    out8(p + 0x37, 0x0c);
    /* 32 KiB ring with linear spill, broadcast and own unicast. */
    out32(p + 0x44, 0x0000e78a | (2u << 11));
    out32(p + 0x40, 0x03000600);
    out16(p + 0x3c, 0);
}
int rtl8139_next105(u32 after, u32 *a, u32 *b)
{
    return rtl8139_find_next105(pci_read, after, a, b);
}
int rtl8139_init_at105(rtl8139 *d, u32 a, u32 b, u32 dma)
{
    d->io = 0;
    d->errors = 0;
    d->pci = a;
    d->bar = b;
    d->dma = dma;
    if ((dma & 4095u) || dma < RTL_DMA_BASE || dma > 0x10000000u - RTL105_DMA_BYTES)
        return -2;
    if ((b & 3u) != 1u || b < 0x101u || b > 0xff01u || pci_read(a) != 0x813910ecu ||
        pci_read(a + 0x10) != b)
        return -4;
    d->io = (u16)(b & 0xfffcu);
    u16 old = (u16)pci_read(a + 4);
    pci_command(a, (u16)(old | 5u));
    out8(d->io + 0x52, 0);
    if (reset(d))
    {
        pci_command(a, old);
        d->io = 0;
        return -3;
    }
    u8 any = 0;
    for (u32 i = 0; i < 6; i++)
    {
        d->mac[i] = in8(d->io + i);
        any |= d->mac[i];
    }
    if (!any || (d->mac[0] & 1))
    {
        pci_command(a, old);
        d->io = 0;
        return -3;
    }
    configure(d);
    return 0;
}
int rtl8139_init(rtl8139 *d, const u32 *bootinfo)
{
    d->io = 0;
    d->errors = 0;
    int found = rtl8139_find_pci92(pci_read, &d->pci, &d->bar);
    if (found)
        return found;
    if (!dma_ok(bootinfo))
        return -2;
    return rtl8139_init_at105(d, d->pci, d->bar, RTL_DMA_BASE);
}
int rtl8139_send(rtl8139 *d, const u8 *f, u32 n)
{
    if (!d->io || !f || n < 60 || n > NET_FRAME)
        return -1;
    for (u32 i = 0; i < 4; i++)
    {
        u32 slot = (d->tx_next + i) & 3;
        u16 p = d->io + 0x10 + slot * 4;
        u32 status = in32(p);
        if (!(status & 0x2000))
            continue;
        if (status & 0x40000000u)
        { /* Clear abort; recover via RX/TX reset if the device remains stuck. */
            out32(d->io + 0x40, in32(d->io + 0x40) | 1u);
            d->errors++;
        }
        volatile u8 *dst = (volatile u8 *)(uintptr_t)(d->dma + RTL_TX_OFFSET + slot * 2048);
        for (u32 k = 0; k < n; k++)
            dst[k] = f[k];
        __asm__ volatile("" ::: "memory");
        out32(p, n | (8u << 16));
        d->tx_next = (slot + 1) & 3;
        return 0;
    }
    return -1;
}
int rtl8139_recv(rtl8139 *d, u8 *f, u32 cap, u32 *n)
{
    if (!d->io || !n || !f)
        return -2;
    *n = 0;
    u16 p = d->io;
    u16 isr = in16(p + 0x3e);
    if (isr == 0xffff)
        return -2;
    if (isr & 0x50)
    { /* RX overflow/FIFO overflow: reinitialize boundedly. */
        d->errors++;
        if (reset(d))
            return -2;
        configure(d);
        return -1;
    }
    if (in8(p + 0x37) & 1)
    {
        if (isr)
            out16(p + 0x3e, isr);
        return 0;
    }
    volatile u8 *r = (volatile u8 *)(uintptr_t)(d->dma + d->rx_offset);
    u16 status = (u16)(r[0] | ((u16)r[1] << 8)), len = (u16)(r[2] | ((u16)r[3] << 8));
    if (len == 0xfff0)
        return 0; /* Length includes the 4-byte Ethernet FCS. */
    if (len < 64 || len > 1518)
    {
        d->errors++;
        if (reset(d))
            return -2;
        configure(d);
        return -1;
    }
    u32 bytes = len - 4;
    int valid = (status & 1) && !(status & 0x3e) && bytes <= cap;
    if (valid)
    {
        for (u32 i = 0; i < bytes; i++)
            f[i] = r[4 + i];
        *n = bytes;
    }
    d->rx_offset = (d->rx_offset + 4 + len + 3) & ~3u;
    d->rx_offset %= RTL_RX_BYTES;
    out16(p + 0x38, (u16)(d->rx_offset - 16));
    if (isr)
        out16(p + 0x3e, isr);
    if (!valid)
        d->errors++;
    return valid ? 1 : -1;
}
