#include <assert.h>
#include "../src/drivers/video/bochs284_flip.h"
int main(void) {
    bochs264_mode m={sizeof(m),800,600,16,0x41,800,1800,0,0};
    unsigned p,s; bochs284_buffers b;
    assert(!bochs284_layout(&m,2880000,3,&p,&s));
    assert(p==1600 && s==960000);
    assert(bochs284_layout(&m,2879999,3,&p,&s));
    assert(!bochs284_layout(&m,1920000,2,&p,&s));
    m.y=1; assert(bochs284_layout(&m,2880000,3,&p,&s));
    m.y=0; m.virtual_height=1200; assert(bochs284_layout(&m,2880000,3,&p,&s));
    assert(!bochs284_init(&b,3,0)); bochs284_commit(&b);
    assert(b.front==1 && b.back==2 && b.third==0);
    bochs284_commit(&b); assert(b.front==2 && b.back==0 && b.third==1);
    assert(!bochs284_init(&b,2,1)); bochs284_commit(&b); assert(b.front==0 && b.back==1);
    return 0;
}
