#include "files.h"
#include "ftp.h"
/* Interactive FTP control and passive binary transfers. */
static char login127[33];
static int ctrl, data, phase, multi, action;
static uint32_t peer, port, limit;
static char line[256], tx[512], listing[512];
static unsigned used, queued, listing_n;
static int data_done, final_done, created, preliminary;
static char local[256], remote[128];
static uint32_t offset, total;
static unsigned pending;
static void stop(void)
{
    if (ctrl > 0)
        RedeSocketRelease(ctrl);
    if (data > 0)
        RedeSocketRelease(data);
    RedeDnsCancel();
    ctrl = data = phase = multi = action = 0;
    used = queued = listing_n = pending = 0;
    created = preliminary = 0;
    wipe70(tx, sizeof tx);
    wipe70(login127, sizeof login127);
}
static int queue(const char *verb, const char *arg)
{
    if (queued)
        return 0;
    unsigned n = 0;
    int credential = eq70(verb, "USER") || eq70(verb, "PASS");
    while (*verb)
        tx[n++] = *verb++;
    if (arg)
    {
        tx[n++] = ' ';
        while (*arg)
        {
            unsigned c = (uint8_t)*arg++;
            if (c >= 32 && c <= 126 && n < sizeof tx - 2)
                tx[n++] = (char)c;
            else if (credential && umlaut127(c) && n < sizeof tx - 3)
            {
                tx[n++] = (char)0xc3;
                tx[n++] = (char)(c - 0x40);
            }
            else
            {
                wipe70(tx, sizeof tx);
                return 0;
            }
        }
    }
    tx[n++] = 13;
    tx[n++] = 10;
    queued = n;
    return 1;
}
static int epsv(const char *s)
{
    while (*s && *s != '(')
        s++;
    if (!*s++)
        return 0;
    char d = *s++;
    if (!d || *s++ != d || *s++ != d)
        return 0;
    uint32_t p = 0;
    unsigned n = 0;
    while (*s >= '0' && *s <= '9')
    {
        if (++n > 5)
            return 0;
        p = p * 10 + (unsigned)(*s++ - '0');
    }
    return p && p <= 65535 && *s == d && s[1] == ')' ? (int)p : 0;
}
static int reply(rede_app70 *r, int code)
{
    if (code == 421)
    {
        stop();
        return fail70(r, "FTP server closed session");
    }
    if (phase == 4)
    {
        if (code == 220)
        {
            phase = 5;
            if (*login127)
            {
                if (queue("USER", login127))
                {
                    phase = 6;
                    limit = now70() + 3000;
                }
                wipe70(login127, sizeof login127);
            }
        }
        else if (code >= 400)
        {
            stop();
            return fail70(r, "FTP greeting rejected");
        }
    }
    else if (phase == 6)
    {
        if (code == 331)
            phase = 7;
        else if (code >= 200)
            phase = 5;
    }
    else if (phase == 8 && code >= 200)
        phase = 5;
    else if (phase == 14 && code >= 200)
    {
        if (code == 200 && queue("EPSV", 0))
            phase = 10;
        else
        {
            phase = 5;
            out70(r, "Binary mode rejected.\n");
        }
    }
    else if (phase == 10 && code >= 200)
    {
        if (code != 229)
        {
            phase = 5;
            out70(r, "EPSV not supported.\n");
        }
        else
        {
            int p = epsv(line);
            if (!p || (data = RedeSocketConnect(peer, (uint16_t)p, 0)) <= 0)
            {
                phase = 5;
                out70(r, p ? socket_error127(data) : "Invalid EPSV port");
                out70(r, "\n");
            }
            else
            {
                phase = 11;
                limit = now70() + 1500;
            }
        }
    }
    else if (phase == 12)
    {
        if (code >= 400)
        {
            if (created)
                out70(r, "Incomplete local file retained.\n");
            if (data > 0)
                RedeSocketRelease(data);
            data = 0;
            phase = 5;
        }
        else if (code >= 200)
            final_done = 1;
        else if (code == 125 || code == 150)
            preliminary = 1;
    }
    else if (phase == 13 && code >= 200)
    {
        stop();
        return done70(r);
    }
    return 0;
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
        char *host;
        if (!ftp_args127(r->input, &host, &port, login127))
            return fail70(
                r, "Usage: FTP host [port] | FTP [user@]host:port | FTP ftp://user@host:port");
        out70(
            r,
            "FTP is unencrypted. Commands: user, pwd, cd, binary, ls, get, put, quit. Local files: C: root, 8.3.\n");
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
        ctrl = RedeSocketConnect(peer, (uint16_t)port, 0);
        if (ctrl <= 0)
        {
            int rc = ctrl;
            stop();
            return fail70(r, socket_error127(rc));
        }
        phase = 3;
        limit = now70() + 1500;
    }
    if (phase == 3)
    {
        int st = RedeSocketStatus(ctrl);
        if (st == WS_ESTABLISHED)
        {
            phase = 4;
            limit = now70() + 3000;
        }
        else if (st != WS_CONNECTING || due70(now70(), limit))
        {
            stop();
            return fail70(r, st == WS_CONNECTING ? "FTP connect timeout (no TCP handshake)"
                             : st < 0            ? socket_error127(st)
                                                 : "FTP TCP handshake failed or connection reset");
        }
        else
            return 0;
    }
    if (r->op == APP70_INPUT)
    {
        if (phase == 7)
        {
            if (queue("PASS", r->input))
            {
                phase = 8;
                limit = now70() + 3000;
            }
            else
                out70(r, "Invalid password characters.\n");
        }
        else if (phase == 5)
        {
            char *tail, *cmd = token70(r->input, &tail);
            if (eq70(cmd, "user") && *tail && queue("USER", tail))
                phase = 6;
            else if (eq70(cmd, "pwd") && !*tail && queue("PWD", 0))
                phase = 8;
            else if (eq70(cmd, "cd") && *tail && queue("CWD", tail))
                phase = 8;
            else if (eq70(cmd, "binary") && !*tail && queue("TYPE", "I"))
                phase = 8;
            else if (eq70(cmd, "ls") && !*tail && queue("EPSV", 0))
            {
                action = 0;
                phase = 10;
            }
            else if (eq70(cmd, "get") || eq70(cmd, "put"))
            {
                int put = eq70(cmd, "put");
                char *rest, *a = token70(tail, &rest), *b = token70(rest, &rest);
                if (!*b)
                    b = a;
                const char *loc = put ? a : b;
                const char *rem = put ? b : a;
                rede_request54 f;
                int valid = !*rest && *loc && *rem && len70(rem) < sizeof remote &&
                            file_path72("", loc, local);
                for (unsigned i = 0; valid && rem[i]; i++)
                    if ((uint8_t)rem[i] < 32 || (uint8_t)rem[i] > 126)
                        valid = 0;
                if (!valid || fs72(R54_MOUNT, "", 0, 0, 0, &f))
                    out70(r, "Invalid file name or C: unavailable.\n");
                else
                {
                    int exists = !fs72(R54_OPEN, local, 0, 0, 0, &f);
                    if ((put && !exists) || (!put && exists))
                        out70(r, put ? "Local file unavailable.\n"
                                     : "Local file already exists; no overwrite.\n");
                    else
                    {
                        total = put ? f.size : 0;
                        offset = 0;
                        for (unsigned i = 0; i <= len70(rem); i++)
                            remote[i] = rem[i];
                        action = put ? 2 : 1;
                        created = 0;
                        pending = 0;
                        if (queue("TYPE", "I"))
                            phase = 14;
                    }
                }
            }
            else if (eq70(cmd, "quit") && !*tail && queue("QUIT", 0))
                phase = 13;
            else
                out70(r, "Unsupported command or invalid argument.\n");
            limit = now70() + 3000;
        }
    }
    if (queued)
    {
        int n = RedeSocketSend(ctrl, tx, queued);
        if (n == (int)queued)
        {
            wipe70(tx, sizeof tx);
            queued = 0;
        }
        else if (n != N70_AGAIN)
        {
            stop();
            return fail70(r, "FTP send failed");
        }
    }
    if (phase == 11)
    {
        int st = RedeSocketStatus(data);
        if (st == WS_ESTABLISHED)
        {
            if (queue(action == 1 ? "RETR" : action == 2 ? "STOR" : "NLST", action ? remote : 0))
            {
                phase = 12;
                data_done = final_done = preliminary = 0;
                listing_n = 0;
                limit = now70() + 3000;
            }
        }
        else if (st != WS_CONNECTING || due70(now70(), limit))
        {
            RedeSocketRelease(data);
            data = 0;
            phase = 5;
            out70(r, "Data connect failed.\n");
        }
    }
    if (phase == 12 && preliminary && !data_done)
    {
        rede_request54 f;
        if (action == 1 && !created)
        {
            if (fs72(R54_CREATE, local, 0, 0, 0, &f))
            {
                stop();
                return fail70(r, "Could not create new local file");
            }
            created = 1;
        }
        if (action == 2)
        {
            if (!pending && offset < total)
            {
                unsigned n = total - offset;
                if (n > sizeof listing)
                    n = sizeof listing;
                if (fs72(R54_READ, local, offset, listing, n, &f) || f.result != n)
                {
                    stop();
                    return fail70(r, "Local read failed");
                }
                pending = n;
            }
            if (pending)
            {
                int n = RedeSocketSend(data, listing, pending);
                if (n == (int)pending)
                {
                    offset += pending;
                    pending = 0;
                    limit = now70() + 3000;
                }
                else if (n != N70_AGAIN)
                {
                    stop();
                    return fail70(r, "Upload failed");
                }
            }
            else if (offset == total)
            {
                int rc = RedeSocketShutdown(data);
                if (!rc)
                    data_done = 1;
                else if (rc != N70_AGAIN)
                {
                    stop();
                    return fail70(r, "Upload shutdown failed");
                }
            }
        }
        else
        {
            int n = RedeSocketRecv(data, listing, sizeof listing);
            if (n > 0)
            {
                listing_n = (unsigned)n;
                if (action == 1)
                {
                    if (offset > 0xffffffffu - (unsigned)n ||
                        fs72(R54_EXTEND, local, offset, listing, (unsigned)n, &f) ||
                        f.result != (unsigned)n)
                    {
                        stop();
                        return fail70(r, "Local write failed; incomplete file retained");
                    }
                    offset += (unsigned)n;
                }
                else
                    for (unsigned i = 0; i < listing_n; i++)
                    {
                        unsigned c = (uint8_t)listing[i];
                        if (c == 10 || c == 13 || (c >= 32 && c < 127))
                            bytes70(r, listing + i, 1);
                    }
                limit = now70() + 3000;
                return 0;
            }
            if (!n)
                data_done = 1;
            else if (n != N70_AGAIN)
            {
                stop();
                return fail70(r, "FTP data failed");
            }
        }
    }
    uint8_t b[512];
    int n = RedeSocketRecv(ctrl, b, sizeof b);
    if (n == 0)
    {
        int greeting = phase == 4;
        stop();
        return greeting ? fail70(r, "FTP connection closed before greeting") : done70(r);
    }
    if (n < 0 && n != N70_AGAIN)
    {
        stop();
        return fail70(r, "FTP receive failed");
    }
    for (int i = 0; i < n; i++)
    {
        unsigned c = b[i];
        if (c == 13)
            continue;
        if (c == 10)
        {
            line[used] = 0;
            out70(r, line);
            out70(r, "\n");
            int code = 0;
            if (used >= 4 && line[0] >= '1' && line[0] <= '5' && line[1] >= '0' && line[1] <= '9' &&
                line[2] >= '0' && line[2] <= '9')
            {
                code = (line[0] - '0') * 100 + (line[1] - '0') * 10 + line[2] - '0';
                if (line[3] == '-' && !multi)
                    multi = code;
                if (line[3] == ' ' && (!multi || multi == code))
                {
                    multi = 0;
                    reply(r, code);
                    if (!phase)
                        return 0;
                }
            }
            used = 0;
        }
        else if (c >= 32 && c < 127)
        {
            if (used >= sizeof line - 1)
            {
                stop();
                return fail70(r, "FTP reply too long");
            }
            line[used++] = (char)c;
        }
    } /* A passive download must acknowledge EOF before waiting for 226.
 * Otherwise two peers that wait for a graceful data close deadlock. */
    if (phase == 12 && data_done)
    {
        int st = RedeSocketStatus(data);
        if (st == WS_CLOSE_WAIT)
        {
            int rc = RedeSocketShutdown(data);
            if (rc != 0 && rc != N70_AGAIN)
            {
                stop();
                return fail70(r, "FTP data close failed");
            }
        }
        else if (st == WS_ERROR || st < 0)
        {
            stop();
            return fail70(r, "FTP data connection reset");
        }
        else if (final_done && (st == WS_CLOSED || st == WS_TIME_WAIT))
        {
            RedeSocketRelease(data);
            data = 0;
            phase = 5;
            if (action)
            {
                out70(r, "Transferred ");
                num70(r, offset);
                out70(r, " bytes.\n");
            }
            created = 0;
        }
    }
    if (phase != 5 && phase != 7 && due70(now70(), limit))
    {
        stop();
        return fail70(r, "FTP reply timeout");
    }
    if (phase == 5)
        prompt70(r, "ftp> ", 0);
    else if (phase == 7)
        prompt70(r, "Password: ", 1);
    return 0;
}
