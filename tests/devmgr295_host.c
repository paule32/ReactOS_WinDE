#include <assert.h>
#include <string.h>
#include "../src/userland/win32/devmgr295.h"
int main(void){char s[48];dev295_record r={0x0000fb00,0x01001b36,0x03000000,11};dev295_row(s,&r);assert(!strcmp(s,"Display     00:1F.3 1B36:0100 IRQ 0B"));assert(!strcmp(dev295_class(0x02000000),"Network"));return 0;}
