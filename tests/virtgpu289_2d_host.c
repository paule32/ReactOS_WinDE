#include <assert.h>
#include "../src/drivers/video/virtgpu289_2d.h"
int main(void) {
 vg289_cmd c;vg289_rect r={2,3,10,20};unsigned resp[102]={VG289_OK_DISPLAY};
 assert(sizeof(c)==56);
 assert(vg289_build(&c,VG289_DISPLAY,0,0,r,0,0,0,0)==24);
 assert(vg289_response(resp,408,VG289_DISPLAY)==0);
 assert(vg289_response(resp,407,VG289_DISPLAY)==-1);
 assert(vg289_build(&c,VG289_CREATE,1,0,r,800,600,0,0)==40&&c.w[7]==2);
 assert(vg289_build(&c,VG289_ATTACH,1,0,r,800,600,0x100000,1920000)==48&&c.w[10]==1920000);
 assert(!vg289_build(&c,VG289_ATTACH,1,0,r,800,600,0x100000,1919999));
 assert(vg289_build(&c,VG289_TRANSFER,1,0,r,800,600,0,0)==56&&c.w[10]==9608&&c.w[12]==1);
 assert(vg289_build(&c,VG289_FLUSH,1,0,r,800,600,0,0)==48);
 assert(vg289_build(&c,VG289_SCANOUT,1,0,r,800,600,0,0)==48&&c.w[11]==1);
 assert(vg289_build(&c,VG289_SCANOUT,0,0,r,0,0,0,0)==48&&c.w[8]==0);
 assert(vg289_build(&c,VG289_DETACH,1,0,r,0,0,0,0)==32);
 assert(vg289_build(&c,VG289_UNREF,1,0,r,0,0,0,0)==32);
 assert(!vg289_build(&c,VG289_TRANSFER,1,0,r,5,5,0,0));
 assert(!vg289_build(&c,VG289_CREATE,1,0,r,0xffffffffu,2,0,0));
 resp[0]=0x1203;assert(vg289_response(resp,24,VG289_CREATE)==-0x1203);
 resp[0]=VG289_OK;assert(vg289_response(resp,24,VG289_CREATE)==0);
 return 0;
}
