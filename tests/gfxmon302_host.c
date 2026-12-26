#include <assert.h>
#include <string.h>
#include "../src/userland/win32/gfxmon302.h"
int main(void){gfx302_history h={0};char p[33];for(unsigned i=0;i<40;i++)gfx302_push(&h,i*10);gfx302_plot(&h,p);assert(strlen(p)==32&&p[0]=='%'&&p[31]=='@');video292_sample a={0},b={0};unsigned ms;b.frames[0]=4;b.ticks[0]=6;assert(!gfx302_mean(&a,&b,&ms)&&ms==15);assert(gfx302_mean(&a,&a,&ms));return 0;}
