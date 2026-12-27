#ifndef REDE_RTL8139_H
#define REDE_RTL8139_H
#include "../../native/network/network.h"
#define RTL_DMA_BASE 0x180000u
#define RTL_DMA_END  0x190000u
#define RTL_RX_BYTES 32768u
#define RTL_TX_OFFSET (RTL_RX_BYTES + 4096u)
#define RTL_TX_BASE (RTL_DMA_BASE + RTL_TX_OFFSET)
typedef struct
{
    u16 io;
    u8 mac[6];
    u32 rx_offset, pci, tx_next;
    u32 errors, bar, dma;
} rtl8139;
/* Pure PCI enumeration helper; address is BDF in config-mechanism-1 form. */
int rtl8139_find_pci92(u32 (*read)(u32), u32 *address, u32 *bar);
int rtl8139_init(rtl8139 *, const u32 *bootinfo);
int rtl8139_find_next105(u32 (*read)(u32), u32 after, u32 *, u32 *);
int rtl8139_next105(u32 after, u32 *, u32 *);
int rtl8139_init_at105(rtl8139 *, u32 pci, u32 bar, u32 dma);
#define RTL105_SERVICE_ABI 0x00010000u
#define RTL105_SERVICE_VERSION 2u
#define RTL105_DMA_BYTES (RTL_DMA_END-RTL_DMA_BASE)
typedef struct
{
    u32 size, abi, version, state_size;
    int (*send)(rtl8139 *, const u8 *, u32);
    int (*recv)(rtl8139 *, u8 *, u32, u32 *);
    int (*next)(u32, u32 *, u32 *);
    int (*init)(rtl8139 *, u32, u32, u32);
} rtl_service105;
int rtl8139_send(rtl8139 *, const u8 *, u32);
/* 1 frame, 0 none, -1 dropped, -2 device fault. */
int rtl8139_recv(rtl8139 *, u8 *, u32, u32 *);
#endif
