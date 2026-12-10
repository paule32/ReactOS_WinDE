#include "files.h"
/* Single authenticated, read-only client. Explicit FAT32 root and passive
 * port; never accept an active-mode connection or a foreign data peer. */
static int listener, ctrl, passive, data, phase, auth, username, transfer, closing;
static uint32_t peer, port, passport, deadline, offset, total;
static char root[256], path[256], password[64], line[256];
static uint8_t tx[512], rx[512], payload[512];
static unsigned queued, used, rxn, rxi, pending;
static void release(int *h)
{
    if (*h > 0)
        RedeSocketRelease(*h);
    *h = 0;
}
static void data_reset(void)
{
    release(&data);
    release(&passive);
    transfer = closing = 0;
    pending = 0;
}
static void client_reset(void)
{
    data_reset();
    release(&ctrl);
    auth = username = 0;
    used = queued = rxn = rxi = 0;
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
    if (eq70(verb, "USER"))
    {
        auth = 0;
        username = eq70(tail, "rede");
        answer("331 Password required\r\n");
        return;
    }
    if (eq70(verb, "PASS"))
    {
        auth = username && same_password(tail);
        wipe70(line, sizeof line);
        answer(auth ? "230 Logged in\r\n" : "530 Login incorrect\r\n");
        return;
    }
    if (!auth)
    {
        answer("530 Login required\r\n");
        return;
    }
    if (eq70(verb, "SYST"))
    {
        answer("215 UNIX Type: L8\r\n");
        return;
    }
    if (eq70(verb, "FEAT"))
    {
        answer("211-Features\r\n EPSV\r\n211 End\r\n");
        return;
    }
    if (eq70(verb, "PWD"))
    {
        answer("257 \"/\"\r\n");
        return;
    }
    if (eq70(verb, "TYPE") && (eq70(tail, "I") || eq70(tail, "A")))
    {
        answer("200 Type set\r\n");
        return;
    }
    if (eq70(verb, "NOOP"))
    {
        answer("200 OK\r\n");
        return;
    }
    if (transfer)
    {
        answer("450 Transfer in progress\r\n");
        return;
    }
    if (eq70(verb, "EPSV") && !*tail)
    {
        data_reset();
        passive = RedeSocketListen((uint16_t)passport);
        if (passive <= 0)
        {
            answer("425 Passive port unavailable\r\n");
            return;
        }
        answer("229 Entering Extended Passive Mode (|||");
        number(passport);
        append("|)\r\n");
        deadline = now70() + 3000;
        return;
    }
    if (eq70(verb, "NLST") || eq70(verb, "LIST") || eq70(verb, "RETR"))
    {
        if (passive <= 0 && data <= 0)
        {
            answer("425 Use EPSV first\r\n");
            return;
        }
        if (eq70(verb, "RETR"))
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
            if (*tail)
            {
                answer("550 Only shared root is available\r\n");
                return;
            }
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
    answer("502 Command not implemented (read-only server)\r\n");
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
        if (!root72(dir, root) || !*root || (*tail && !number70(tail, &port, 65534)) || port < 1024)
            return fail70(r, "Usage: FTPSRV C:\\SHARE [port 1024-65534]");
        if (fs72(R54_MOUNT, "", 0, 0, 0, &f) || fs72(R54_DIR, root, 0, 0, 0, &f))
            return fail70(r, "Shared directory unavailable");
        passport = port + 1;
        phase = 1;
        out70(r, "Read-only FTP server; plaintext credentials. User: rede.\n");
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
        answer("220 ReactOS DE read-only FTP\r\n");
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
    if (transfer && data > 0)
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
                    pending = unpack72(e.name, (char *)payload);
                    payload[pending++] = 13;
                    payload[pending++] = 10;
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
        unsigned c = rx[rxi++];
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
