#include <assert.h>
#include "../src/drivers/video/vmware282_cursor.h"
int main(void){unsigned f[64]={16,256,16,16},p[4]={0,0xffffffff,0x80ff0000,0};vmware267_info m={.size=sizeof(m),.id=0x90000002,.enable=1,.fifo_bytes=256};
assert(vmware282_define(f,256,&m,2,2,0,0,p,4)==-1);m.caps=0x220;
assert(vmware282_define(f,256,&m,2,2,2,0,p,4)==-1);assert(f[2]==16);
assert(vmware282_define(f,256,&m,2,2,0,1,p,3)==-1);
assert(!vmware282_define(f,256,&m,2,2,0,1,p,4));assert(f[2]==56&&f[4]==22&&f[7]==1&&f[10]==0&&f[12]==0x80ff0000);
f[2]=252;f[3]=20;assert(vmware282_define(f,256,&m,2,2,0,0,p,4)==-2);assert(f[2]==252);
f[3]=100;assert(!vmware282_define(f,256,&m,2,2,0,0,p,4));assert(f[63]==22&&f[4]==0&&f[2]==52);return 0;}
