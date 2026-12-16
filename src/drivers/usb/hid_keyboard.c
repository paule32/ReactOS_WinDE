#include "hid_keyboard.h"
/* USB configuration descriptors are untrusted, including lengths and offsets. */
static int find_boot(const u8 *b, u32 n, hid_interface *out, u8 protocol)
{
    if (!b || !out || n < 9 || b[0] < 9 || b[1] != 2)
        return -1;
    u32 total = (u32)b[2] | ((u32)b[3] << 8);
    if (total > n || total < b[0] || !b[5])
        return -1;
    int boot = 0;
    u8 iface = 0;
    for (u32 p = b[0]; p < total;)
    {
        if (total - p < 2)
            return -1;
        u32 len = b[p];
        if (len < 2 || len > total - p)
            return -1;
        if (b[p + 1] == 4)
        {
            if (len < 9)
                return -1;
            iface = b[p + 2];
            boot = b[p + 3] == 0 && b[p + 5] == 3 && b[p + 6] == 1 && b[p + 7] == protocol;
        }
        else if (b[p + 1] == 5 && boot)
        {
            if (len < 7)
                return -1;
            u32 max = b[p + 4] | ((u32)b[p + 5] << 8);
            if ((b[p + 2] & 0xf0) == 0x80 && (b[p + 2] & 15) && (b[p + 3] & 3) == 3 &&
                max >= (protocol == 1 ? 8u : 3u) && max <= 64 && b[p + 6])
            {
                out->config = b[5];
                out->iface = iface;
                out->endpoint = b[p + 2] & 15;
                out->maxpacket = (u8)max;
                out->interval = b[p + 6];
                return 0;
            }
        }
        p += len;
    }
    return -1;
}
int hid_find_boot(const u8 *b, u32 n, hid_interface *out)
{
    return find_boot(b, n, out, 1);
}
int hid_find_boot_mouse(const u8 *b, u32 n, hid_interface *out)
{
    return find_boot(b, n, out, 2);
}
/* Locate the report descriptor belonging to the selected alternate-zero
 * interface. No assumptions about the order of other interfaces. */
u32 hid_mouse_descriptor_length182(const u8 *b, u32 n, u8 iface)
{
    if (!b || n < 9 || b[0] < 9 || b[0] > n)
        return 0;
    int selected = 0;
    for (u32 p = b[0]; p < n;)
    {
        if (n - p < 2)
            return 0;
        u32 len = b[p];
        if (len < 2 || len > n - p)
            return 0;
        if (b[p + 1] == 4)
        {
            if (len < 9)
                return 0;
            selected = b[p + 2] == iface && b[p + 3] == 0;
        }
        else if (b[p + 1] == 0x21 && selected)
        {
            if (len < 6 || b[p + 5] > (len - 6) / 3)
                return 0;
            for (u32 j = 0; j < b[p + 5]; j++)
            {
                u32 k = p + 6 + 3 * j;
                if (b[k] == 0x22)
                {
                    u32 size = b[k + 1] | ((u32)b[k + 2] << 8);
                    return size <= 256 ? size : 0;
                }
            }
        }
        p += len;
    }
    return 0;
}
/* Accept only the layout understood by hid_mouse_report: three low button
 * bits, padding, signed relative X/Y/Wheel. Reject report IDs, Push/Pop,
 * absolute axes and unsupported field arrangements; retain boot fallback. */
