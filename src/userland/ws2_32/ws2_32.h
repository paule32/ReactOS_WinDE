#ifndef REDE_WS2_32_H
#define REDE_WS2_32_H
#include "../shell32/net.h"
#if defined(_WIN32) && defined(REDE_WS2_BUILD)
#define WS_API __declspec(dllexport)
#elif defined(_WIN32)
#define WS_API __declspec(dllimport)
#else
#define WS_API
#endif
/* Private nonblocking socket API. Not yet binary compatible with Winsock 2. */
WS_API int RedeNetInfo(rede_net70 *);
WS_API int RedePingStart(uint32_t);
WS_API int RedePingStartEx(uint32_t, uint32_t, uint32_t);
WS_API int RedePingPoll(uint32_t *, uint32_t *);
WS_API int RedePingPollEx(uint32_t *, uint32_t *, uint32_t *);
WS_API int RedePingCancel(void);
WS_API int RedeDnsStart(const char *);
WS_API int RedeDnsStartEx(const char *, uint32_t, uint32_t);
WS_API int RedeDnsPoll(uint32_t *);
WS_API int RedeDnsPollEx(uint32_t *, uint32_t *, uint32_t *, uint32_t *);
WS_API int RedeDnsCancel(void);
WS_API int RedeSocketConnect(uint32_t, uint16_t, uint16_t);
WS_API int RedeSocketListen(uint16_t);
WS_API int RedeSocketAccept(int, uint32_t *, uint16_t *);
WS_API int RedeSocketStatus(int);
WS_API int RedeSocketSend(int, const void *, uint32_t);
WS_API int RedeSocketRecv(int, void *, uint32_t);
WS_API int RedeSocketShutdown(int);
WS_API int RedeSocketRelease(int);
/* Nonblocking peer-bound datagrams. Local port zero selects an ephemeral
 * port. Send/receive return the byte count, N70_AGAIN or a negative error. */
WS_API int RedeUdpOpen(uint32_t peer, uint16_t port, uint16_t local);
WS_API int RedeUdpSend(int, const void *, uint32_t);
WS_API int RedeUdpRecv(int, void *, uint32_t);
WS_API int RedeUdpClose(int);
/* TCP states stable from native/network/network.h. */
enum
{
    WS_CLOSED,
    WS_CONNECTING,
    WS_ESTABLISHED,
    WS_FIN_WAIT1,
    WS_FIN_WAIT2,
    WS_CLOSE_WAIT,
    WS_LAST_ACK,
    WS_CLOSING,
    WS_TIME_WAIT,
    WS_ERROR,
    WS_SYN_RECEIVED
};
#endif
