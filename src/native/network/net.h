#ifndef REDE_NATIVE_NET70_H
#define REDE_NATIVE_NET70_H
#include "network.h"
#include "../../userland/shell32/net.h"
int net_request70(net_state *, rede_net70 *);
int native_net_request70(rede_net70 *);
/* Network service ABI 92: same persistent state, explicit size contract.
 * Device/DMA ownership remains in the native RTL8139 driver. */
#define NET105_NATIVE_MAGIC 0x35314e54u
#include "../../drivers/network/rtl8139.h"
int native_net_start105(u32, u32 (*)(u32), int (*)(u32, u32));
int native_net_bind_driver105(const rtl_service105 *);
#define NET92_NATIVE_MAGIC 0x3239544eu
#define NET92_SERVICE_ABI 0x00010000u
#define NET92_SERVICE_VERSION 7u
typedef struct
{
    uint32_t size, abi;
    void (*init)(net_state *, const u8 *, net_tx_fn, net_event_fn, void *, u32);
    void (*tick)(net_state *, u32);
    int (*input)(net_state *, const u8 *, u32);
    int (*request)(net_state *, rede_net70 *);
    uint32_t state_size, version;
} net_service91;
int net_bind92(const net_service91 *, net_state *);
int net_module_active92(void);
void net_tick92(net_state *, u32);
int net_input92(net_state *, const u8 *, u32);
int net_request92(net_state *, rede_net70 *);
int native_net_bind92(const net_service91 *);
#endif
