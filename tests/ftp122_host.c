#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/userland/netapps/ftpsrv.c"
#include "share122_fatmock.h"
static share122_config draft, loaded;
static char buf[SHARE122_CAP], old_ini[SHARE122_CAP], filebuf[128];
static unsigned pending_clients[2], nextsock[2], reject_count;
static int data_state = WS_ESTABLISHED;
static char sent[4096];
static unsigned sent_len;
static const unsigned char *upload_bytes;
static unsigned upload_left;
uint32_t RedeGetDate(void)
{
    return 0x5d83;
}
uint32_t RedeNetCall(rede_net70 *r)
{
    r->result = 0;
    r->reserved[0] = N92_ACK0;
    r->reserved[1] = N92_ACK1;
    r->now = 100;
    if (r->op == N70_INFO)
    {
        r->mac[0] = 0x52;
        return 0;
    }
    if (r->op == N105_ADAPTERS)
    {
        rede_adapter105 a[2] = {{0}};
        for (unsigned i = 0; i < 2; i++)
        {
            a[i].index = i;
            a[i].status = N92_NIC_READY;
            a[i].state = 3;
            a[i].ip = 0x0a00020f + (i << 8);
        }
        memcpy(r->data, a, sizeof a);
        r->length = sizeof a;
        r->state = 0;
    }
    else if (r->op == N70_TCP_LISTEN)
        r->handle |= 0x101 + (r->port % 1024);
    else
        assert(0);
    return 0;
}
int RedeSocketRelease(int h)
{
    (void)h;
    return 0;
}
int RedeSocketAccept(int h, uint32_t *p, uint16_t *q)
{
    (void)q;
    unsigned a = ((unsigned)h >> 16) - 1;
    assert(a < 2);
    if (h == listeners[a].handle && pending_clients[a])
    {
        pending_clients[a]--;
        *p = 0x0a000202 + (a << 8);
        return FTP117_TAG(a) | ++nextsock[a];
    }
    return N70_AGAIN;
}
int RedeSocketSend(int h, const void *p, uint32_t n)
{
    if (n >= 3 && !memcmp(p, "421", 3))
        reject_count++;
    if (h == 0x100f0)
    {
        assert(sent_len + n < sizeof sent);
        memcpy(sent + sent_len, p, n);
        sent_len += n;
        sent[sent_len] = 0;
    }
    return n;
}
int RedeSocketRecv(int h, void *p, uint32_t n)
{
    if (h != 0x100f0 || !upload_bytes)
        return N70_AGAIN;
    if (!upload_left)
    {
        upload_bytes = 0;
        data_state = WS_CLOSE_WAIT;
        return 0;
    }
    if (n > 499)
        n = 499;
    if (n > upload_left)
        n = upload_left;
    memcpy(p, upload_bytes, n);
    upload_bytes += n;
    upload_left -= n;
    return (int)n;
}
int RedeSocketStatus(int h)
{
    return h == 0x100f0 ? data_state : WS_ESTABLISHED;
}
int RedeSocketShutdown(int h)
{
    (void)h;
    data_state = WS_CLOSED;
    return 0;
}
static void command(ftp117_session *s, const char *c, const char *expect)
{
    strcpy(s->line, c);
    command117(s);
    if (s->queued < strlen(expect) || memcmp(s->tx, expect, strlen(expect)))
    {
        fprintf(stderr, "%s expected %s got %.*s\n", c, expect, (int)s->queued, s->tx);
        abort();
    }
    s->queued = 0;
}
static void exact128(ftp117_session *s, const char *c, const char *expect)
{
    strcpy(s->line, c);
    command117(s);
    if (s->queued != strlen(expect) || memcmp(s->tx, expect, s->queued))
    {
        fprintf(stderr, "%s expected <%s> got <%.*s>\n", c, expect, (int)s->queued, s->tx);
        abort();
    }
    s->queued = 0;
}
static void listing128(ftp117_session *s, const char *cmd)
{
    s->data = 0x100f0;
    exact128(s, cmd, "150 Opening data connection\r\n");
    sent_len = 0;
    sent[0] = 0;
    data_state = WS_ESTABLISHED;
    for (int i = 0; i < 30 && s->transfer; i++)
        download117(s);
    assert(!s->transfer && s->queued == strlen("226 Transfer complete\r\n") &&
           !memcmp(s->tx, "226 Transfer complete\r\n", s->queued));
    s->queued = 0;
}
static void buffered_upload(ftp117_session *s)
{
    static unsigned char payload[2 * FTP_UPLOAD_BLOCK + 17];
    static char saved[sizeof payload + 1];
    const char *path = "SHARE      /000002     /UPLOAD  BIN";
    for (unsigned i = 0; i < sizeof payload; i++)
        payload[i] = (unsigned char)(i ^ (i >> 8));

    command(s, "TYPE I", "200");
    s->data = 0x100f0;
    data_state = WS_ESTABLISHED;
    command(s, "STOR UPLOAD.BIN", "150");
    upload_bytes = payload;
    upload_left = sizeof payload;
    upload117(s);
    assert(s->upload_job == R54_FTP_CREATE370 && upload_left == sizeof payload);
    upload117(s);
    assert(!s->upload_created && !s->queued);
    for (unsigned i = 0; i < 50 && s->transfer; i++)
    {
        assert(mock_read122(path, saved, sizeof saved) == -1);
        upload117(s);
    }
    assert(!s->transfer && !memcmp(s->tx, "226", 3));
    assert(mock_read122(path, saved, sizeof saved) == sizeof payload);
    assert(!memcmp(saved, payload, sizeof payload));
    s->queued = 0;

    s->data = 0x100f0;
    data_state = WS_ESTABLISHED;
    command(s, "STOR UPLOAD.BIN", "150");
    upload_bytes = payload;
    upload_left = 17;
    mock_fail_next122(R54_EXTEND);
    for (unsigned i = 0; i < 20 && s->transfer; i++)
        upload117(s);
    assert(!s->transfer && !s->upload_created && !memcmp(s->tx, "452", 3));
    assert(mock_read122(path, saved, sizeof saved) == sizeof payload);
    assert(!memcmp(saved, payload, sizeof payload));
    s->queued = 0;

    s->data = 0x100f0;
    data_state = WS_ESTABLISHED;
    command(s, "STOR UPLOAD.BIN", "150");
    upload_bytes = payload;
    upload_left = 17;
    for (unsigned i = 0; i < 20 && s->upload_job != R54_FTP_APPEND370; i++)
        upload117(s);
    assert(s->upload_job == R54_FTP_APPEND370 && !s->offset);
    command(s, "ABOR", "226");
    assert(!s->transfer && !s->upload_job);
    assert(mock_read122(path, saved, sizeof saved) == sizeof payload);
    assert(!memcmp(saved, payload, sizeof payload));
    command(s, "DELE UPLOAD.BIN", "250");
}
static void protocol128(ftp117_session *a, ftp117_session *b)
{
    exact128(a, "SYST", "215 UNIX Type: L8\r\n");
    exact128(
        a, "FEAT",
        "211-Features\r\n EPSV\r\n PASV\r\n MLST type*;size*;perm*;\r\n SIZE\r\n UTF8\r\n211 End\r\n");
    exact128(a, "PWD", "257 \"/\" is the current directory.\r\n");
    exact128(a, "XPWD", "257 \"/\" is the current directory.\r\n");
    exact128(a, "MLST", "250-Listing\r\n type=dir;perm=elcmp; /\r\n250 End\r\n");
    exact128(a, "MLST OWN.TXT",
             "250-Listing\r\n type=file;size=5;perm=rwdf; /OWN.TXT\r\n250 End\r\n");
    exact128(a, "MLST /000001/PUB.TXT",
             "250-Listing\r\n type=file;size=6;perm=r; /public/PUB.TXT\r\n250 End\r\n");
    exact128(a, "MLST /000001", "250-Listing\r\n type=dir;perm=el; /public\r\n250 End\r\n");
    command(a, "MLST /../000003/SECRET.TXT", "550");
    command(a, "MLST /000003", "550");
    command(a, "MLST C:\\SHARE\\000003\\SECRET.TXT", "550");
    exact128(a, "OPTS MLST size;type;modify;perm;", "200 MLST OPTS type;size;perm;\r\n");
    exact128(a, "OPTS MLST type;", "200 MLST OPTS type;\r\n");
    exact128(a, "MLST OWN.TXT", "250-Listing\r\n type=file; /OWN.TXT\r\n250 End\r\n");
    exact128(b, "MLST SECRET.TXT",
             "250-Listing\r\n type=file;size=6;perm=rwdf; /SECRET.TXT\r\n250 End\r\n");
    exact128(
        a, "FEAT",
        "211-Features\r\n EPSV\r\n PASV\r\n MLST type*;size;perm;\r\n SIZE\r\n UTF8\r\n211 End\r\n");
    exact128(a, "OPTS MLST type", "501 Invalid MLST facts\r\n");
    assert(a->mls_facts == MLS128_TYPE);
    exact128(a, "OPTS MLST", "200 MLST OPTS\r\n");
    exact128(a, "MLST OWN.TXT", "250-Listing\r\n  /OWN.TXT\r\n250 End\r\n");
    exact128(a, "OPTS MLST type;size;perm;", "200 MLST OPTS type;size;perm;\r\n");
    command(a, "MKD /SUB/NEW", "257 \"/SUB/NEW\" created");
    command(a, "CWD /SUB/NEW", "250");
    exact128(a, "PWD", "257 \"/SUB/NEW\" is the current directory.\r\n");
    command(a, "CDUP", "250");
    command(a, "RMD NEW", "250");
    command(a, "CWD /", "250");
    command(a, "CWD /PUBLIC/SUB", "250");
    exact128(a, "PWD", "257 \"/public/SUB\" is the current directory.\r\n");
    command(a, "CWD /", "250");
    command(a, "MLSD", "425");
    listing128(a, "MLSD /");
    assert(strstr(sent, "type=dir;perm=el; public\r\n") &&
           strstr(sent, "type=file;size=5;perm=rwdf; OWN.TXT\r\n") && !strstr(sent, "SECRET") &&
           !strstr(sent, "000003"));
    listing128(a, "MLSD /000001");
    assert(strstr(sent, "type=file;size=6;perm=r; PUB.TXT\r\n") &&
           strstr(sent, "type=dir;perm=el; SUB\r\n") && !strstr(sent, "OWN.TXT"));
    listing128(a, "LIST -al /000001");
    assert(strstr(sent, "-r--r--r-- 1 rede rede 6 ") && strstr(sent, "PUB.TXT\r\n") &&
           !strstr(sent, "OWN.TXT"));
    listing128(a, "NLST /");
    assert(strstr(sent, "public\r\n") && strstr(sent, "OWN.TXT\r\n"));
    a->data = 0x100f0;
    command(a, "MLSD /000003", "550");
    data_reset117(a);
    a->data = 0x100f0;
    command(a, "MLSD OWN.TXT", "550");
    data_reset117(a);
    command(a, "TYPE A N", "200");
    assert(!a->binary);
    command(a, "TYPE L 8", "200");
    assert(a->binary);
    command(a, "MODE S", "200");
    command(a, "STRU F", "200");
    exact128(a, "PASV", "227 Entering Passive Mode (10,0,2,15,8,74)\r\n");
    pasv_ip128 = 0x7f000001;
    exact128(a, "PASV", "227 Entering Passive Mode (127,0,0,1,8,74)\r\n");
    pasv_ip128 = 0;
    exact128(a, "EPSV 2", "522 Network protocol not supported, use (1)\r\n");
    exact128(a, "EPSV", "229 Entering Extended Passive Mode (|||2122|)\r\n");
    command(a, "EPSV ALL", "200");
    command(a, "PASV", "501");
    command(a, "EPSV 1", "229");
    data_reset117(a);
    a->epsv_only = 0;
    command(a, "MDTM OWN.TXT", "502"); /* No UTC timestamp in current FAT ABI. */
    puts(
        "Stage128: exact PWD/XPWD/MKD, SYST, FEAT, per-session OPTS, MLST/MLSD/LIST/NLST, public/private metadata, PASV override, EPSV, UTC timestamps not falsely advertised: OK");
}
static void record(share122_config *c, const char *name, const char *pass, int blocked)
{
    share122_user *u = &c->users[c->count++];
    memset(u, 0, sizeof *u);
    u->id = c->next++;
    strcpy(u->user, name);
    strcpy(u->pass, pass);
    u->blocked = (unsigned)blocked;
}
static void config_test(void)
{
    mock_init122();
    assert(load122(&draft, buf) == 0 && draft.port == 2121 && draft.next == 2 &&
           !strcmp(draft.root, "C:\\SHARE\\"));
    assert(!username122("has space") && !username122("special_1") && !username122("x/y") &&
           !username122(""));
    assert(username122("M\xfc"
                       "ller"));
    char longname[34];
    memset(longname, 'A', 33);
    longname[33] = 0;
    assert(!username122(longname));
    longname[32] = 0;
    assert(username122(longname));
    uint8_t salt[16], hash[32], expected[32];
    for (unsigned i = 0; i < 16; i++)
        salt[i] = (uint8_t)i;
    derive122("password", salt, hash);
    assert(unhex122(expected, 32,
                    "8aa525562c683884f95cf311087c693c03164191c5e7e482cc004297bf813e10") &&
           !memcmp(hash, expected, 32));
    record(&draft, "Alice", " alice pass ", 0);
    strcpy(draft.users[0].first, "Alice");
    strcpy(draft.users[0].last, "Test Name");
    record(&draft,
           "M\xfc"
           "ller",
           "geheim\xfc", 0);
    record(&draft, "Blocked", "blockedpass", 1);
    assert(valid122(&draft));
    strcpy(draft.users[2].user, "ALICE");
    assert(!valid122(&draft));
    strcpy(draft.users[2].user, "Blocked");
    draft.users[2].pass[0] = 0;
    assert(!valid122(&draft));
    strcpy(draft.users[2].pass, "blockedpass");
    assert(save122(&draft, buf));
    assert(mock_attr122(SHARE122_INI) & 2);
    assert(mock_dir122("SHARE      /000001     ") && mock_dir122("SHARE      /000002     ") &&
           mock_dir122("SHARE      /000003     ") && mock_dir122("SHARE      /000004     "));
    assert(mock_read122(SHARE122_INI, old_ini, sizeof old_ini) > 0);
    assert(strstr(old_ini, "[Public]\r\nID=000001\r\nReadOnly=1\r\nPath=C:\\SHARE\\000001\\") &&
           strstr(old_ini, "[User000002]") && strstr(old_ini, "Path=C:\\SHARE\\000002\\") &&
           strstr(old_ini, "Blocked=1"));
    assert(!strstr(old_ini, " alice pass ") && !strstr(old_ini, "blockedpass") &&
           !strstr(old_ini, "Password="));
    assert(load122(&loaded, buf) == 1 && loaded.count == 3 && loaded.next == 5 &&
           loaded.users[0].sealed && !loaded.users[0].pass[0] &&
           checkpass122(&loaded.users[0], " alice pass ") &&
           !checkpass122(&loaded.users[0], "alice pass"));
    assert(find122(&loaded, "M\xdc"
                            "LLER") == 1 &&
           loaded.users[2].blocked);
    /* A failed open of an existing INI is not treated as a first boot. */
    mock_fail_next122(R54_OPEN);
    assert(load122(&loaded, buf) == -1);
    assert(load122(&loaded, buf) == 1);
    /* Failed staged write leaves the old config intact and removes temp. */
    loaded.port = 21;
    mock_fail_next122(R54_EXTEND);
    assert(!save122(&loaded, buf));
    assert(mock_read122(SHARE122_INI, buf, sizeof buf) > 0 && !strcmp(buf, old_ini));
    assert(mock_attr122(SHARE122_TMP) < 0);
    loaded.port = 2121;
    strcpy(loaded.users[0].first, "Updated");
    assert(save122(&loaded, buf));
    assert(mock_attr122(SHARE122_INI) & 2);
    assert(load122(&loaded, buf) == 1 && !strcmp(loaded.users[0].first, "Updated"));
    /* Parser rejects tampered paths, duplicate keys and embedded controls. */
    strcpy(buf, old_ini);
    char *p = strstr(buf, "000002\\");
    assert(p);
    p[5] = '3';
    assert(!decode122(&loaded, buf));
    strcpy(buf, old_ini);
    p = strstr(buf, "ReadOnly=1");
    p[9] = '0';
    assert(!decode122(&loaded, buf));
    strcpy(buf, old_ini);
    p = strstr(buf, "NextID=5");
    assert(p);
    p[7] = '2';
    assert(!decode122(&loaded, buf));
    puts(
        "Stage122: INI, PBKDF2 vector, hidden attribute, default settings, malformed and unreadable config, staged save failure: OK");
}
static void login(ftp117_session *s, const char *user, const char *pass)
{
    char cmd[128];
    snprintf(cmd, sizeof cmd, "USER %s", user);
    command(s, cmd, "331");
    snprintf(cmd, sizeof cmd, "PASS %s", pass);
    command(s, cmd, "230");
    assert(s->auth);
}
static void server_test(void)
{
    assert(mock_file122("SHARE      /000001     /PUB     TXT", "public"));
    assert(mock_mkdir122("SHARE      /000001     /SUB        "));
    assert(mock_file122("SHARE      /000002     /OWN     TXT", "alice"));
    assert(mock_mkdir122("SHARE      /000002     /SUB        "));
    assert(mock_file122("SHARE      /000003     /SECRET  TXT", "muller"));
    rede_app70 req = {0};
    req.op = APP70_START;
    strcpy(req.input, "/config");
    app_entry(&req);
    assert(req.status == APP70_BACKGROUND && listeners[0].handle && listeners[1].handle);
    assert(passive_base122() == 2122);
    pending_clients[0] = pending_clients[1] = 16;
    for (int i = 0; i < 16; i++)
        server_tick117();
    assert(active117() == 32);
    for (unsigned i = 0; i < 32; i++)
        assert(clients[i].passport == 2122 + i);
    pending_clients[0] = 1;
    server_tick117();
    assert(active117() == 32 && reject_count == 1);
    ftp117_session *a = &clients[0], *b = &clients[1], *c = &clients[2];
    command(a, "PWD", "530");
    command(a, "MLST /", "530");
    command(a, "MLSD /", "530");
    command(a, "OPTS UTF8 ON", "200");
    login(a, "Alice", " alice pass ");
    login(b,
          "M\xc3\xbc"
          "ller",
          "geheim\xc3\xbc");
    command(c, "USER Blocked", "331");
    command(c, "PASS blockedpass", "530");
    assert(!c->auth);
    command(c, "USER Unknown", "331");
    command(c, "PASS password", "530");
    assert(!c->auth);
    assert(!strcmp(a->home, "SHARE      /000002     ") &&
           !strcmp(b->home, "SHARE      /000003     "));
    buffered_upload(a);
    protocol128(a, b);
    command(a, "PWD", "257 \"/\"");
    command(a, "CWD SUB", "250");
    command(a, "PWD", "257 \"/SUB\"");
    command(a, "CWD ../../..", "250");
    assert(!strcmp(a->cwd, a->home));
    command(a, "CWD ../000003", "550");
    command(a, "SIZE /../000003/SECRET.TXT", "550");
    command(a, "SIZE C:\\SHARE\\000003\\SECRET.TXT", "550");
    command(a, "RNFR /000003/SECRET.TXT", "550");
    command(a, "DELE /../000003/SECRET.TXT", "550");
    command(b, "SIZE /SECRET.TXT", "213 6");
    command(a, "CWD /000001", "250");
    command(a, "PWD", "257 \"/public\"");
    command(a, "SIZE PUB.TXT", "213 6");
    command(a, "DELE PUB.TXT", "550");
    command(a, "MKD NEW", "550");
    command(a, "RMD SUB", "550");
    command(a, "RNFR PUB.TXT", "550");
    command(a, "TYPE I", "200");
    a->data = 0x100f0;
    command(a, "STOR PUB.TXT", "550");
    command(a, "STOR /PUBLIC/NEW.TXT", "550");
    command(a, "RETR PUB.TXT", "150");
    sent_len = 0;
    data_state = WS_ESTABLISHED;
    download117(a);
    download117(a);
    download117(a);
    assert(!strcmp(sent, "public") && !a->transfer);
    a->queued = 0;
    command(a, "CDUP", "250");
    assert(!strcmp(a->cwd, a->home));
    command(a, "RNFR OWN.TXT", "350");
    command(a, "RNTO /000001/MOVE.TXT", "550");
    assert(mock_read122("SHARE      /000002     /OWN     TXT", filebuf, sizeof filebuf) == 5 &&
           !strcmp(filebuf, "alice"));
    command(a, "RNFR OWN.TXT", "350");
    command(a, "RNTO RENAMED.TXT", "250");
    assert(mock_read122("SHARE      /000002     /RENAMED TXT", filebuf, sizeof filebuf) == 5);
    a->data = 0x100f0;
    command(a, "NLST", "150");
    sent_len = 0;
    data_state = WS_ESTABLISHED;
    for (int i = 0; i < 10 && a->transfer; i++)
        download117(a);
    assert(strstr(sent, "public\r\n") && strstr(sent, "RENAMED.TXT\r\n") &&
           !strstr(sent, "000003") && !strstr(sent, "SECRET"));
    a->queued = 0;
    assert(mock_read122("SHARE      /000001     /PUB     TXT", filebuf, sizeof filebuf) == 6 &&
           !strcmp(filebuf, "public"));
    assert(mock_read122("SHARE      /000003     /SECRET  TXT", filebuf, sizeof filebuf) == 6 &&
           !strcmp(filebuf, "muller"));
    req.op = APP70_STATUS;
    app_entry(&req);
    assert(req.status == APP70_BACKGROUND);
    req.op = APP70_STOP;
    app_entry(&req);
    assert(req.status == APP70_DONE && !active117());
    req.op = APP70_START;
    strcpy(req.input, "/config /pasv:127.0.0.1");
    app_entry(&req);
    assert(req.status == APP70_BACKGROUND && pasv_ip128 == 0x7f000001 &&
           strstr((char *)req.output, "PASV advertised: 127.0.0.1"));
    req.op = APP70_STOP;
    app_entry(&req);
    assert(req.status == APP70_DONE && !pasv_ip128);
    req.op = APP70_START;
    strcpy(req.input, "/config /pasv:0.0.0.0");
    app_entry(&req);
    assert(req.status == APP70_FAILED);
    req.op = APP70_STOP;
    app_entry(&req);
    port = 21;
    assert(passive_base122() == 49152);
    port = 65535;
    assert(passive_base122() == 49152);
    puts(
        "Stage122: actual FTP commands, 32 clients, 33rd rejected, per-user roots, UTF8 credentials, blocked account, public read-only, rename and stop: OK");
}
static void nat_config129(void)
{
    /* A Stage 128 INI with no NAT fields still loads with the original defaults. */
    strcpy(buf, old_ini);
    char *p = strstr(buf, "PASVAddress="), *end = strstr(buf, "\r\n\r\n[Public]");
    assert(p && end && p < end);
    memmove(p, end + 2, strlen(end + 2) + 1);
    assert(decode122(&loaded, buf) && loaded.count == 3 && loaded.next == 5 &&
           loaded.users[0].sealed && checkpass122(&loaded.users[0], " alice pass ") &&
           loaded.nat_mode == 0 && loaded.pasv_ip == 0x7f000001u &&
           passive_start129(&loaded) == 2122 && passive_end129(&loaded) == 2153 &&
           loaded.data_timeout == 60);
    /* The new block is all-or-none; missing, duplicate and invalid fields fail. */
    strcpy(buf, old_ini);
    p = strstr(buf, "NATMode=");
    end = strstr(p, "\r\n");
    assert(p && end);
    memmove(p, end + 2, strlen(end + 2) + 1);
    assert(!decode122(&loaded, buf));
    strcpy(buf, old_ini);
    p = strstr(buf, "NATMode=0");
    assert(p);
    p[8] = '2';
    assert(!decode122(&loaded, buf));
    strcpy(buf, old_ini);
    p = strstr(buf, "DataTimeout=60");
    assert(p);
    p[12] = '0';
    p[13] = '0';
    assert(!decode122(&loaded, buf));
    assert(load122(&loaded, buf) == 1);
    loaded.passive_start = 30000;
    loaded.passive_end = 30063;
    loaded.nat_mode = 1;
    loaded.pasv_ip = 0xc0a80a0au;
    loaded.data_timeout = 25;
    assert(valid122(&loaded));
    loaded.passive_end = 30030;
    assert(!valid122(&loaded));
    loaded.passive_end = 30063;
    loaded.port = 30001;
    assert(!valid122(&loaded));
    loaded.port = 2121;
    loaded.pasv_ip = 0;
    assert(!valid122(&loaded));
    loaded.pasv_ip = 0xe0000001u;
    assert(!valid122(&loaded));
    loaded.pasv_ip = 0xc0a80a0au;
    loaded.data_timeout = 3601;
    assert(!valid122(&loaded));
    loaded.data_timeout = 25;
    assert(save122(&loaded, buf) && load122(&loaded, buf) == 1 && loaded.passive_start == 30000 &&
           loaded.passive_end == 30063 && loaded.data_timeout == 25 && loaded.nat_mode == 1 &&
           loaded.pasv_ip == 0xc0a80a0au && mock_attr122(SHARE122_INI) & 2);
    rede_app70 req = {0};
    req.op = APP70_START;
    strcpy(req.input, "/config");
    app_entry(&req);
    assert(req.status == APP70_BACKGROUND && pasv_ip128 == 0xc0a80a0au &&
           FTP117_DATA_IDLE == 2500 && passive_base122() == 30000 && passive_limit129() == 30063);
    assert(strstr((char *)req.output, "Passive ports: 30000-30063") &&
           strstr((char *)req.output, "Data timeout (seconds): 25") &&
           strstr((char *)req.output, "NAT mode: on") &&
           strstr((char *)req.output, "PASV advertised: 192.168.10.10"));
    /* The larger range is partitioned into disjoint lanes. Both halves are used. */
    for (unsigned t = 0; t < 2; t++)
    {
        tick = t;
        for (unsigned i = 0; i < 32; i++)
            assert(passive_slot129(i) == 30000 + 32 * t + i);
    }
    pending_clients[0] = 1;
    server_tick117();
    ftp117_session *a = &clients[0];
    assert(a->ctrl && a->passport >= 30000 && a->passport <= 30063);
    login(a, "Alice", " alice pass ");
    char expect[128];
    snprintf(expect, sizeof expect, "227 Entering Passive Mode (192,168,10,10,%u,%u)\r\n",
             a->passport >> 8, a->passport & 255);
    exact128(a, "PASV", expect);
    command(a, "MLSD", "150");
    /* Before connection expiry: control remains alive and listener still exists. */
    a->deadline = tick + FTP117_DATA_IDLE;
    tick = a->deadline - 1;
    client_step117(a);
    assert(a->passive && a->transfer);
    tick++;
    client_step117(a);
    assert(!a->passive && !a->data && !a->transfer && a->ctrl);
    command(a, "PWD", "257");
    /* CLI override remains available even when a persistent NAT address exists. */
    req.op = APP70_STOP;
    app_entry(&req);
    req.op = APP70_START;
    strcpy(req.input, "/config /pasv:127.0.0.1");
    app_entry(&req);
    assert(req.status == APP70_BACKGROUND && pasv_ip128 == 0x7f000001u);
    req.op = APP70_STOP;
    app_entry(&req);
    assert(load122(&loaded, buf) == 1 && loaded.pasv_ip == 0xc0a80a0au);
    loaded.nat_mode = 0;
    assert(save122(&loaded, buf));
    req.op = APP70_START;
    strcpy(req.input, "/config");
    app_entry(&req);
    assert(req.status == APP70_BACKGROUND && !pasv_ip128);
    req.op = APP70_STOP;
    app_entry(&req);
    puts(
        "Stage129: legacy INI, validation, persistent NAT, wider port lanes, timeout and CLI override OK");
}
int main(void)
{
    config_test();
    server_test();
    nat_config129();
    return 0;
}
