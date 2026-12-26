#include <assert.h>
#include "../src/drivers/video/vmware271_bar.h"
int main(void) {
 assert(!vmware271_bar(0xe0000000u,0xff000000u,0xe0000000u,0x100000u));
 assert(vmware271_bar(0xe0000001u,0xff000000u,0xe0000000u,0x100000u));
 assert(vmware271_bar(0xe0000000u,0xff000000u,0xe0fff000u,0x2000u));
 assert(vmware271_bar(0xe0000000u,0xff010000u,0xe0000000u,0x100000u));
 assert(vmware271_bar(0xe0000000u,0xff000000u,0xe0000001u,0x100000u));
 return 0;
}
