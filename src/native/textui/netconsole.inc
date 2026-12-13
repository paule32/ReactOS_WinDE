/* Cooperative Ring-3 network executable console. No user pointer crosses
 * into a different address space; all text is copied by the supervisor. */
#include "../../userland/shell32/app.h"
static int dos_app_status70;
static char dos_app_prompt70[32];
static const char *dos_app_names70[] = {
    "PING.EXE",     "IPCONFIG.EXE", "NETSTAT.EXE",  "TELNET.EXE",  "FTP.EXE",   "FTPSRV.EXE",
    "MODLIST",      "MODINFO",      "MODDEPS",      "MODLOAD",     "MODUNLOAD", "MODSTART",
    "MODSTOP",      "DRVLIST",      "PEINFO",       "TRACERT.EXE", "ARP.EXE",   "ROUTE.EXE",
    "NSLOOKUP.EXE", "NETDUMP.EXE",  "DISKINFO.EXE", "CHKDSK.EXE",  "MEM.EXE", "AUDIOTST.EXE", "MODPLAY.EXE", "SIDPLAY.EXE", "PRINT.EXE", "SPOOLSV.EXE", "PRINTMGR.EXE"};
static int dos_app_name70(const char *cmd)
{
    int explicit_net = 0;
    if (dos_upper(cmd[0]) == 'D' && cmd[1] == ':')
    {
        cmd += 2;
        if (*cmd != '/' && *cmd != '\\')
            return 0;
    }
    if (*cmd == '/' || *cmd == '\\')
    {
        const char *prefix = "/DBASE/NET/";
        while (*prefix && (dos_upper(*cmd) == *prefix || (*prefix == '/' && *cmd == '\\')))
            prefix++, cmd++;
        if (*prefix)
            return 0;
        explicit_net = 1;
    }
    for (unsigned i = 0; i < sizeof dos_app_names70 / sizeof dos_app_names70[0]; i++)
    {
        if (explicit_net && !(i < 6 || (i >= 15 && i <= 19)))
            continue;
        const char *n = dos_app_names70[i];
        int j = 0;
        while (cmd[j] && dos_upper(cmd[j]) == n[j])
            j++;
        if (!cmd[j] && (!n[j] || n[j] == '.'))
            return (int)i + 1;
    }
    return 0;
}
static void dos_app_request70(u32 op, const char *name, const char *input)
{
    rede_app70 r = {0};
    r.version = REDE_APP70_ABI;
    r.op = op;
    if (name)
        for (unsigned i = 0; name[i] && i < sizeof r.program - 1; i++)
            r.program[i] = name[i];
    if (input)
    {
        unsigned i = 0;
        while (input[i] && i < sizeof r.input - 1)
        {
            r.input[i] = input[i];
            i++;
        }
    }
    if (RedeAppCall(&r))
    {
        dos_app_status70 = 0;
        dos_line("Network program service unavailable.");
        return;
    }
    if (r.length > sizeof r.output)
    {
        dos_app_status70 = 0;
        dos_line("Invalid network program output.");
        return;
    }
    for (u32 i = 0; i < r.length; i++)
        dos_put(r.output[i]);
    if (r.length && r.output[r.length - 1] != '\n')
        dos_nl();
    dos_app_status70 = r.status >= APP70_RUNNING && r.status <= APP70_SECRET ? (int)r.status : 0;
    for (unsigned i = 0; i < sizeof dos_app_prompt70; i++)
        dos_app_prompt70[i] = r.prompt[i];
    dos_app_prompt70[sizeof dos_app_prompt70 - 1] = 0;
    s.dirty = 1;
    volatile u8 *w = (volatile u8 *)r.input;
    for (unsigned i = 0; i < sizeof r.input; i++)
        w[i] = 0;
}
static int dos_app_command70(const char *cmd, const char *arg)
{
    int n = dos_app_name70(cmd);
    if (!n)
        return 0;
    if (pipe_in >= 0 || pipe_out >= 0)
    {
        dos_line("Network programs cannot be used in pipes.");
        return 1;
    }
    if (dos_app_status70)
    {
        dos_line("Another network program is active.");
        return 1;
    }
    if ((unsigned)length(arg) >= APP70_IN)
    {
        dos_line("Network command line too long.");
        return 1;
    }
    dos_app_request70(APP70_START, dos_app_names70[n - 1], arg);
    return 1;
}
static void dos_app_tick70(void)
{
    if (dos_app_status70)
        dos_app_request70(APP70_STEP, 0, 0);
}
static void dos_app_stop70(void)
{
    if (dos_app_status70)
        dos_app_request70(APP70_STOP, 0, 0);
    dos_app_status70 = 0;
}
