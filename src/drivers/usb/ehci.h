#ifndef REDE_EHCI69_H
#define REDE_EHCI69_H
#include "bulk.h"
/* Direct high-speed root device, one polled asynchronous queue. All DMA
 * addresses are physical; the owner retains the page if stop fails. */
typedef struct
{
    volatile uint32_t *op;
    volatile uint8_t *dma;
    uint32_t pa;
    uint8_t ports, port, address, running, poison;
    usb_bulk66 bulk;
} usb_ehci69;
int ehci_init69(usb_ehci69 *, volatile uint32_t *, uint32_t, void *, uint32_t);
int ehci_online69(const usb_ehci69 *);
int ehci_stop69(usb_ehci69 *);
/* Pure DMA builders, also used by the host tests. */
int ehci_qh69(volatile uint32_t *, uint32_t, unsigned, unsigned, unsigned, uint32_t);
int ehci_td69(volatile uint32_t *, uint32_t, uint32_t, unsigned, unsigned, unsigned, uint32_t);
#endif
