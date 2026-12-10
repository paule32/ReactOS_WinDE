#include "common.h"
static int sock, phase, mode, verb;
static uint32_t peer, port, deadline;
static uint8_t tx[512];
static unsigned used;
static void stop(void)
{
    if (sock > 0)
        RedeSocketRelease(sock);
    RedeDnsCancel();
    sock = phase = mode = verb = 0;
    used = 0;
}
static void decode(rede_app70 *r, uint8_t c)
{
    switch (mode)
    {
    case 0:
        if (c == 255)
            mode = 1;
        else if (c == 10 || c == 13 || c == 9 || (c >= 32 && c < 127))
            bytes70(r, &c, 1);
        break;
    case 1:
        if (c >= 251 && c <= 254)
        {
            verb = c;
            mode = 2;
        }
        else if (c == 250)
            mode = 3;
        else
            mode = 0;
        break;
    case 2:
        if ((verb == 251 || verb == 253) && used <= 509)
        {
            tx[used++] = 255;
            tx[used++] = (uint8_t)(verb == 251 ? 254 : 252);
            tx[used++] = c;
        }
        mode = 0;
        break;
    case 3:
        if (c == 255)
            mode = 4;
        break;
    case 4:
        mode = c == 240 ? 0 : 3;
        break;
    }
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
        char *tail, *host = token70(r->input, &tail);
        port = 23;
        if (*tail && !number70(tail, &port, 65535))
            return fail70(r, "Usage: TELNET host [port]");
        if (!*host || !port)
            return fail70(r, "Usage: TELNET host [port]");
        out70(r, "Telnet is unencrypted. /quit closes the session.\n");
        if (!parse_ip70(host, &peer))
        {
            if (RedeDnsStart(host))
                return fail70(r, "DNS unavailable");
            phase = 1;
            return 0;
        }
        phase = 2;
    }
    if (phase == 1)
    {
        int n = RedeDnsPoll(&peer);
        if (n == N70_AGAIN)
            return 0;
        if (n)
            return fail70(r, "DNS failed");
        phase = 2;
    }
    if (phase == 2)
    {
        sock = RedeSocketConnect(peer, (uint16_t)port, 0);
        if (sock <= 0)
        {
            int rc = sock;
            stop();
            return fail70(r, socket_error127(rc));
        }
        phase = 3;
        deadline = now70() + 1500;
    }
    if (phase == 3)
    {
        int st = RedeSocketStatus(sock);
        if (st == WS_ESTABLISHED)
        {
            phase = 4;
            out70(r, "Connected. Line mode.\n");
        }
        else if (st != WS_CONNECTING || due70(now70(), deadline))
        {
            stop();
            return fail70(r, st == WS_CONNECTING ? "TCP connect timeout (no handshake)"
                             : st < 0            ? socket_error127(st)
                                                 : "TCP handshake failed or connection reset");
        }
        else
            return 0;
    }
    if (phase == 4)
    {
        if (r->op == APP70_INPUT)
        {
            if (eq70(r->input, "/quit"))
            {
                stop();
                return done70(r);
            }
            unsigned n = len70(r->input);
            if (used + n * 2 + 2 > sizeof tx)
                out70(r, "Send queue busy; retry.\n");
            else
            {
                for (unsigned i = 0; i < n; i++)
                {
                    uint8_t c = (uint8_t)r->input[i];
                    tx[used++] = c;
                    if (c == 255)
                        tx[used++] = c;
                }
                tx[used++] = 13;
                tx[used++] = 10;
            }
        }
        if (used)
        {
            int n = RedeSocketSend(sock, tx, used);
            if (n > 0)
            {
                for (unsigned i = (unsigned)n; i < used; i++)
                    tx[i - n] = tx[i];
                used -= (unsigned)n;
            }
            else if (n != N70_AGAIN)
            {
                stop();
                return fail70(r, "Send failed");
            }
        }
        if (used == 0)
        {
            uint8_t b[512];
            int n = RedeSocketRecv(sock, b, sizeof b);
            if (n > 0)
            {
                for (int i = 0; i < n; i++)
                    decode(r, b[i]);
            }
            else if (n == 0)
            {
                stop();
                out70(r, "Connection closed.\n");
                return done70(r);
            }
            else if (n != N70_AGAIN)
            {
                stop();
                return fail70(r, "Receive failed");
            }
        }
        prompt70(r, "telnet> ", 0);
    }
    return 0;
}
