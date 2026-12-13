#include "hid_keyboard.h"
#ifdef REDE_USB_STORAGE66
#include "bulk.h"
static usb_bulk66 mass66;
static int storage_mode66, storage_poison69;
#endif
#include "../../include/bootinfo.h"
/* Shared UHCI Boot-HID for all current boot targets. The legacy 40-byte
 * bootinfo and exclusive experimental storage path retain their old mode.
 * UHCI DMA storage is identity-mapped
 * and reserved by PMM; never use virtual heap addresses for DMA. */
#define DMA_BASE 0x190000u
#define DMA_END  0x194000u
#ifdef REDE_USB_MOCK
extern void *usb_mock_phys(u32);
#define PHYS(a) usb_mock_phys(a)
#else
#define PHYS(a) ((void*)(uintptr_t)(a))
#endif
#define FRAME ((volatile u32*)PHYS(DMA_BASE))
#define QH ((volatile u32*)PHYS(DMA_BASE+0x1000))
#define TD_BASE (DMA_BASE+0x1100)
#define SETUP (DMA_BASE+0x1800)
#define DATA (DMA_BASE+0x1900)
#define KEY_TD (DMA_BASE+0x1b00)
#define KEY_DATA (DMA_BASE+0x1c00)
#define TERM 1u
#define ACTIVE (1u<<23)
#define ERRORS 0x00760000u
#define PID_IN 0x69u
#define PID_OUT 0xe1u
#define PID_SETUP 0x2du
#define MAX_TDS 64u
static u16 io, port;
static u8 low_speed, packet, address, toggle, armed, want_mouse, mouse_buttons;
static u32 deadline;
static hid_interface iface;
static hid_keyboard keys;
#ifdef REDE_USB_MOCK
extern u16 usb_mock_in16(u16);
extern u32 usb_mock_in32(u16);
extern void usb_mock_out8(u16, u8);
extern void usb_mock_out16(u16, u16);
extern void usb_mock_out32(u16, u32);
#define in16 usb_mock_in16
#define in32 usb_mock_in32
#define out8 usb_mock_out8
#define out16 usb_mock_out16
#define out32 usb_mock_out32
static u32 lock(void)
{
    return 0;
}
static void unlock(u32 f)
{
    (void)f;
}
#else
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
    u32 f;
    __asm__ volatile("pushfl; popl %0; cli" : "=r"(f)::"memory", "cc");
    return f;
}
static void unlock(u32 f)
{
    __asm__ volatile("pushl %0; popfl" ::"r"(f) : "memory", "cc");
}
#endif
static u32 pci_read(u32 a)
{
    u32 f = lock(), p = in32(0xcf8);
    out32(0xcf8, 0x80000000u | a);
    u32 v = in32(0xcfc);
    out32(0xcf8, p);
    unlock(f);
    return v;
}
static void pci_write16(u32 a, u16 v)
{
    u32 f = lock(), p = in32(0xcf8);
    out32(0xcf8, 0x80000000u | (a & ~3u));
    out16(0xcfc + (a & 2), v);
    out32(0xcf8, p);
    unlock(f);
}
static void usb_log(const char *s)
{
    while (*s)
        out8(0xe9, (u8)*s++);
}
static int dma_ok(void)
{
    const u32 *b = (const u32 *)PHYS(0x4000);
    if (!rede_bootinfo_header_valid(b) || !b[2] || b[2] > 128 || b[3] != 0x5000)
        return 0;
    const u32 *m = (const u32 *)PHYS(b[3]);
    int covered = 0;
    for (u32 i = 0; i < b[2]; i++, m += 6)
    {
        if (!(m[5] & 1) || m[1] || (!m[2] && !m[3]))
            continue;
        u32 a = m[0], z = a + m[2];
        if (z < a || m[3])
            z = 0xffffffffu;
        if (a >= DMA_END || z <= DMA_BASE)
            continue;
        if (m[4] != 1)
            return 0;
        if (a <= DMA_BASE && z >= DMA_END)
            covered = 1;
    }
    if (b[4] == 1)
    {
        u32 z = b[5] + b[6] * b[8];
        if (z < b[5] || (b[5] < DMA_END && z > DMA_BASE))
            return 0;
    }
    return covered;
}
static int delay(u32 ms)
{
    u16 last = in16(io + 6) & 2047;
    u32 done = 0;
    for (u32 i = 0; i < 4000000u; i++)
    {
        u16 f = in16(io + 6) & 2047;
        done += (f - last) & 2047;
        last = f;
        if (done >= ms)
            return 0;
    }
    return -1;
}
static volatile u32 *td(u32 a)
{
    return (volatile u32 *)PHYS(a);
}
static void make_td(u32 a, u32 link, u32 pid, u32 ep, u32 dt, u32 len, u32 buffer)
{
    volatile u32 *t = td(a);
    t[0] = link;
    t[1] = ACTIVE | (3u << 27) | (low_speed ? 1u << 26 : 0) | 0x7ffu;
    t[2] = pid | ((u32)address << 8) | (ep << 15) | (dt << 19) | ((len ? len - 1 : 0x7ffu) << 21);
    t[3] = buffer;
}
static void stop(void)
{
    if (io)
    {
        out16(io + 4, 0);
        out16(io, 0);
#ifdef REDE_USB_STORAGE66
        if (storage_mode66)
        {
            unsigned i;
            for (i = 0; i < 100000u; i++)
                if (in16(io + 2) & 0x20)
                    break;
            if (i == 100000u)
            {
                storage_poison69 = 1;
                io = 0;
                armed = 0;
                return;
            }
        }
#endif
        QH[1] = TERM;
        io = 0;
    }
    armed = 0;
}
static int detach_qh(void)
{
    QH[1] = TERM;
    __asm__ volatile("" ::: "memory");
    if (delay(2))
    {
        stop();
        return -1;
    }
    return 0;
}
/* SETUP, zero or more data transactions, opposite-direction status. The
 * caller requests exact descriptor lengths, not a short-packet stream. */
