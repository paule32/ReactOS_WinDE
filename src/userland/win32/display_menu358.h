#ifndef REDE_DISPLAY_MENU358_H
#define REDE_DISPLAY_MENU358_H
#include "devmgr295.h"

/* In the PE stack this follows the PCI snapshot. In the supervisor's local
 * presentation record only the panel and menu are adjacent. */
typedef struct {
    uint16_t x,y,width,height;
    char heading[2][24],label[2][24],key[2][24];
    uint16_t command[2];
} display358_menu;
typedef struct { panel159_wire panel; dev295_snapshot pci; display358_menu menu; } display358_request;
typedef struct { panel159_wire panel; display358_menu menu; } display358_view;
_Static_assert(sizeof(panel159_wire)==804 && sizeof(display358_menu)==156,"DISPLAY menu wire");

#endif
