#include "files.h"
/* Single authenticated, read/write client. Explicit FAT32 root and passive
 * port; never accept an active-mode connection or a foreign data peer. */
static int listener, ctrl, passive, data, phase, auth, username, transfer, closing;
static uint32_t peer, port, passport, deadline, offset, total;
static char root[256], path[256], password[64], line[256];
static uint8_t tx[512], rx[512], payload[512];
static unsigned queued, used, rxn, rxi, pending, failures;
static int detailed, upload_created, binary_mode;
static uint32_t advertised;
static void release(int *h)
{
    if (*h > 0)
        RedeSocketRelease(*h);
    *h = 0;
}
static void data_reset(void)
{ /* Remove only an incomplete file created by this session. */
    if (upload_created)
    {
        rede_request54 f;
        fs72(R54_DELETE, path, 0, 0, 0, &f);
        upload_created = 0;
    }
    release(&data);
    release(&passive);
    transfer = closing = 0;
    pending = 0;
}
static void client_reset(void)
{
    data_reset();
    release(&ctrl);
    auth = username = binary_mode = 0;
    failures = 0;
    used = queued = rxn = rxi = 0;
    wipe70(rx, sizeof rx);
    wipe70(line, sizeof line);
    wipe70(tx, sizeof tx);
}
static void stop(void)
{
    client_reset();
    release(&listener);
    wipe70(password, sizeof password);
    phase = 0;
}
static void answer(const char *s)
{
    queued = 0;
    while (*s && queued < sizeof tx)
        tx[queued++] = (uint8_t)*s++;
}
static void append(const char *s)
{
    while (*s && queued < sizeof tx)
        tx[queued++] = (uint8_t)*s++;
}
static void number(uint32_t n)
{
    char b[11];
    unsigned i = 0;
    do
    {
        b[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i && queued < sizeof tx)
        tx[queued++] = (uint8_t)b[--i];
}
static int same_password(const char *a)
{
    unsigned d = len70(a) ^ len70(password);
    for (unsigned i = 0; i < sizeof password; i++)
    {
        unsigned x = i < len70(a) ? (uint8_t)a[i] : 0;
        d |= x ^ (uint8_t)password[i];
    }
    return !d;
}
/* Format LIST for conventional FTP clients; NLST remains names only. */
static unsigned list_line(const rede_dirent54 *e, int full)
{
    char *p = (char *)payload;
    unsigned n = 0;
    if (e->name[0] == '.' || (e->attr & 8))
        return 0;
    if (full)
    {
        const char *mode = (e->attr & 16) ? "drwxr-xr-x 1 rede rede " : "-rw-r--r-- 1 rede rede ";
        while (*mode)
            p[n++] = *mode++;
        char b[11];
        unsigned k = 0;
        uint32_t v = e->size;
        do
        {
            b[k++] = (char)('0' + v % 10);
            v /= 10;
        } while (v);
        while (k)
            p[n++] = b[--k];
        const char *months = "JanFebMarAprMayJunJulAugSepOctNovDec";
        unsigned m = (e->date >> 5) & 15, day = e->date & 31, year = 1980 + (e->date >> 9);
        if (m < 1 || m > 12)
            m = 1;
        if (day < 1 || day > 31)
            day = 1;
        p[n++] = ' ';
        for (unsigned i = 0; i < 3; i++)
            p[n++] = months[(m - 1) * 3 + i];
        p[n++] = ' ';
        p[n++] = (char)('0' + day / 10);
        p[n++] = (char)('0' + day % 10);
        p[n++] = ' ';
        for (unsigned div = 1000; div; div /= 10)
            p[n++] = (char)('0' + (year / div) % 10);
        p[n++] = ' ';
    }
    n += unpack72(e->name, p + n);
    p[n++] = 13;
    p[n++] = 10;
    return n;
}
static void cmd(rede_app70 *r)
{
    char *tail, *verb = token70(line, &tail);
    rede_request54 f;
    if (eq70(verb, "QUIT"))
    {
        answer("221 Bye\r\n");
        phase = 4;
        return;
    }
    if (eq70(verb, "SYST"))
    {
        answer("215 UNIX Type: L8\r\n");
        return;
    }
    if (eq70(verb, "FEAT"))
    {
        answer("211-Features\r\n EPSV\r\n PASV\r\n SIZE\r\n211 End\r\n");
        return;
    }
    if (eq70(verb, "USER"))
    {
        data_reset();
        auth = 0;
        username = eq70(tail, "rede");
        answer("331 Password required\r\n");
        return;
    }
    if (eq70(verb, "PASS"))
    {
        auth = username && same_password(tail);
        wipe70(line, sizeof line);
        if (auth)
        {
            failures = 0;
            answer("230 Logged in\r\n");
        }
        else if (++failures >= 3)
        {
            answer("421 Too many login failures\r\n");
            phase = 4;
        }
        else
            answer("530 Login incorrect\r\n");
        return;
    }
    if (!auth)
    {
        answer("530 Login required\r\n");
        return;
    }
    if (eq70(verb, "PWD"))
    {
        answer("257 \"/\"\r\n");
        return;
    }
    if (eq70(verb, "TYPE") && (eq70(tail, "I") || eq70(tail, "A")))
    {
        binary_mode = eq70(tail, "I");
        answer("200 Type set\r\n");
        return;
    }
    if (eq70(verb, "NOOP"))
    {
        answer("200 OK\r\n");
        return;
    }
    if (eq70(verb, "ABOR"))
    {
        data_reset();
        answer("226 Abort complete\r\n");
        return;
    }
    if (transfer)
    {
        answer("450 Transfer in progress\r\n");
        return;
    }
    if (eq70(verb, "OPTS") && eq70(tail, "UTF8 ON"))
    {
        answer("504 Only ASCII short names supported\r\n");
        return;
    }
    if (eq70(verb, "SIZE"))
    {
        if (!file_path72(root, tail, path) || fs72(R54_OPEN, path, 0, 0, 0, &f))
        {
            answer("550 File unavailable\r\n");
            return;
        }
        answer("213 ");
        number(f.size);
        append("\r\n");
        return;
    }
    if (eq70(verb, "EPSV") && eq70(tail, "ALL"))
    {
        answer("200 EPSV supported\r\n");
        return;
    }
    if ((eq70(verb, "EPSV") && (!*tail || eq70(tail, "1"))) || (eq70(verb, "PASV") && !*tail))
    {
        data_reset();
        passive = RedeSocketListen((uint16_t)passport);
        if (passive <= 0)
        {
            answer("425 Passive port unavailable\r\n");
            return;
        }
        if (eq70(verb, "PASV"))
        {
            answer("227 Entering Passive Mode (");
            for (unsigned i = 0; i < 4; i++)
            {
                number((advertised >> (24 - i * 8)) & 255);
                append(",");
            }
            number(passport >> 8);
            append(",");
            number(passport & 255);
            append(")\r\n");
        }
        else
        {
            answer("229 Entering Extended Passive Mode (|||");
            number(passport);
            append("|)\r\n");
        }
        deadline = now70() + 3000;
        return;
    }
    if (eq70(verb, "NLST") || eq70(verb, "LIST") || eq70(verb, "RETR") || eq70(verb, "STOR"))
    {
        if (passive <= 0 && data <= 0)
        {
            answer("425 Use EPSV or PASV first\r\n");
            return;
        }
        if (eq70(verb, "STOR"))
        {
            if (!binary_mode)
            {
                answer("504 Use TYPE I for uploads\r\n");
                return;
            }
            if (!file_path72(root, tail, path))
            {
                answer("550 Invalid short filename\r\n");
                return;
            }
            if (!fs72(R54_OPEN, path, 0, 0, 0, &f) || !fs72(R54_DIR, path, 0, 0, 0, &f))
            {
                answer("550 Target exists; no overwrite\r\n");
                return;
            }
            transfer = 3;
        }
        else if (eq70(verb, "RETR"))
        {
            if (!file_path72(root, tail, path) || fs72(R54_OPEN, path, 0, 0, 0, &f))
            {
                answer("550 File unavailable\r\n");
                return;
            }
            total = f.size;
            transfer = 2;
        }
        else
        {
            if (*tail && !eq70(tail, "/") && !eq70(tail, "."))
            {
                answer("550 Only shared root is available\r\n");
                return;
            }
            detailed = eq70(verb, "LIST");
            transfer = 1;
        }
        offset = 0;
        pending = 0;
        deadline = now70() + 3000;
        answer("150 Opening data connection\r\n");
        return;
    }
    if (eq70(verb, "CWD") && (eq70(tail, "/") || eq70(tail, ".")))
    {
        answer("250 Directory unchanged\r\n");
        return;
    }
    if (eq70(verb, "PORT") || eq70(verb, "EPRT"))
    {
        answer("502 Active mode disabled; use EPSV or PASV\r\n");
        return;
    }
    if (eq70(verb, "DELE") || eq70(verb, "MKD") || eq70(verb, "RMD"))
    {
        if (!file_path72(root, tail, path))
        {
            answer("550 Invalid short name\r\n");
            return;
        }
        unsigned op = eq70(verb, "DELE") ? R54_DELETE : eq70(verb, "MKD") ? R54_MKDIR : R54_RMDIR;
        if (fs72(op, path, 0, 0, 0, &f))
        {
            answer("550 Filesystem operation failed\r\n");
            return;
        }
        if (op == R54_MKDIR)
        {
            answer("257 \"");
            append(tail);
            append("\" created\r\n");
        }
        else
            answer("250 Operation complete\r\n");
        return;
    }
    answer("502 Command not implemented\r\n");
    (void)r;
}
int app_entry(rede_app70 *r)
{
    r->length = 0;
    r->status = APP70_RUNNING;
    if (r->op == APP70_STOP)
    {
        stop();
        return done70(r);
    }
    if (r->op == APP70_START)
    {
        stop();
        char *tail, *dir = token70(r->input, &tail);
        port = 2121;
        rede_request54 f;
        if (len70(dir) < 3 || !root72(dir, root) || !*root ||
            (*tail && !number70(tail, &port, 65534)) || port < 1024)
            return fail70(r, "Usage: FTPSRV C:\\SHARE [port 1024-65534]");
        if (fs72(R54_MOUNT, "", 0, 0, 0, &f))
            return fail70(r, "C: mount failed; use DISKINFO C:");
        if (!f.writable)
            return fail70(r, "C: is read-only; FTP server not started");
        if (fs72(R54_DIR, root, 0, 0, 0, &f))
            return fail70(r, "Shared directory unavailable");
        passport = port + 1;
        phase = 1;
        advertised = 0;
        out70(r, "Read/write FTP server; new files only; plaintext credentials. User: rede.\n");
    }
    if (phase == 1)
    {
        if (r->op == APP70_INPUT)
        {
            unsigned n = len70(r->input);
            int valid = n >= 8 && n < sizeof password;
            for (unsigned i = 0; i < n; i++)
                if ((uint8_t)r->input[i] < 33 || (uint8_t)r->input[i] > 126)
                    valid = 0;
            if (!valid)
                out70(r, "Use 8-63 printable non-space characters.\n");
            else
            {
                for (unsigned i = 0; i <= n; i++)
                    password[i] = r->input[i];
                rede_net70 info = {0};
                if (RedeNetInfo(&info) || !info.ip)
                {
                    stop();
                    return fail70(r, "Network address unavailable");
                }
                advertised = info.ip;
                listener = RedeSocketListen((uint16_t)port);
                if (listener <= 0)
                {
                    stop();
                    return fail70(r, "Listen failed; DHCP ready?");
                }
                phase = 2;
                out70(r, "FTP listening on port ");
                num70(r, port);
                out70(r, "; EPSV port ");
                num70(r, passport);
                out70(r, ". ESC stops server.\n");
            }
        }
        if (phase == 1)
        {
            prompt70(r, "Server password: ", 1);
            return 0;
        }
    }
    if (phase == 2)
    {
        ctrl = RedeSocketAccept(listener, &peer, 0);
        if (ctrl == N70_AGAIN)
        {
            ctrl = 0;
            return 0;
        }
        if (ctrl <= 0)
        {
            stop();
            return fail70(r, "Listener failed");
        }
        phase = 3;
        answer("220 ReactOS DE FTP Stage 116 (read/write)\r\n");
        out70(r, "Client connected: ");
        ip70(r, peer);
        out70(r, "\n");
        deadline = now70() + 6000;
    }
    if (queued)
    {
        int n = RedeSocketSend(ctrl, tx, queued);
        if (n == (int)queued)
        {
            queued = 0;
            wipe70(tx, sizeof tx);
        }
        else if (n != N70_AGAIN)
        {
            client_reset();
            phase = 2;
            return 0;
        }
        else
            return 0;
    }
    if (phase == 4)
    {
        if (due70(now70(), deadline))
        {
            client_reset();
            phase = 2;
            return 0;
        }
        int st = RedeSocketStatus(ctrl);
        if (st == WS_ESTABLISHED || st == WS_CLOSE_WAIT)
        {
            int n = RedeSocketShutdown(ctrl);
            if (n == N70_AGAIN)
                return 0;
        }
        else if (st == WS_FIN_WAIT1 || st == WS_FIN_WAIT2 || st == WS_LAST_ACK || st == WS_CLOSING)
        {
            if (!due70(now70(), deadline))
                return 0;
        }
        else
        {
            client_reset();
            phase = 2;
        }
        return 0;
    }
    if (passive > 0 && data <= 0)
    {
        uint32_t ip;
        int h = RedeSocketAccept(passive, &ip, 0);
        if (h > 0)
        {
            if (ip != peer)
                RedeSocketRelease(h);
            else
            {
                data = h;
                release(&passive);
            }
        }
        else if (h != N70_AGAIN)
        {
            data_reset();
            answer("425 Passive listener failed\r\n");
            return 0;
        }
    }
    if (transfer == 3 && data > 0)
    {
        rede_request54 f;
        if (!closing)
        {
            if (!upload_created)
            {
                if (fs72(R54_CREATE, path, 0, 0, 0, &f))
                {
                    data_reset();
                    answer("550 Cannot create new file\r\n");
                    return 0;
                }
                upload_created = 1;
            }
            int n = RedeSocketRecv(data, payload, sizeof payload);
            if (n > 0)
            {
                if ((unsigned)n > sizeof payload || offset > 0xffffffffu - (unsigned)n ||
                    fs72(R54_EXTEND, path, offset, payload, (unsigned)n, &f) ||
                    f.result != (unsigned)n)
                {
                    data_reset();
                    answer("452 Write failed; check disk\r\n");
                    return 0;
                }
                offset += (unsigned)n;
                deadline = now70() + 3000;
                return 0;
            }
            if (n == 0)
            {
                if (RedeSocketStatus(data) != WS_CLOSE_WAIT)
                {
                    data_reset();
                    answer("426 Upload disconnected\r\n");
                    return 0;
                }
                closing = 1;
            }
            else if (n != N70_AGAIN)
            {
                data_reset();
                answer("426 Upload receive failed\r\n");
                return 0;
            }
        }
        if (closing)
        {
            int st = RedeSocketStatus(data);
            if (st == WS_CLOSE_WAIT)
            {
                int n = RedeSocketShutdown(data);
                if (n && n != N70_AGAIN)
                {
                    data_reset();
                    answer("426 Upload close failed\r\n");
                    return 0;
                }
            }
            else if (st == WS_CLOSED || st == WS_TIME_WAIT)
            {
                upload_created = 0;
                data_reset();
                answer("226 Transfer complete\r\n");
                deadline = now70() + 6000;
                return 0;
            }
            else if (st != WS_LAST_ACK)
            {
                data_reset();
                answer("426 Upload connection failed\r\n");
                return 0;
            }
        }
    }
    else if (transfer && data > 0)
    {
        rede_request54 f;
        if (!pending && !closing)
        {
            if (transfer == 1)
            {
                rede_dirent54 e;
                if (fs72(R54_LIST, root, offset, &e, 1, &f))
                {
                    data_reset();
                    answer("451 Directory read failed\r\n");
                    return 0;
                }
                if (f.result)
                {
                    offset++;
                    pending = list_line(&e, detailed);
                    if (!pending)
                        return 0;
                }
                else
                    closing = 1;
            }
            else if (offset < total)
            {
                unsigned n = total - offset;
                if (n > sizeof payload)
                    n = sizeof payload;
                if (fs72(R54_READ, path, offset, payload, n, &f) || f.result != n)
                {
                    data_reset();
                    answer("451 File read failed\r\n");
                    return 0;
                }
                pending = n;
                offset += n;
            }
            else
                closing = 1;
        }
        if (pending)
        {
            int n = RedeSocketSend(data, payload, pending);
            if (n == (int)pending)
            {
                pending = 0;
                deadline = now70() + 3000;
            }
            else if (n != N70_AGAIN)
            {
                data_reset();
                answer("426 Data send failed\r\n");
                return 0;
            }
        }
        else if (closing)
        {
            int st = RedeSocketStatus(data);
            if (st == WS_ESTABLISHED || st == WS_CLOSE_WAIT)
            {
                int n = RedeSocketShutdown(data);
                if (n && n != N70_AGAIN)
                {
                    data_reset();
                    answer("426 Data close failed\r\n");
                    return 0;
                }
            }
            else if (st == WS_TIME_WAIT || st == WS_CLOSED)
            {
                data_reset();
                answer("226 Transfer complete\r\n");
                deadline = now70() + 6000;
                return 0;
            }
            else if (st == WS_ERROR || st < 0)
            {
                data_reset();
                answer("426 Data connection failed\r\n");
                return 0;
            }
        }
    }
    if (due70(now70(), deadline))
    {
        if (transfer || passive > 0 || data > 0)
        {
            data_reset();
            answer("426 Data timeout\r\n");
            deadline = now70() + 6000;
        }
        else
        {
            client_reset();
            phase = 2;
        }
        return 0;
    }
    if (rxi == rxn)
    {
        int n = RedeSocketRecv(ctrl, rx, sizeof rx);
        if (n == N70_AGAIN)
            return 0;
        if (n <= 0)
        {
            client_reset();
            phase = 2;
            return 0;
        }
        rxn = (unsigned)n;
        rxi = 0;
    }
    while (rxi < rxn)
    {
        unsigned c = rx[rxi];
        rx[rxi++] = 0;
        if (c == 13)
            continue;
        if (c == 10)
        {
            line[used] = 0;
            cmd(r);
            wipe70(line, sizeof line);
            used = 0;
            deadline = now70() + (transfer || passive > 0 ? 3000 : 6000);
            break;
        }
        if (c < 32 || c > 126 || used >= sizeof line - 1)
        {
            client_reset();
            phase = 2;
            return 0;
        }
        line[used++] = (char)c;
    }
    return 0;
}