static int control(u8 request_type, u8 request, u16 value, u16 index, u16 len)
{
    if (!io || len > 256 || !packet || (len && !(request_type & 128)))
        return -1;
    volatile u8 *s = (volatile u8 *)PHYS(SETUP);
    s[0] = request_type;
    s[1] = request;
    s[2] = (u8)value;
    s[3] = value >> 8;
    s[4] = (u8)index;
    s[5] = index >> 8;
    s[6] = (u8)len;
    s[7] = len >> 8;
    u32 count = 1 + (len + packet - 1) / packet + 1;
    if (count > MAX_TDS)
        return -1;
    make_td(TD_BASE, (TD_BASE + 16) | 4, PID_SETUP, 0, 0, 8, SETUP);
    u32 pos = 0, dt = 1;
    for (u32 i = 1; i < count - 1; i++)
    {
        u32 n = len - pos;
        if (n > packet)
            n = packet;
        make_td(TD_BASE + i * 16, (TD_BASE + (i + 1) * 16) | 4, PID_IN, 0, dt, n, DATA + pos);
        pos += n;
        dt ^= 1;
    }
    make_td(TD_BASE + (count - 1) * 16, TERM, (request_type & 128) ? PID_OUT : PID_IN, 0, 1, 0, 0);
    __asm__ volatile("" ::: "memory");
    QH[1] = TD_BASE;
    u16 start = in16(io + 6) & 2047;
    int ok = 0;
    for (u32 i = 0; i < 4000000u; i++)
    {
        int bad = 0;
        for (u32 j = 0; j < count; j++)
        {
            u32 st = td(TD_BASE + j * 16)[1];
            if (!(st & ACTIVE) && (st & ERRORS))
            {
                bad = 1;
                break;
            }
        }
        if (bad)
            break;
        if (!(td(TD_BASE + (count - 1) * 16)[1] & ACTIVE))
        {
            ok = 1;
            break;
        }
        if (((in16(io + 6) - start) & 2047) >= 500)
            break;
    }
    if (detach_qh())
        return -1;
    if (!ok)
        return -1;
    for (u32 j = 0; j < count; j++)
    {
        volatile u32 *t = td(TD_BASE + j * 16);
        u32 actual = ((t[1] & 0x7ff) + 1) & 0x7ff, expected = ((t[2] >> 21) + 1) & 0x7ff;
        if (t[1] & (ACTIVE | ERRORS) || actual != expected)
            return -1;
    }
    return 0;
}