int hid_mouse_wheel_layout182(const u8 *b, u32 n)
{
    if (!b || !n || n > 256)
        return 0;
    u32 page = 0, size = 0, count = 0, offset = 0, usage[8], used = 0, lo = 0, hi = 0;
    int range = 0, negative = 0;
    for (u32 i = 0; i < n;)
    {
        u32 prefix = b[i++], bytes = prefix & 3u;
        if (bytes == 3)
            bytes = 4;
        if (prefix == 0xfe || bytes > n - i)
            return 0;
        u32 value = 0;
        for (u32 j = 0; j < bytes; j++)
            value |= (u32)b[i + j] << (8 * j);
        int sign = bytes && (b[i + bytes - 1] & 128);
        i += bytes;
        u32 type = (prefix >> 2) & 3, tag = prefix >> 4;
        if (type == 1)
        {
            switch (tag)
            {
            case 0:
                page = value;
                break;
            case 1:
                negative = sign;
                break;
            case 7:
                size = value;
                break;
            case 9:
                count = value;
                break;
            case 8:
            case 10:
            case 11:
                return 0;
            default:
                break;
            }
        }
        else if (type == 2)
        {
            if (tag == 0)
            {
                if (used == 8)
                    return 0;
                usage[used++] = value;
            }
            else if (tag == 1)
            {
                lo = value;
                range = 1;
            }
            else if (tag == 2)
            {
                hi = value;
                range = 1;
            }
            else if (tag == 10)
                return 0;
        }
        else if (type == 0)
        {
            if (tag == 8)
            {
                if (!size || !count || size > 32 || count > 32 || size * count > 32 - offset)
                    return 0;
                if (value & 1)
                {
                    if (offset < 3 || offset + size * count > 8)
                        return 0;
                }
                else if ((value & 7) == 2 && page == 9 && size == 1 && offset == 0 && count == 3)
                {
                    if (range)
                    {
                        if (lo != 1 || hi != 3)
                            return 0;
                    }
                    else if (used != 3 || usage[0] != 1 || usage[1] != 2 || usage[2] != 3)
                        return 0;
                }
                else if ((value & 7) == 6 && page == 1 && size == 8 && negative && offset >= 8 &&
                         !(offset & 7))
                {
                    if (range || used != count)
                        return 0;
                    for (u32 j = 0; j < count; j++)
                    {
                        u32 axis = (offset - 8) / 8 + j;
                        if (axis > 2 || usage[j] != (axis == 0 ? 0x30u : axis == 1 ? 0x31u : 0x38u))
                            return 0;
                    }
                }
                else
                    return 0;
                offset += size * count;
            }
            used = 0;
            range = 0;
            lo = hi = 0;
        }
    }
    return offset == 32;
}
/* Boot mouse: buttons, signed X and Y. Compatible four-byte mouse reports
 * (including QEMU usb-mouse) append a signed wheel delta, positive up. */
