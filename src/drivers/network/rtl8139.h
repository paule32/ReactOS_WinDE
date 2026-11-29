#ifndef REDE_RTL8139_H
#define REDE_RTL8139_H
#include "../../native/network/network.h"
#define RTL_DMA_BASE 0x180000u
#define RTL_DMA_END  0x190000u
#define RTL_RX_BYTES 8192u
#define RTL_TX_BASE (RTL_DMA_BASE+0x4000u)
typedef struct {u16 io;u8 mac[6];u32 rx_offset,pci,tx_next;u32 errors;} rtl8139;
int rtl8139_init(rtl8139*,const u32 *bootinfo);
int rtl8139_send(rtl8139*,const u8*,u32);
/* 1 frame, 0 none, -1 dropped, -2 device fault. */
int rtl8139_recv(rtl8139*,u8*,u32,u32*);
#endif