#include "hid_multi191.inc"
static int enumerate(u16 p)
{
    port = p;
    out16(p, 0x200);
    if (delay(50))
        return -1;
    out16(p, 0);
    if (delay(10))
        return -1;
    out16(p, 0x0e);
    if (delay(10))
        return -1;
    u16 v = in16(p);
    if ((v & 5) != 5)
        return -1;
    low_speed = (v & 0x100) != 0;
    packet = 8;
    address = 0;
    if (control(0x80, 6, 0x100, 0, 8))
        return -1;
    const volatile u8 *d = (const volatile u8 *)PHYS(DATA);
    if (d[0] != 18 || d[1] != 1)
        return -1;
    packet = d[7];
    if (packet != 8 && packet != 16 && packet != 32 && packet != 64)
        return -1;
    if (low_speed && packet != 8)
        return -1;
    if (control(0, 5, 1, 0, 0))
        return -1;
    address = 1;
    if (delay(3))
        return -1;
    if (control(0x80, 6, 0x100, 0, 18) || d[1] != 1 || !d[17])
        return -1;
    if (control(0x80, 6, 0x200, 0, 9) || d[1] != 2)
        return -1;
    u32 total = d[2] | ((u32)d[3] << 8);
    if (total < 9 || total > 256)
        return -1;
    if (control(0x80, 6, 0x200, 0, (u16)total))
        return -1;
    u8 b[256];
    for (u32 i = 0; i < total; i++)
        b[i] = d[i];
#ifdef REDE_USB_STORAGE66
    if (storage_mode66)
    {
        if (low_speed || usb_bulk_find66(b, total, &mass66.desc))
            return -1;
        return usb_bulk_bind66(&mass66);
    }
#endif
    u8 kind = want_mouse;
    if (kind == 2)
    {
        if (!hid_find_boot(b, total, &iface))
            kind = 0;
        else if (!hid_find_boot_mouse(b, total, &iface))
            kind = 1;
        else
            return -1;
    }
    else if (kind ? hid_find_boot_mouse(b, total, &iface) : hid_find_boot(b, total, &iface))
        return -1;
    if (low_speed && iface.maxpacket > 8)
        return -1;
    if (control(0, 9, iface.config, 0, 0))
        return -1;
    /* Boot protocol often suppresses the wheel. For Amiga, select report
  * protocol only when the descriptor proves the decoder's exact layout. */
    int report = 0;
    if (want_mouse == 1 && kind && iface.maxpacket >= 4)
    {
        u32 size = hid_mouse_descriptor_length182(b, total, iface.iface);
        if (size && !control(0x81, 6, 0x2200, iface.iface, (u16)size))
        {
            for (u32 i = 0; i < size; i++)
                b[i] = d[i];
            if (hid_mouse_wheel_layout182(b, size) && !control(0x21, 11, 1, iface.iface, 0))
                report = 1;
        }
    }
    if (!report && control(0x21, 11, 0, iface.iface, 0))
        return -1;
    if (report)
        usb_log("USB HID AMIGA WHEEL REPORT READY\n");
    if (control(0x21, 10, kind ? 0 : 0x7d00, iface.iface, 0) && !io)
        return -1;
    want_mouse = kind;
    toggle = 0;
    return 0;
}
int native_usb_start(u32 now)
{
#ifdef REDE_USB_STORAGE66
    if (storage_poison69)
        return -1;
#endif
    io = 0;
    armed = 0;
    mouse_buttons = 0;
    keys = (hid_keyboard){0};
    if (!dma_ok())
    {
        usb_log("USB UHCI DMA RAM UNAVAILABLE\n");
        return -1;
    }
    const u32 *bi = (const u32 *)PHYS(0x4000);
    hid191_reset();
    /* All four current boot targets use the same endpoint pool and ABI. */
    multi191 = bi[1] == REDE_BI_TARGET_SIZE;
#ifdef REDE_USB_STORAGE66
    if(storage_mode66) multi191=0;
#endif
    want_mouse = bi[1] == REDE_BI_TARGET_SIZE ? (bi[10] == 4 ? 1 : bi[10] == 1 ? 2 : 0) : 0;
    for (u32 slot = 0; slot < 32; slot++)
    {
        for (u32 fn = 0; fn < 8; fn++)
        {
#ifdef REDE_USB_STORAGE66
            if (storage_poison69)
                return -1;
#endif
            u32 a = (slot << 11) | (fn << 8);
            if (pci_read(a) == 0xffffffffu || (pci_read(a + 8) >> 8) != 0x0c0300u)
                continue;
            u32 bar = pci_read(a + 0x20);
            if (!(bar & 1) || bar < 0x101 || bar > 0xffe1)
                continue;
            io = (u16)(bar & 0xffe0);
            u16 old = (u16)pci_read(a + 4);
            pci_write16(a + 4, old | 5);
            pci_write16(a + 0xc0, 0x8f00);
            out16(io + 4, 0);
            out16(io, 2);
            u32 i;
            for (i = 0; i < 100000u; i++)
                if (!(in16(io) & 2))
                    break;
            if (i == 100000u)
            {
                stop();
                pci_write16(a + 4, old);
                continue;
            }
            volatile u32 *ram = FRAME;
            for (i = 0; i < (DMA_END - DMA_BASE) / 4; i++)
                ram[i] = 0;
            QH[0] = QH[1] = TERM;
            for (i = 0; i < 1024; i++)
                FRAME[i] = (DMA_BASE + 0x1000) | 2;
            out16(io + 2, 0x3f);
            out16(io + 6, 0);
            out32(io + 8, DMA_BASE);
            out8(io + 12, 0x40);
            out16(io, 0xc1);
            if (delay(20))
            {
                stop();
                pci_write16(a + 4, old);
                continue;
            }
            usb_log("USB UHCI READY\n");
            if(multi191) {
                if(!hid191_start(now)) return 0;
                stop(); pci_write16(a + 4, old); hid191_reset(); continue;
            }
            for (i = 0; i < 2 && io; i++)
            {
                u16 p = io + 0x10 + 2 * i;
                if (!(in16(p) & 1))
                    continue;
                if (!enumerate(p))
                {
#ifdef REDE_USB_STORAGE66
                    if (storage_mode66)
                    {
                        usb_log("USB STORAGE UHCI READY\n");
                    }
                    else
#endif
                    {
                        usb_log(want_mouse ? "USB HID MOUSE READY\n" : "USB HID KEYBOARD READY\n");
                    }
                    deadline = now;
                    return 0;
                }
                if (io)
                    out16(p, 0x0a);
            }
            stop();
            pci_write16(a + 4, old);
#ifdef REDE_USB_STORAGE66
            if (storage_mode66 && !storage_poison69)
                continue;
#endif
            usb_log(want_mouse ? "USB HID BOOT MOUSE NOT FOUND\n"
                               : "USB HID BOOT KEYBOARD NOT FOUND\n");
            return -1;
        }
    }
    usb_log("USB UHCI NOT FOUND\n");
    return -1;
}
#ifdef REDE_USB_STORAGE66
static int mass_link69(void)
{
    return storage_mode66 && io && (in16(port) & 7) == 5 && !(in16(io + 2) & 0x38);
}
static int mass_control66(void *c, uint8_t t, uint8_t r, uint16_t v, uint16_t i)
{
    (void)c;
    return mass_link69() ? control(t, r, v, i, 0) : -1;
}
static int mass_packet66(void *c, uint8_t ep, uint8_t dt, void *buf, uint32_t n)
{
    (void)c;
    if (!mass_link69() || n > 64 || !n)
        return -1;
    volatile u8 *b = PHYS(DATA);
    u8 *p = buf;
    int input = !!(ep & 128);
    if (!input)
        for (u32 i = 0; i < n; i++)
            b[i] = p[i];
    make_td(TD_BASE, TERM, input ? PID_IN : PID_OUT, ep & 15, dt, n, DATA);
    __asm__ volatile("" ::: "memory");
    QH[1] = TD_BASE;
    u16 start = in16(io + 6) & 2047;
    for (u32 i = 0; i < 4000000u; i++)
    {
        if (!(td(TD_BASE)[1] & ACTIVE))
            break;
        if (((in16(io + 6) - start) & 2047) >= 500)
            break;
    }
    if (detach_qh() || !mass_link69())
        return -1;
    u32 st = td(TD_BASE)[1];
    if ((st & (ACTIVE | ERRORS)) || (((st & 0x7ff) + 1) & 0x7ff) != n)
        return -1;
    if (input)
    {
        for (u32 i = 0; i < n; i++)
            p[i] = b[i];
    }
    return 0;
}
/* Exclusive controller ownership: cannot run concurrently with HID. */
usb_storage65 *native_usb_storage66(void)
{
    if (io || storage_poison69)
        return 0;
    storage_mode66 = 1;
    mass66 = (usb_bulk66){0};
    mass66.packet = mass_packet66;
    mass66.control = mass_control66;
    if (native_usb_start(0) || usb_storage_probe69(&mass66.storage))
    {
        stop();
        storage_mode66 = 0;
        return 0;
    }
    return &mass66.storage;
}
int native_usb_storage_online69(void)
{
    return mass_link69() && mass66.storage.ready;
}
int native_usb_storage_quiesce69(void)
{
    if (storage_mode66)
    {
        stop();
        mass66.storage.ready = 0;
        storage_mode66 = 0;
    }
    return !storage_poison69;
}
void native_usb_storage_stop66(void)
{
    (void)native_usb_storage_quiesce69();
}
#endif
int native_usb_poll(u32 now, hid_event *event)
{
#ifdef REDE_USB_STORAGE66
    if (storage_mode66)
        return -1;
#endif
    if(multi191) return hid191_poll(now,event);
    if (!io)
        return -1;
    if ((in16(port) & 5) != 5 || (in16(io + 2) & 0x38))
    {
        stop();
        usb_log(want_mouse ? "USB HID MOUSE DISCONNECTED OR ERROR\n"
                           : "USB HID KEYBOARD DISCONNECTED OR ERROR\n");
        if (want_mouse && mouse_buttons)
        {
            mouse_buttons = 0;
            *event = (hid_event){2, 0, 0, 0};
            return 1;
        }
        return -1;
    }
    int ready = 0;
    if (armed)
    {
        u32 st = td(KEY_TD)[1];
        if (!(st & ACTIVE))
        {
            armed = 0;
            QH[1] = TERM;
            if (st & ERRORS)
            {
                stop();
                usb_log("USB HID TRANSFER ERROR\n");
                if (want_mouse && mouse_buttons)
                {
                    mouse_buttons = 0;
                    *event = (hid_event){2, 0, 0, 0};
                    return 1;
                }
                return -1;
            }
            toggle ^= 1;
            u32 actual = ((st & 0x7ff) + 1) & 0x7ff;
            const volatile u8 *d = (const volatile u8 *)PHYS(KEY_DATA);
            if (want_mouse && actual >= 3 && actual <= iface.maxpacket)
            {
                u8 r[4];
                u32 n = actual == 4 ? 4 : 3;
                for (u32 i = 0; i < n; i++)
                    r[i] = d[i];
                ready = hid_mouse_report(r, n, &mouse_buttons, event);
            }
            else if (!want_mouse && actual == 8)
            {
                u8 r[8];
                for (u32 i = 0; i < 8; i++)
                    r[i] = d[i];
                hid_report(&keys, r, now);
            }
            deadline = now + ((iface.interval + 9u) / 10u);
        }
    }
    if (!armed && (int32_t)(now - deadline) >= 0)
    {
        make_td(KEY_TD, TERM, PID_IN, iface.endpoint, toggle, want_mouse ? iface.maxpacket : 8,
                KEY_DATA);
        __asm__ volatile("" ::: "memory");
        QH[1] = KEY_TD;
        armed = 1;
    }
    return want_mouse ? ready : hid_next(&keys, now, event);
}
