#include "ping_api.h"
/* The executable owns argument parsing, defaults and help. The kernel
 * provides network services, asynchronous scheduling and console output. */
__attribute__((section(".text.entry"))) int ping_entry(const rede_ping_api *api, const char *arg)
{
    char host[REDE_PING_CAP];
    unsigned count = 4, n = 0;
    if (!api || api->magic != REDE_PING_ABI || !api->output || !api->start || !arg)
        return -1;
    while (*arg == ' ')
        arg++;
    if (arg[0] == '-' && (arg[1] == 'n' || arg[1] == 'N') && arg[2] == ' ')
    {
        arg += 3;
        while (*arg == ' ')
            arg++;
        count = 0;
        unsigned digits = 0;
        while (*arg >= '0' && *arg <= '9')
        {
            if (++digits > 3)
                goto usage;
            count = count * 10 + (unsigned)(*arg++ - '0');
        }
        if (!digits || !count || count > 100 || *arg != ' ')
            goto usage;
        while (*arg == ' ')
            arg++;
    }
    if (arg[0] == '/' && arg[1] == '?' && !arg[2])
        goto usage;
    while (*arg && *arg != ' ')
    {
        if (n == sizeof host - 1)
            goto usage;
        host[n++] = *arg++;
    }
    host[n] = 0;
    while (*arg == ' ')
        arg++;
    if (!n || *arg)
        goto usage;
    return api->start(api->context, host, count);
usage:
    api->output(api->context, "Usage: PING.EXE [-n count] IPv4-address | hostname");
    api->output(api->context, "count: 1-100 (default 4); Ctrl+C cancels");
    return 0;
}
