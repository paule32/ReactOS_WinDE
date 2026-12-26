#include <assert.h>
#include "../src/userland/win32/devmgr301.h"
int main(void){dev295_snapshot s={0};dev301_node n[71];s.count=2;s.rows[0].cls=0x03000000;s.rows[1].cls=0x02000000;assert(dev301_tree(&s,0,n)==7);assert(dev301_tree(&s,6,n)==9);assert(n[2].index==1);assert(n[4].index==0);s.count=100;assert(dev301_tree(&s,127,n)==71);return 0;}
