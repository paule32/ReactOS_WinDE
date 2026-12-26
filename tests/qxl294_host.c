#include <assert.h>
#include "../src/drivers/video/qxl294.h"
int main(void) {
 unsigned b[]={0xe0000008,0xe4000000,0xe8000000,0xc001},a=0,m=QXL294_ROM_MAGIC; qxl294_info i;
 assert(!qxl294_probe(0x01001b36,0x03000000,b,&i));assert(i.ram==0xe0000000&&i.io==0xc000);
 b[1]|=4;assert(qxl294_probe(0x01001b36,0x03000000,b,&i)==-2);
 assert(!qxl294_range(0xe0000000,4096,4092,4,&a)&&a==0xe0000ffc);assert(qxl294_range(0xe0000000,4096,4092,8,&a));
 assert(!qxl294_magic(&m,4,QXL294_ROM_MAGIC));assert(qxl294_magic(&m,4,QXL294_RAM_MAGIC));return 0;
}
