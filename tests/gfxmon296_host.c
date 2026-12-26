#include <assert.h>
#include "../src/userland/win32/gfxmon296.h"
int main(void){unsigned a[2]={0xfffffff0u,2},b[2]={34,3},v;assert(!gfx296_rate(a,b,100,&v)&&v==50);assert(gfx296_rate(a,b,0,&v));b[1]=4;assert(gfx296_rate(a,b,100,&v));return 0;}
