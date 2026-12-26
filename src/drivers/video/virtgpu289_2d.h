#ifndef VIRTGPU289_2D_H
#define VIRTGPU289_2D_H
/* Little-endian wire encoder for modern virtio GPU, no optional features.
 * Caller owns pinned request/response/backing memory and serializes commands.
 * Resource state must only change after a validated successful response. */
#define VG289_DISPLAY 0x100u
#define VG289_CREATE 0x101u
#define VG289_UNREF 0x102u
#define VG289_SCANOUT 0x103u
#define VG289_FLUSH 0x104u
#define VG289_TRANSFER 0x105u
#define VG289_ATTACH 0x106u
#define VG289_DETACH 0x107u
#define VG289_OK 0x1100u
#define VG289_OK_DISPLAY 0x1101u
#define VG289_BGRX 2u
/* Maximum request: 56 bytes, single contiguous backing entry. */
typedef struct { unsigned w[14]; } vg289_cmd;
typedef struct { unsigned x,y,w,h; } vg289_rect;
static inline int vg289_rect_ok(vg289_rect r,unsigned w,unsigned h) {
 return r.w&&r.h&&r.x<w&&r.y<h&&r.w<=w-r.x&&r.h<=h-r.y;
}
static inline unsigned vg289_build(vg289_cmd *c,unsigned op,unsigned id,unsigned scan,vg289_rect r,unsigned width,unsigned height,unsigned phys,unsigned bytes) {
 if(!c) return 0;
 *c=(vg289_cmd){0};c->w[0]=op;
 if(op==VG289_DISPLAY) return 24;
 if(op==VG289_SCANOUT&&scan>=16) return 0;
 if(op==VG289_SCANOUT&&!id) {c->w[10]=scan;return 48;}
 if(!id) return 0;
 if(op==VG289_UNREF||op==VG289_DETACH) {c->w[6]=id;return 32;}
 if(!width||!height||width>0xffffffffu/4u/height) return 0;
 unsigned need=width*height*4u;
 if(op==VG289_CREATE) {c->w[6]=id;c->w[7]=VG289_BGRX;c->w[8]=width;c->w[9]=height;return 40;}
 if(op==VG289_ATTACH) {if(!phys||bytes<need||phys>0xffffffffu-bytes) return 0;c->w[6]=id;c->w[7]=1;c->w[8]=phys;c->w[10]=need;return 48;}
 if(!vg289_rect_ok(r,width,height)) return 0;
 c->w[6]=r.x;c->w[7]=r.y;c->w[8]=r.w;c->w[9]=r.h;
 if(op==VG289_SCANOUT) {c->w[10]=scan;c->w[11]=id;return 48;}
 if(op==VG289_FLUSH) {c->w[10]=id;return 48;}
 if(op==VG289_TRANSFER) {c->w[10]=(r.y*width+r.x)*4u;c->w[12]=id;return 56;}
 return 0;
}
/* Actual used length, not response buffer capacity, is required. */
static inline int vg289_response(const unsigned *r,unsigned used,unsigned op) {
 if(!r||used<24) return -1;
 if(r[0]>=0x1200u&&r[0]<=0x1205u) return -(int)r[0];
 if(r[1]!=0) return -1;
 if(op==VG289_DISPLAY) return r[0]==VG289_OK_DISPLAY&&used>=408?0:-1;
 return r[0]==VG289_OK?0:-1;
}
#endif
