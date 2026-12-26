#include <assert.h>
#include "../src/include/pci_resource272.h"
int main(void) {
 pci272_registry r={0}; unsigned i;
 assert(pci272_claim(&r,0x1000,0x2000,1)==0);
 assert(pci272_claim(&r,0x2000,0x1000,2)==-2);
 assert(pci272_claim(&r,0x3000,0x1000,2)==0);
 assert(pci272_release(&r,0x1000,2)==-1);
 assert(pci272_release(&r,0x1000,1)==0);
 assert(pci272_claim(&r,0xfffff000,0x1000,1)==-1);
 assert(pci272_claim(&r,1,4096,1)==-1);
 for(i=0;i<63;i++) assert(pci272_claim(&r,0x10000+i*4096,4096,1)==0);
 assert(pci272_claim(&r,0x100000,4096,1)==-3);
 return 0;
}