int hid_mouse_report(const u8 *r, u32 n, u8 *previous, hid_event *e)
{
    if (!r || n < 3 || !previous || !e)
        return 0;
    u8 buttons = r[0] & 7;
    int dx = (int)(int8_t)r[1], dy = (int)(int8_t)r[2];
    u32 wheel = n == 4 ? r[3] : 0;
    if (!dx && !dy && !wheel && buttons == *previous)
        return 0;
    *previous = buttons;
    *e = (hid_event){2, (u32)dx, (u32)dy, buttons | (wheel << 8)};
    return 1;
}
static int contains(const u8 *r, u8 k)
{
    for (u32 i = 2; i < 8; i++)
        if (r[i] == k)
            return 1;
    return 0;
}
/* USB usage IDs -> Set-1 scans and German QWERTZ, single-byte Windows-1252 console encoding. */
static hid_event translate_raw198(u8 k, u8 mod, u8 caps)
{
    hid_event e = {1, 0, 0, 0};
    int shift = (mod & 0x22) != 0;
    static const u8 scans[] = {0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17,
                               0x24, 0x25, 0x26, 0x32, 0x31, 0x18, 0x19, 0x10, 0x13,
                               0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c};
    if (k >= 4 && k <= 29)
    {
        e.scan = scans[k - 4];
        u8 c = (u8)('a' + k - 4);
        if (c == 'y')
            c = 'z';
        else if (c == 'z')
            c = 'y';
        e.ascii = shift ^ caps ? (u8)(c - 32) : c;
        if (mod & 0x11)
            e.ascii = (u8)((c - 'a') + 1);
        if ((mod & 0x40) && k == 20)
            e.ascii = '@';
        return e;
    }
    if (k >= 30 && k <= 39)
    {
        static const char low[] = "1234567890", high[] = "!\"#$%&/()=";
        e.scan = k - 28;
        e.ascii = (u8)(shift ? high[k - 30] : low[k - 30]);
        if (shift && k == 32)
            e.ascii = 0;
        if (mod & 0x40)
        {
            if (k == 36)
                e.ascii = '{';
            else if (k == 37)
                e.ascii = '[';
            else if (k == 38)
                e.ascii = ']';
            else if (k == 39)
                e.ascii = '}';
        }
        return e;
    }
    /* F1..F12: Set-1 function-key scans, used by the menu bar (F10). */
    if (k >= 58 && k <= 67)
    {
        e.scan = 0x3b + k - 58;
        if (k == 61 && (mod & 4))
            e.flags = 4;
        return e;
    }
    if (k == 68 || k == 69)
    {
        e.scan = 0x57 + k - 68;
        return e;
    }
    switch (k)
    {
    case 40:
        e.scan = 0x1c;
        e.ascii = 13;
        break;
    case 41:
        e.scan = 1;
        e.ascii = 27;
        break;
    case 42:
        e.scan = 14;
        e.ascii = 8;
        break;
    case 43:
        e.scan = 15;
        if (mod & 4)
        {
            e.flags = 4u | (shift ? 8u : 0u);
        }
        else
            e.ascii = 9;
        break;
    case 44:
        e.scan = 57;
        e.ascii = ' ';
        break;
    case 45:
        e.scan = 12;
        e.ascii = (mod & 0x40) ? '\\' : shift ? '?' : 0xdf;
        break;
    case 46:
        e.scan = 13;
        break;
    case 47:
        e.scan = 26;
        e.ascii = (shift ^ caps) ? 0xdc : 0xfc;
        break;
    case 48:
        e.scan = 27;
        e.ascii = (mod & 0x40) ? '~' : shift ? '*' : '+';
        break;
    case 49:
    case 50:
        e.scan = 43;
        e.ascii = shift ? '\'' : '#';
        break;
    case 51:
        e.scan = 39;
        e.ascii = (shift ^ caps) ? 0xd6 : 0xf6;
        break;
    case 52:
        e.scan = 40;
        e.ascii = (shift ^ caps) ? 0xc4 : 0xe4;
        break;
    case 53:
        e.scan = 41;
        e.ascii = shift ? 0 : '^';
        break;
    case 54:
        e.scan = 51;
        e.ascii = shift ? ';' : ',';
        break;
    case 55:
        e.scan = 52;
        e.ascii = shift ? ':' : '.';
        break;
    case 56:
        e.scan = 53;
        e.ascii = shift ? '_' : '-';
        break;
    case 57:
        e.scan = 58;
        break;
    case 100:
        e.scan = 86;
        e.ascii = (mod & 0x40) ? '|' : shift ? '>' : '<';
        break;
    case 72: /* HID Pause/Break, either Ctrl key */
        if (mod & 0x11)
        {
            e.scan = 0x46;
            e.flags = 2;
        }
        break;
    case 73:
        e.scan = 0x52;
        goto ext;
    case 74:
        e.scan = 0x47;
        goto ext;
    case 75:
        e.scan = 0x49;
        goto ext;
    case 76:
        e.scan = 0x53;
        goto ext;
    case 77:
        e.scan = 0x4f;
        goto ext;
    case 78:
        e.scan = 0x51;
        goto ext;
    case 79:
        e.scan = 0x4d;
        goto ext;
    case 80:
        e.scan = 0x4b;
        goto ext;
    case 81:
        e.scan = 0x50;
        goto ext;
    case 82:
        e.scan = 0x48;
        goto ext;
    ext:
        e.flags = 2u | (shift ? 8u : 0u);
        break;
    case 84:
        e.scan = 0x35;
        e.flags = 2;
        e.ascii = '/';
        break;
    case 85:
        e.scan = 0x37;
        e.ascii = '*';
        break;
    case 86:
        e.scan = 0x4a;
        e.ascii = '-';
        break;
    case 87:
        e.scan = 0x4e;
        e.ascii = '+';
        break;
    case 88:
        e.scan = 0x1c;
        e.flags = 2;
        e.ascii = 13;
        break;
    case 98:
        e.scan = 0x52;
        e.ascii = '0';
        break;
    case 99:
        e.scan = 0x53;
        e.ascii = '.';
        break;
    default:
        if (k >= 89 && k <= 97)
        {
            static const u8 keypad[] = {0x4f, 0x50, 0x51, 0x4b, 0x4c, 0x4d, 0x47, 0x48, 0x49};
            e.ascii = '1' + k - 89;
            e.scan = keypad[k - 89];
        }
        break;
    }
    return e;
}
static hid_event translate(u8 k, u8 mod, u8 caps)
{
    hid_event e = translate_raw198(k, mod, caps);
    if (mod & 0x22) e.flags |= 8u;
    if (mod & 0x11) e.flags |= 0x20u;
    return e;
}
static void enqueue(hid_keyboard *s, hid_event e)
{
    if (!e.scan)
        return;
    u8 n = (s->head + 1) & 15;
    if (n == s->tail)
    {
        if (!(e.flags & 1u)) return;
        /* Never lose a key-up when the local queue is saturated. */
        s->tail = (s->tail + 1) & 15;
    }
    s->queue[s->head] = e;
    s->head = n;
}
void hid_report(hid_keyboard *s, const u8 *r, u32 now)
{
    if (!s || !r)
        return;
    for (u32 i = 2; i < 8; i++)
        if (r[i] >= 1 && r[i] <= 3)
        {
            s->repeat = 0;
            return;
        }
    s->last_report = now;
    /* Report every ordinary break, including cursor keys. Tab-up must
     * precede Alt-up for the task switcher. Never generate ASCII on break. */
    for (u32 i = 2; i < 8; i++)
    {
        u8 k = s->previous[i];
        if (!k || contains(r, k)) continue;
        int duplicate = 0;
        for (u32 j = 2; j < i; j++) if (s->previous[j] == k) duplicate = 1;
        if (duplicate) continue;
        if (s->expired == k) { s->expired = 0; continue; }
        hid_event e = translate(k, s->previous[0], s->caps);
        e.ascii = 0;
        e.flags = (e.flags & 6u) | 1u;
        enqueue(s, e);
        if (s->repeat == k) s->repeat = 0;
    }
    if ((s->previous[0] & 4) && !(r[0] & 4))
        enqueue(s, (hid_event){1, 0x38, 0, 1u});
    if ((s->previous[0] & 0x11) && !(r[0] & 0x11))
        enqueue(s, (hid_event){1, 0x1d, 0, 1u});
    if (!(s->previous[0] & 0x11) && (r[0] & 0x11))
        enqueue(s, (hid_event){1, 0x1d, 0, 0});
    for (u32 i = 2; i < 8; i++)
    {
        u8 k = r[i];
        if (!k || contains(s->previous, k))
            continue;
        int duplicate = 0;
        for (u32 j = 2; j < i; j++)
            if (r[j] == k)
                duplicate = 1;
        if (duplicate)
            continue;
        if (k == 57)
            s->caps ^= 1;
        hid_event e = translate(k, r[0], s->caps);
        enqueue(s, e);
        if (k == 72 || (k == 43 && (r[0] & 4)))
            s->repeat = 0;
        else if (e.scan && k != 57 && !(k >= 58 && k <= 69))
        {
            s->repeat = k;
            s->deadline = now + 50;
        }
    }
    if (!contains(r, s->repeat) || (s->repeat == 43 && (r[0] & 4)))
        s->repeat = 0;
    for (u32 i = 0; i < 8; i++)
        s->previous[i] = r[i];
}
int hid_next(hid_keyboard *s, u32 now, hid_event *e)
{
    if (!s || !e)
        return 0;
    if (s->repeat && (u32)(now - s->last_report) >= 500u)
    {
        /* The endpoint stopped supplying reports. Emit a break and require
         * an actual release before repeating this key again. */
        hid_event up = translate(s->repeat,s->previous[0],s->caps);
        up.ascii=0; up.flags=(up.flags&6u)|1u;
        s->expired=s->repeat; s->repeat=0;
        enqueue(s,up);
    }
    if (s->tail == s->head && s->repeat && (int32_t)(now - s->deadline) >= 0)
    {
        hid_event repeat = translate(s->repeat, s->previous[0], s->caps);
        repeat.flags |= 0x10u;
        enqueue(s, repeat);
        s->deadline = now + 5;
    }
    if (s->tail == s->head)
        return 0;
    *e = s->queue[s->tail];
    s->tail = (s->tail + 1) & 15;
    return 1;
}

