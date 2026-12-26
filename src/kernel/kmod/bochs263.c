#include "loader_api.h"
#include "../../drivers/video/bochs284_flip.h"
extern int BochsProbe(unsigned,unsigned,bochs263_result *);
static unsigned rd(unsigned i) { unsigned short v; __asm__ volatile("outw %0,%1"::"a"((unsigned short)i),"d"((unsigned short)0x1ce)); __asm__ volatile("inw %1,%0":"=a"(v):"d"((unsigned short)0x1cf)); return v; }
static void wr(unsigned i,unsigned v) { __asm__ volatile("outw %0,%1"::"a"((unsigned short)i),"d"((unsigned short)0x1ce)); __asm__ volatile("outw %0,%1"::"a"((unsigned short)v),"d"((unsigned short)0x1cf)); }
static unsigned lock(void) { unsigned f; __asm__ volatile("pushfl; popl %0; cli":"=r"(f)::"memory"); return f; }
static void unlock(unsigned f) { __asm__ volatile("pushl %0; popfl"::"r"(f):"memory","cc"); }
static unsigned index_read(void) { unsigned short v; __asm__ volatile("inw %1,%0":"=a"(v):"d"((unsigned short)0x1ce)); return v; }
static void index_restore(unsigned i) { __asm__ volatile("outw %0,%1"::"a"((unsigned short)i),"d"((unsigned short)0x1ce)); }
static int get_mode(bochs264_mode *m) {
    if(!m || m->size!=sizeof(*m)) return -1;
    unsigned f=lock(), i=index_read(), id=rd(0);
    if(id<0xb0c0 || id>0xb0c5) { index_restore(i); unlock(f); return -1; }
    m->width=rd(1); m->height=rd(2); m->bpp=rd(3); m->enable=rd(4);
    m->virtual_width=rd(6); m->virtual_height=rd(7); m->x=rd(8); m->y=rd(9);
    index_restore(i); unlock(f); return 0;
}
static int get_caps(bochs264_caps *c) {
    if(!c || c->size!=sizeof(*c)) return -1;
    unsigned f=lock(), i=index_read(), id=rd(0);
    if(id<0xb0c0 || id>0xb0c5) { index_restore(i); unlock(f); return -1; }
    c->dispi=id; c->vram_bytes=id>=0xb0c5 ? rd(10)*65536u : 0;
    index_restore(i); unlock(f); return 0;
}
/* Ring 0 only: caller must quiesce rendering and remap before use.
 * Do not clear VRAM during either transition. */
static void snapshot(bochs264_mode *m) {
    m->width=rd(1); m->height=rd(2); m->bpp=rd(3); m->enable=rd(4);
    m->virtual_width=rd(6); m->virtual_height=rd(7); m->x=rd(8); m->y=rd(9);
}
static void program(const bochs264_mode *m) {
    wr(4,0); wr(1,m->width); wr(2,m->height); wr(3,m->bpp);
    wr(4,m->enable|0x80); wr(6,m->virtual_width); wr(8,m->x); wr(9,m->y);
}
static int matches(const bochs264_mode *m) {
    return rd(1)==m->width && rd(2)==m->height && rd(3)==m->bpp &&
        (rd(4)&0x41)==(m->enable&0x41) && rd(6)==m->virtual_width &&
        rd(7)>=m->height+m->y && rd(8)==m->x && rd(9)==m->y;
}
static int set_mode(const bochs264_mode *m) {
    if(!m || m->size!=sizeof(*m) || !m->width || !m->height ||
       m->width>4096 || m->height>2160 || (m->width&7) ||
       (m->bpp!=16 && m->bpp!=24 && m->bpp!=32) || m->enable!=0x41 ||
       m->virtual_width<m->width || m->virtual_width>4096 ||
       m->x || m->y || m->virtual_height!=m->height) return -1;
    unsigned f=lock(), i=index_read(), id=rd(0); int result=-2;
    bochs264_mode old;
    if(id!=0xb0c5) goto done;
    unsigned bytes=rd(10)*65536u;
    if(!bytes || m->virtual_width*m->height*(m->bpp/8)>bytes) goto done;
    snapshot(&old);
    /* Only switch from a known enabled linear mode that can be restored. */
    if((old.enable&0x41)!=0x41 || (old.enable&~0xc1u) || !old.width || !old.height ||
       old.virtual_width<old.width || old.virtual_height<old.height ||
       old.x>old.virtual_width-old.width || old.y>old.virtual_height-old.height) goto done;
    program(m);
    if(matches(m)) { result=0; goto done; }
    program(&old);
    result=matches(&old)?-3:-4;
done:
    index_restore(i); unlock(f); return result;
}
/* Caller owns the adapter and has completed rendering to the target page.
 * Immediate offset change, not a VSync guarantee. */
static int flip(const bochs264_mode *expected,unsigned pages,unsigned target) {
    unsigned pitch,span;
    if(!expected || target>=pages || bochs284_layout(expected,~0u,pages,&pitch,&span)) return -1;
    unsigned f=lock(), i=index_read(); int result=-2;
    bochs264_mode live; live.size=sizeof(live);
    if(rd(0)!=0xb0c5) goto done;
    snapshot(&live);
    unsigned units=rd(10);
    if(units>65535u || bochs284_layout(&live,units*65536u,pages,&pitch,&span)) goto done;
    if(live.width!=expected->width || live.height!=expected->height ||
       live.virtual_width!=expected->virtual_width || live.y!=expected->y) goto done;
    wr(9,target*live.height);
    if(rd(9)==target*live.height) { result=0; goto done; }
    wr(9,live.y); result=rd(9)==live.y?-3:-4;
done:
    index_restore(i); unlock(f); return result;
}
static const bochs264_service service={sizeof(service),BOCHS264_ABI,BochsProbe,get_mode,get_caps,set_mode,flip};
static const kmod_kernel_api91 *kernel;
static unsigned self;
int KmodInitialize(const kmod_kernel_api91 *api,unsigned handle) {
    if(!api||api->size<sizeof(*api)||api->abi!=KMOD_KERNEL_ABI91||!api->publish||!api->withdraw||kernel) return -1;
    if(api->publish(api->ctx,handle,BOCHS263_SERVICE,&service)) return -1;
    kernel=api; self=handle; return 0;
}
int KmodShutdown(void) {
    if(!kernel||kernel->withdraw(kernel->ctx,self,BOCHS263_SERVICE)) return -1;
    kernel=0; return 0;
}
