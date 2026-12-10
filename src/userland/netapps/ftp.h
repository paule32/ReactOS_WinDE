#ifndef REDE_FTP127_H
#define REDE_FTP127_H
#include "common.h"
/* DOS supplies CP1252 bytes internally. Only the seven German letters are
 * supported in addition to ASCII by the current UI. Send them as UTF-8. */
static inline int umlaut127(unsigned c)
{
    return c == 0xe4 || c == 0xf6 || c == 0xfc || c == 0xc4 || c == 0xd6 || c == 0xdc || c == 0xdf;
}
static inline int user127(unsigned c)
{
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           umlaut127(c);
}
/* Parse only the host/port/user forms, never URL passwords or paths.
 * Mutates the command line in place. Old FTP host [port] remains valid. */
static inline int ftp_args127(char *input, char **host, uint32_t *port, char user[33])
{
    char *tail, *s = token70(input, &tail);
    *port = 21;
    user[0] = 0;
    if (len70(s) >= 6 && up70(s[0]) == 'F' && up70(s[1]) == 'T' && up70(s[2]) == 'P' &&
        s[3] == ':' && s[4] == '/' && s[5] == '/')
        s += 6;
    char *at = 0, *colon = 0;
    unsigned n = len70(s);
    if (n && s[n - 1] == '/')
        s[--n] = 0;
    for (char *p = s; *p; p++)
    {
        if (*p == '@')
        {
            if (at || colon)
                return 0;
            at = p;
        }
        else if (*p == ':')
        {
            if (colon)
                return 0;
            colon = p;
        }
        else if (*p == '/' || *p == '\\' || *p == '?' || *p == '#' || (uint8_t)*p < 32)
            return 0;
    }
    if (at)
    {
        unsigned k = 0;
        for (char *p = s; p < at; p++)
        {
            if (k == 32 || !user127((uint8_t)*p))
                return 0;
            user[k++] = *p;
        }
        if (!k)
            return 0;
        user[k] = 0;
        s = at + 1;
    }
    if (colon)
    {
        if (colon < s || *tail)
            return 0;
        *colon++ = 0;
        if (!number70(colon, port, 65535))
            return 0;
    }
    else if (*tail && !number70(tail, port, 65535))
        return 0;
    if (!*s || !*port || len70(s) > 253)
        return 0;
    for (char *p = s; *p; p++)
    {
        unsigned c = (uint8_t)*p;
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              c == '.' || c == '-'))
            return 0;
    }
    *host = s;
    return 1;
}
#endif
