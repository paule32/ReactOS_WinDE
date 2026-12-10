/* Exercise the exact supervisor socket ownership policy, not a mock policy. */
#define REDE_DOS_HOST 1
#include "../src/kernel/userland/shell_service.c"
static ul_shell54 service127;
void owner_init127(int (*request)(rede_net70 *))
{
    service127 = (ul_shell54){0};
    service127.net_call70 = request;
    service127.net_tracking117 = 1;
    service127.ftp_space117 = 1;
    service127.ftp_active117 = 1;
}
int owner_request127(unsigned space, rede_net70 *r)
{
    return net_request117(&service127, space, r);
}
void owner_release127(unsigned space)
{
    ul_net_release117(&service127, space);
}
