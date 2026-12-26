#include <assert.h>
#include "../src/drivers/video/qxl299_ring.h"
int main(void) {
 struct { qxl299_ring r; unsigned char data[32]; } q={0};
 qxl299_command cmd={0x12345678,2,0}; unsigned long long id=0;
 q.r.num_items=2;q.r.prod=q.r.cons=0xffffffffu;q.r.notify_on_prod=0;
 assert(qxl299_push(&q.r,sizeof q,2,&cmd)==1);assert(q.r.prod==0);
 assert(q.data[16]==0x78);assert(qxl299_push(&q.r,sizeof q,2,&cmd)==0);
 assert(qxl299_push(&q.r,sizeof q,2,&cmd)==-2);
 q.r.cons=10;assert(qxl299_push(&q.r,sizeof q,2,&cmd)==-1);
 q.r.cons=0;q.r.prod=1;q.r.notify_on_cons=1;q.data[0]=0x78;
 assert(qxl299_pop(&q.r,sizeof q,2,&id)==1);assert((id&255)==0x78);
 assert(qxl299_pop(&q.r,sizeof q,2,&id)==-2);
 assert(qxl299_address(2,3,8,8,4096,4,8192,&id)==0);assert(id==0x0203000000001000ull);
 assert(qxl299_address(2,3,8,8,8191,2,8192,&id)==-1);
 return 0;
}
