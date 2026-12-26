#ifndef VIRTGPU285_H
#define VIRTGPU285_H
#define VIRTGPU285_SERVICE 13u
#define VIRTGPU285_ABI 1u
/* Read-only parsing of a caller-supplied 256-byte PCI configuration snapshot. */
typedef struct { unsigned bar,offset,length,notify_multiplier; } virtgpu285_region;
typedef struct { unsigned size; virtgpu285_region common,notify,isr,device; } virtgpu285_info;
static inline unsigned vg285_u32(const unsigned char *p) { return (unsigned)p[0]|((unsigned)p[1]<<8)|((unsigned)p[2]<<16)|((unsigned)p[3]<<24); }
static inline int virtgpu285_probe(const unsigned char *p,unsigned n,virtgpu285_info *out) {
 if(!p||n<256||!out||out->size!=sizeof(*out)||vg285_u32(p)!=0x10501af4u||p[11]!=3|| (p[14]&127)||!(p[6]&16)) return -1;
 virtgpu285_info r={0}; r.size=sizeof(r); unsigned seen=0, pos=p[52],steps=0;
 while(pos) {
  if(pos<64||pos>252||(pos&3)||++steps>48) return -1;
  if(p[pos]==9) {
   unsigned len=p[pos+2],type=p[pos+3];
   if(len<16||len>256-pos) return -1;
   if(type>=1&&type<=4) {
    unsigned bar=p[pos+4],off=vg285_u32(p+pos+8),bytes=vg285_u32(p+pos+12);
    if(bar>5||!bytes||off>0xffffffffu-bytes||(seen&(1u<<type))) return -1;
    unsigned b=0; while(b<bar) { unsigned v=vg285_u32(p+16+4*b); b+=(!(v&1)&&(v&6)==4)?2:1; }
    if(b!=bar) return -1;
    unsigned v=vg285_u32(p+16+4*bar); if((v&1)||(v&6)==2||(v&6)==6||((v&6)==4&&bar==5)) return -1;
    virtgpu285_region *q=type==1?&r.common:type==2?&r.notify:type==3?&r.isr:&r.device;
    q->bar=bar;q->offset=off;q->length=bytes;
    if(type==2) { if(len<20||bytes<2) return -1; q->notify_multiplier=vg285_u32(p+pos+16); }
    if((type==1&&bytes<56)||(type==4&&bytes<16)) return -1;
    seen|=1u<<type;
   }
  }
  pos=p[pos+1];
 }
 if(seen!=30) return -1;
 *out=r; return 0;
}
/* Only VERSION_1, no optional features, no packed rings or indirect descriptors. */
static inline int virtgpu285_features(unsigned offered_hi,unsigned *lo,unsigned *hi) { if(!lo||!hi||!(offered_hi&1)) return -1; *lo=0;*hi=1;return 0; }
/* Split-ring sizes without EVENT_IDX; caller allocates separate DMA regions. */
static inline int virtgpu285_queue(unsigned n,unsigned *desc,unsigned *avail,unsigned *used) { if(!desc||!avail||!used||!n||n>32768||(n&(n-1))) return -1; *desc=16*n;*avail=4+2*n;*used=4+8*n;return 0; }
typedef struct { unsigned size,abi; int (*probe)(const unsigned char *,unsigned,virtgpu285_info *); int (*features)(unsigned,unsigned *,unsigned *); int (*queue)(unsigned,unsigned *,unsigned *,unsigned *); } virtgpu285_service;
#endif
