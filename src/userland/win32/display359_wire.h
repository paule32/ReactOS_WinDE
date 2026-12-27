#ifndef REDE_DISPLAY359_WIRE_H
#define REDE_DISPLAY359_WIRE_H
#include "mdi240.h"
#include "devmgr295.h"

enum { DISPLAY359_WIDTH=440, DISPLAY359_HEIGHT=424, DISPLAY359_SERVICE=0x53415645u };

/* The supervisor sends the clock alongside each event. The read-only PCI
 * snapshot is populated when the display process is started. */
typedef struct {
    uint32_t ticks;
    dev295_snapshot pci;
} display359_input;

typedef struct {
    mdi240 view;
    display359_input input;
} display359_packet;

_Static_assert(sizeof(display359_packet)<49152,"DISPLAY input and raster metadata fit on the guest stack");
#endif
