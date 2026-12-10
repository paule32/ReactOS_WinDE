#ifndef REDE_PING_API_H
#define REDE_PING_API_H
/* Private ReactOS DE trusted native application ABI, cdecl i386.
 * Arguments and callbacks valid only during the call. The kernel owns the
 * asynchronous ICMP job after start() returns. No Win32 imports yet. */
#define REDE_PING_IMAGE 0x54620000u
#define REDE_PING_ABI 0x31474e50u
#define REDE_PING_CAP 128u
typedef struct
{
    unsigned magic;
    void *context;
    void (*output)(void *, const char *);
    int (*start)(void *, const char *, unsigned);
} rede_ping_api;
int ping_entry(const rede_ping_api *, const char *);
#endif
