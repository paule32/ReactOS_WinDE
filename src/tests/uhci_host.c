/* Exercise the actual UHCI driver against a small deterministic register /
 * DMA transaction model. This is not a QEMU or physical USB device test. */
#include "../drivers/usb/hid_keyboard.h"
#include "../include/bootinfo.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#define BASE 0x190000u
#define END  0x194000u
#define PORT 0x1000u
#define ACTIVE (1u<<23)
static _Alignas(4096) u8 ram[END];
static u32 pci_index, frame_base;
static u16 command, frame, port, pcicommand;
static int controller, connected, configuration, protocol, addr, toggle, available, req_count,
    mouse_report_len;
static u8 setup[8], report[8];
static u32 pos;
static int direction, data_toggle;
static const u8 device[] = {18, 1, 0x10, 1, 0, 0, 0, 8, 0x34, 0x12, 0x78, 0x56, 0, 1, 0, 0, 0, 1};
static u8 config[] = {9, 2, 34,   0,    1, 1, 0, 0x80, 50, 9, 4, 0, 0,    1, 3, 1, 1,
                      0, 9, 0x21, 0x11, 1, 0, 1, 0x22, 63, 0, 7, 5, 0x81, 3, 8, 0, 10};
void *usb_mock_phys(u32 a)
{
    assert(a < END);
    return ram + a;
}
static void transaction(void)
{
    if (!(command & 1) || !connected || !(port & 4))
        return;
    assert(frame_base == BASE);
    u32 *q = (u32 *)(ram + BASE + 0x1000);
    while ((q[1] & 1) && !(q[0] & 1))
    {
        assert(q[0] & 2);
        assert((q[0] & ~15u) >= BASE && (q[0] & ~15u) + 8 <= END);
        q = (u32 *)(ram + (q[0] & ~15u));
    }
    u32 link = q[1];
    if (link & 1)
        return;
    assert((link & ~15u) >= BASE + 0x1100 && (link & ~15u) + 16 <= END);
    u32 *t = (u32 *)(ram + (link & ~15u));
    if (!(t[1] & ACTIVE))
        return;
    u32 token = t[2], pid = token & 255, ep = (token >> 15) & 15, dt = (token >> 19) & 1,
        n = ((token >> 21) + 1) & 0x7ff;
    assert(((token >> 8) & 127) == (u32)addr);
    assert((t[1] & (1u << 26)) != 0);
    assert(n <= 8);
    assert(!n || (t[3] >= BASE && t[3] + n <= END));
    u8 *b = ram + t[3];
    if (ep == 1)
    {
        assert(configuration && protocol && pid == 0x69 && dt == (u32)toggle &&
               n == (config[16] == 2 ? 4u : 8u));
        if (!available)
        {
            t[1] |= 1u << 19;
            return;
        }
        if (config[16] == 2)
            n = (u32)mouse_report_len;
        memcpy(b, report, n);
        available = 0;
        toggle ^= 1;
    }
    else if (pid == 0x2d)
    {
        assert(dt == 0 && n == 8);
        memcpy(setup, b, 8);
        direction = (setup[0] & 128) != 0;
        pos = 0;
        data_toggle = 1;
        req_count++;
        /* This legacy fixture models only boot protocol. A report-descriptor
         * request must stall rather than read past the configuration blob. */
        if (setup[1] == 6 && setup[3] == 0x22) {
            t[1] = (t[1] & ~ACTIVE) | (1u << 22);
            return;
        }
    }
    else if (n)
    {
        assert(direction && pid == 0x69 && dt == (u32)data_toggle && setup[1] == 6);
        const u8 *desc = setup[3] == 1 ? device : config;
        u32 size = setup[3] == 1 ? sizeof device : sizeof config;
        assert(pos + n <= size);
        memcpy(b, desc + pos, n);
        pos += n;
        data_toggle ^= 1;
    }
    else
    {
        assert(dt == 1 && pid == (direction ? 0xe1u : 0x69u));
        if (setup[1] == 5)
            addr = setup[2];
        else if (setup[1] == 9)
            configuration = setup[2];
        else if (setup[1] == 11 && setup[0] == 0x21)
            protocol = 1;
    }
    t[1] = (t[1] & ~(ACTIVE | (1u << 19) | 0x7ffu)) | (n ? n - 1 : 0x7ffu);
    q[1] = t[0];
}
u16 usb_mock_in16(u16 p)
{
    switch (p)
    {
    case PORT:
        return command;
    case PORT + 2:
        transaction();
        return command & 1 ? 0 : 0x20;
    case PORT + 6:
        if (command & 1)
        {
            frame = (frame + 1) & 2047;
            transaction();
        }
        return frame;
    case PORT + 0x10:
        return connected ? (u16)(port | 0x101) : 0;
    case PORT + 0x12:
        return 0;
    default:
        return 0;
    }
}
u32 usb_mock_in32(u16 p)
{
    if (p == 0xcf8)
        return pci_index;
    if (p != 0xcfc)
        return 0;
    u32 a = pci_index & 0x7fffffffu;
    if (!controller || (a & ~255u) != 0x800)
        return 0xffffffffu;
    switch (a & 255)
    {
    case 0:
        return 0x70208086u;
    case 4:
        return pcicommand;
    case 8:
        return 0x0c030001u;
    case 0x20:
        return PORT | 1;
    default:
        return 0;
    }
}
void usb_mock_out8(u16 p, u8 v)
{
    (void)p;
    (void)v;
}
void usb_mock_out16(u16 p, u16 v)
{
    switch (p)
    {
    case 0xcfc:
        if ((pci_index & 255) == 4)
            pcicommand = v;
        break;
    case PORT:
        command = (v & 2) ? 0 : v;
        break;
    case PORT + 6:
        frame = v;
        break;
    case PORT + 0x10:
        port = v & 4;
        if (v & 0x200)
        {
            addr = configuration = protocol = toggle = 0;
        }
        break;
    default:
        break;
    }
}
void usb_mock_out32(u16 p, u32 v)
{
    if (p == 0xcf8)
        pci_index = v;
    else if (p == PORT + 8)
        frame_base = v;
}
static void reset(int has_controller, int has_keyboard, int usable)
{
    memset(ram, 0, sizeof ram);
    pci_index = frame_base = 0;
    command = frame = port = pcicommand = 0;
    controller = has_controller;
    connected = has_keyboard;
    configuration = protocol = addr = toggle = available = req_count = 0;
    config[16] = 1;
    config[31] = 8;
    mouse_report_len = 3;
    u32 *b = (u32 *)(ram + 0x4000);
    b[0] = 0x32454452;
    b[1] = 40;
    b[2] = 1;
    b[3] = 0x5000;
    u32 *m = (u32 *)(ram + 0x5000);
    m[0] = 0x100000;
    m[2] = 0x100000;
    m[4] = usable ? 1 : 2;
    m[5] = 1;
}
int main(void)
{
    hid_event e;
    reset(1, 1, 1);
    assert(native_usb_start(0) == 0);
    assert(addr == 1 && configuration == 1 && protocol == 1 && req_count == 8);
    assert(pcicommand & 5);
    assert(native_usb_poll(0, &e) == 0);
    memset(report, 0, 8);
    report[2] = 28;
    available = 1;
    assert(native_usb_poll(1, &e) == 1 && e.ascii == 'z');
    assert(native_usb_poll(1, &e) == 0);
    assert(native_usb_poll(2, &e) == 0);
    assert(native_usb_poll(3, &e) == 0);
    memset(report, 0, 8);
    available = 1;
    assert(native_usb_poll(4, &e) == 1 && e.type == 1 && e.scan == 0x15 && !e.ascii && (e.flags & 1));
    assert(native_usb_poll(100, &e) == 0);
    connected = 0;
    assert(native_usb_poll(101, &e) == -1 && !(command & 1));
    /* Re-run real enumeration with the extended bootinfo from Fix 9. */
    reset(1, 1, 1);
    ((u32 *)(ram + 0x4000))[1] = REDE_BI_TARGET_SIZE;
    ((u32 *)(ram + 0x4000))[10] = 2;
    assert(native_usb_start(0) == 0 && configuration == 1 && protocol == 1);
    connected = 0;
    assert(native_usb_poll(0, &e) == -1 && !(command & 1));
    reset(1, 1, 1);
    ((u32 *)(ram + 0x4000))[1] = 42;
    assert(native_usb_start(0) == -1 && !(command & 1));
    reset(1, 1, 1);
    config[16] = 2;
    assert(native_usb_start(0) == -1 && !(command & 1));
    /* Direct boot mouse on the Amiga target, with a short 3-byte IN report. */
    reset(1, 1, 1);
    ((u32 *)(ram + 0x4000))[1] = REDE_BI_TARGET_SIZE;
    ((u32 *)(ram + 0x4000))[10] = 4;
    config[16] = 2;
    config[31] = 4;
    assert(native_usb_start(0) == 0 && configuration && protocol && addr == 1);
    assert(native_usb_poll(0, &e) == 0);
    report[0] = 1;
    report[1] = 0xfb;
    report[2] = 9;
    available = 1;
    assert(native_usb_poll(1, &e) == 1 && e.type == 2 && (int32_t)e.scan == -5 && e.ascii == 9 &&
           e.flags == 1);
    assert(native_usb_poll(2, &e) == 0);
    report[0] = 3;
    report[1] = report[2] = 0;
    available = 1;
    assert(native_usb_poll(3, &e) == 1 && e.type == 2 && e.scan == 0 && e.ascii == 0 &&
           e.flags == 3);
    connected = 0;
    assert(native_usb_poll(4, &e) == 1 && e.type == 2 && e.flags == 0);
    assert(native_usb_poll(5, &e) == -1 && !(command & 1));
    /* Text target accepts a USB mouse when it is the attached root HID. */
    reset(1, 1, 1);
    ((u32 *)(ram + 0x4000))[1] = REDE_BI_TARGET_SIZE;
    ((u32 *)(ram + 0x4000))[10] = 1;
    config[16] = 2;
    config[31] = 4;
    mouse_report_len = 4;
    assert(native_usb_start(0) == 0 && configuration && protocol && addr == 1);
    assert(native_usb_poll(0, &e) == 0);
    memset(report, 0, 8);
    report[3] = 1;
    available = 1;
    assert(native_usb_poll(1, &e) == 1 && e.type == 2 && e.scan == 0 && e.ascii == 0 &&
           e.flags == 0x100);
    assert(native_usb_poll(2, &e) == 0);
    report[3] = 0xfe;
    report[0] = 2;
    report[1] = 7;
    available = 1;
    assert(native_usb_poll(3, &e) == 1 && e.type == 2 && e.scan == 7 && e.flags == 0xfe02);
    assert(native_usb_poll(4, &e) == 0);
    report[3] = 0;
    report[1] = 0;
    available = 1;
    assert(native_usb_poll(5, &e) == 0);
    connected = 0;
    assert(native_usb_poll(6, &e) == 1 && e.type == 2 && e.flags == 0);
    reset(1, 1, 1);
    ((u32 *)(ram + 0x4000))[1] = REDE_BI_TARGET_SIZE;
    ((u32 *)(ram + 0x4000))[10] = 1;
    assert(native_usb_start(0) == 0 && configuration && protocol);
    assert(native_usb_poll(0, &e) == 0);
    memset(report, 0, 8);
    report[2] = 28;
    available = 1;
    assert(native_usb_poll(1, &e) == 1 && e.type == 1 && e.ascii == 'z');
    reset(0, 0, 1);
    assert(native_usb_start(0) == -1);
    reset(1, 1, 0);
    assert(native_usb_start(0) == -1);
    puts(
        "UHCI register/DMA model: enumeration, interrupt IN, NAK, disconnect, non-keyboard, no-controller, unusable DMA, bootinfo 40/44 and invalid size, boot mouse short IN, button release, wheel-only and combined wheel reports, text target HID choice OK");
    return 0;
}
