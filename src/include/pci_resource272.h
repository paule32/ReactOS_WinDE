#ifndef PCI_RESOURCE272_H
#define PCI_RESOURCE272_H
/* Software ownership registry. Caller serializes access and verifies
 * physical ranges against platform RAM and existing mappings first. */
#define PCI272_MAX 64u
typedef struct { unsigned base, bytes, owner; } pci272_range;
typedef struct { pci272_range ranges[PCI272_MAX]; } pci272_registry;
static int pci272_claim(pci272_registry *r,unsigned base,unsigned bytes,unsigned owner) {
 unsigned i,slot=PCI272_MAX;
 if(!r||!owner||!bytes||(base&4095u)||(bytes&4095u)||base>~0u-bytes) return -1;
 for(i=0;i<PCI272_MAX;i++) {
  pci272_range *p=&r->ranges[i];
  if(!p->bytes) { if(slot==PCI272_MAX) slot=i; continue; }
  if(base<p->base+p->bytes && p->base<base+bytes) return -2;
 }
 if(slot==PCI272_MAX) return -3;
 r->ranges[slot]=(pci272_range){base,bytes,owner}; return 0;
}
static int pci272_release(pci272_registry *r,unsigned base,unsigned owner) {
 unsigned i; if(!r||!owner) return -1;
 for(i=0;i<PCI272_MAX;i++) if(r->ranges[i].bytes&&r->ranges[i].base==base&&r->ranges[i].owner==owner) {r->ranges[i]=(pci272_range){0,0,0};return 0;}
 return -1;
}
#endif
