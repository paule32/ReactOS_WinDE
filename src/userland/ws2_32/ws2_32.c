#include "ws2_32.h"
static int call(rede_net70*r,uint32_t op){r->version=REDE_NET70_ABI;r->op=op;return RedeNetCall(r)?N70_ERROR:r->result;}
WS_API int RedeNetInfo(rede_net70*r){if(!r)return N70_ERROR;*r=(rede_net70){0};return call(r,N70_INFO);}
WS_API int RedePingStart(uint32_t ip){rede_net70 r={0};r.peer=ip;return call(&r,N70_PING_START);}
WS_API int RedePingPoll(uint32_t*rtt,uint32_t*ttl){rede_net70 r={0};int rc=call(&r,N70_PING_POLL);if(!rc){if(rtt)*rtt=r.rtt;if(ttl)*ttl=r.ttl;}return rc;}
WS_API int RedePingCancel(void){rede_net70 r={0};return call(&r,N70_PING_CANCEL);}
WS_API int RedeDnsStart(const char*name){rede_net70 r={0};if(!name)return N70_ERROR;while(name[r.length]){if(r.length>=253)return N70_ERROR;r.data[r.length]=(uint8_t)name[r.length];r.length++;}return call(&r,N70_DNS_START);}
WS_API int RedeDnsPoll(uint32_t*ip){rede_net70 r={0};int rc=call(&r,N70_DNS_POLL);if(!rc&&ip)*ip=r.peer;return rc;}
WS_API int RedeDnsCancel(void){rede_net70 r={0};return call(&r,N70_DNS_CANCEL);}
WS_API int RedeSocketConnect(uint32_t ip,uint16_t port,uint16_t local){rede_net70 r={0};r.peer=ip;r.port=port;r.local=local;int rc=call(&r,N70_TCP_CONNECT);return rc?rc:(int)r.handle;}
WS_API int RedeSocketListen(uint16_t port){rede_net70 r={0};r.port=port;int rc=call(&r,N70_TCP_LISTEN);return rc?rc:(int)r.handle;}
WS_API int RedeSocketAccept(int h,uint32_t*ip,uint16_t*port){rede_net70 r={0};r.handle=(uint32_t)h;int rc=call(&r,N70_TCP_ACCEPT);if(rc)return rc;if(ip)*ip=r.peer;if(port)*port=(uint16_t)r.port;return (int)r.handle;}
WS_API int RedeSocketStatus(int h){rede_net70 r={0};r.handle=(uint32_t)h;int rc=call(&r,N70_TCP_STATUS);return rc?rc:(int)r.state;}
WS_API int RedeSocketSend(int h,const void*p,uint32_t n){rede_net70 r={0};if(!p||!n||n>sizeof r.data)return N70_ERROR;r.handle=(uint32_t)h;r.length=n;for(uint32_t i=0;i<n;i++)r.data[i]=((const uint8_t*)p)[i];return call(&r,N70_TCP_SEND);}
WS_API int RedeSocketRecv(int h,void*p,uint32_t n){rede_net70 r={0};if(!p||!n||n>sizeof r.data)return N70_ERROR;r.handle=(uint32_t)h;r.length=n;int rc=call(&r,N70_TCP_RECV);if(rc>(int)n)return N70_ERROR;for(int i=0;i<rc;i++)((uint8_t*)p)[i]=r.data[i];return rc;}
WS_API int RedeSocketShutdown(int h){rede_net70 r={0};r.handle=(uint32_t)h;return call(&r,N70_TCP_CLOSE);}
WS_API int RedeSocketRelease(int h){rede_net70 r={0};r.handle=(uint32_t)h;return call(&r,N70_TCP_ABORT);}
