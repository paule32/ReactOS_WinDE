#ifndef REDE_XHCI69_H
#define REDE_XHCI69_H
#include "bulk.h"
#define XHCI69_RING 128u
#define XHCI69_MAX_PAGES 25u
/* One direct-root BOT device, no hubs, no UASP. Polling, coherent 32-bit DMA. */
typedef struct
{
    volatile uint32_t *v;
    uint32_t pa;
    uint16_t pos;
    uint8_t cycle;
} xhci_ring69;
typedef struct
{
    void *ctx;
    uint32_t (*alloc)(void *);
    void (*free)(void *, uint32_t);
    void *(*phys)(void *, uint32_t);
} xhci_mem69;
typedef struct
{
    volatile uint32_t *op, *runtime, *doorbell;
    xhci_mem69 mem;
    uint32_t page[XHCI69_MAX_PAGES];
    volatile uint32_t *v[XHCI69_MAX_PAGES];
    xhci_ring69 cmd, ep0, in, out;
    uint16_t ev_pos;
    uint8_t ev_cycle, slots, ports, port, speed, slot, context_words, ep0_mps_hi, ep0_mps_lo,
        in_dci, out_dci, running, poison;
    usb_bulk66 bulk;
} usb_xhci69;
int xhci_ring_init69(xhci_ring69 *, volatile uint32_t *, uint32_t);
uint32_t xhci_ring_push69(xhci_ring69 *, uint32_t, uint32_t, uint32_t, uint32_t);
int xhci_context69(volatile uint32_t *, unsigned, unsigned, unsigned, uint32_t, unsigned);
int xhci_init69(usb_xhci69 *, volatile uint32_t *, unsigned, const xhci_mem69 *);
int xhci_online69(const usb_xhci69 *);
int xhci_stop69(usb_xhci69 *);
#endif
