#include "files.h"
static void le105(uint8_t *b, uint32_t n)
{
    for (unsigned i = 0; i < 4; i++)
        b[i] = (uint8_t)(n >> (8 * i));
}
static int write105(const char *path, uint32_t *offset, void *b, uint32_t n)
{
    rede_request54 f;
    if (fs72(R54_EXTEND, path, *offset, b, n, &f) || f.result != n)
        return -1;
    *offset += n;
    return 0;
}
int app_entry(rede_app70 *r)
{
    r->length = 0;
    if (r->op != APP70_START)
        return done70(r);
    rede_net70 q = {0};
    if (eq70(r->input, "start"))
        q.handle = 1;
    else if (eq70(r->input, "stop"))
        q.handle = 2;
    else if (eq70(r->input, "status"))
        q.handle = 0;
    else
    {
        char *tail, *cmd = token70(r->input, &tail);
        char path[256];
        if (!eq70(cmd, "save") || !pack72(tail, path))
            return fail70(r, "Usage: NETDUMP START | STOP | STATUS | SAVE TRACE.CAP (PCAP, 8.3)");
        if (!call105(&q, N105_CAPTURE))
        {
            uint32_t count = q.state;
            if (q.local)
                return fail70(r, "Stop capture before saving");
            rede_request54 f;
            if (fs72(R54_MOUNT, "", 0, 0, 0, &f) || !fs72(R54_OPEN, path, 0, 0, 0, &f) ||
                fs72(R54_CREATE, path, 0, 0, 0, &f))
                return fail70(r, "Cannot create new capture on C:");
            uint8_t b[24] = {0xd4, 0xc3, 0xb2, 0xa1, 2, 0, 4, 0};
            le105(b + 16, 1514);
            le105(b + 20, 1);
            uint32_t offset = 0;
            if (write105(path, &offset, b, 24))
                return fail70(r, "PCAP header write failed");
            for (uint32_t i = 0; i < count; i++)
            {
                q = (rede_net70){0};
                q.handle = 3;
                q.peer = i;
                if (call105(&q, N105_CAPTURE))
                    return fail70(r, "Stop capture before saving (partial file retained)");
                uint32_t total = q.local;
                le105(b, q.now / 100);
                le105(b + 4, (q.now % 100) * 10000);
                le105(b + 8, total);
                le105(b + 12, total);
                if (write105(path, &offset, b, 16))
                    return fail70(r, "PCAP record write failed");
                for (uint32_t pos = 0; pos < total;)
                {
                    q = (rede_net70){0};
                    q.handle = 3;
                    q.peer = i;
                    q.port = pos;
                    if (call105(&q, N105_CAPTURE) || !q.length || q.length > total - pos ||
                        write105(path, &offset, q.data, q.length))
                        return fail70(r, "PCAP write failed");
                    pos += q.length;
                }
            }
            out70(r, "PCAP saved (timestamps since boot).\n");
            return done70(r);
        }
        return fail70(r, "Capture unavailable");
    }
    if (call105(&q, N105_CAPTURE))
        return fail70(r, "Capture operation failed");
    if (q.handle == 1)
        out70(r, "Capture started (first 8 frames).\n");
    else if (q.handle == 2)
        out70(r, "Capture stopped.\n");
    else
    {
        out70(r, "Captured frames: ");
        num70(r, q.state);
        out70(r, " / 8\n");
    }
    return done70(r);
}
