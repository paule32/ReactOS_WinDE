#ifndef REDE_NET70_H
#define REDE_NET70_H
#include <stdint.h>
#define REDE_NET70 0x0145u
#define REDE_NET70_ABI 1u
#define REDE_NET70_MAGIC 0x3037544eu
#define REDE_NET70_DATA 512u
/* All numeric IPv4 addresses and ports are host-order. No user pointers. */
enum { N70_INFO=1,N70_PING_START,N70_PING_POLL,N70_PING_CANCEL,
       N70_TCP_CONNECT,N70_TCP_STATUS,N70_TCP_SEND,N70_TCP_RECV,N70_TCP_CLOSE,
       N70_TCP_LISTEN,N70_TCP_ACCEPT,N70_TCP_ABORT,
       N70_DNS_START,N70_DNS_POLL,N70_DNS_CANCEL,N70_RESET,N70_DEVICE78 };
enum { N70_OK=0,N70_ERROR=-1,N70_AGAIN=-2,N70_TIMEOUT=-3,N70_OFFLINE=-4 };
/* DEVICE78: state bit 0 C mounted, bit 1 C writable, bit 2 D ready,
 * bit 3 USB driver enabled, bit 4 E mounted, bit 5 E writable;
 * length=0, ip=C sectors, peer=E sectors, handle=E media generation. */
typedef struct {
 uint32_t version,op; int32_t result;
 uint32_t ip,mask,gateway,dns,now,peer,port,local,handle,length,rtt,ttl,state;
 uint8_t mac[6],reserved[2];
 uint8_t data[REDE_NET70_DATA];
} rede_net70;
#if defined(_WIN32) && defined(REDE_K32_BUILD)
#define NET70_KAPI __declspec(dllexport)
#elif defined(_WIN32)
#define NET70_KAPI __declspec(dllimport)
#else
#define NET70_KAPI
#endif
NET70_KAPI uint32_t RedeNetCall(rede_net70*);
#endif