/* Collect one boot interrupt-IN endpoint per alternate-zero interface.
 * Validate the entire configuration before returning any result. */
unsigned hid_collect_boot191(const u8 *b,u32 n,hid_interface *out,u8 *kind,unsigned cap)
{
    if(!b || !out || !kind || n<9 || b[0]<9 || b[1]!=2 || !b[5]) return 0;
    u32 total=b[2]|((u32)b[3]<<8);
    if(total>n || total<b[0]) return 0;
    unsigned count=0; u8 iface=0, protocol=0; u16 endpoints=0;
    for(u32 p=b[0];p<total;) {
        if(total-p<2 || b[p]<2 || b[p]>total-p) return 0;
        u32 len=b[p];
        if(b[p+1]==4) {
            if(len<9) return 0;
            iface=b[p+2]; protocol=(!b[p+3] && b[p+5]==3 && b[p+6]==1 && (b[p+7]==1 || b[p+7]==2))?b[p+7]:0;
        } else if(b[p+1]==5 && protocol) {
            if(len<7) return 0;
            unsigned ep=b[p+2]&15, max=b[p+4]|((u32)b[p+5]<<8);
            if((b[p+2]&0xf0)==0x80 && ep && (b[p+3]&3)==3 && max>=(protocol==1?8u:3u) && max<=64 && b[p+6]) {
                if(endpoints&(1u<<ep)) return 0;
                endpoints|=1u<<ep;
                if(count<cap) { out[count]=(hid_interface){b[5],iface,(u8)ep,(u8)max,b[p+6]}; kind[count++]=protocol; }
                protocol=0;
            }
        }
        p+=len;
    }
    return count;
}
