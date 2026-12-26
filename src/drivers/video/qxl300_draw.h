#ifndef QXL300_DRAW_H
#define QXL300_DRAW_H
/* Logical drawing plans, NOT packed SPICE/QXL wire drawables. */
typedef struct { int left,top,right,bottom; } qxl300_rect;
typedef struct { unsigned id,width,height,pitch,bytes; } qxl300_surface;
enum { QXL300_FILL=1,QXL300_COPY=2,QXL300_COPY_BITS=3 };
typedef struct { unsigned op,dst,src,color; qxl300_rect target,source; } qxl300_plan;
static inline int qxl300_surface_ok(const qxl300_surface *s) {
 return s&&s->width&&s->height&&s->width<=4096&&s->height<=2160&&s->pitch>=s->width*2u&&!(s->pitch&1u)&&s->height<=s->bytes/s->pitch;
}
/* Clip destination and source together, preserving their translation. */
static inline int qxl300_plan_draw(unsigned op,const qxl300_surface *dst,const qxl300_surface *src,qxl300_rect r,int sx,int sy,unsigned color,qxl300_plan *out) {
 if(!out||!qxl300_surface_ok(dst)||r.left>=r.right||r.top>=r.bottom||op<1||op>3) return -1;
 if(op==QXL300_FILL) { if(color>65535u)return -1; }
 else if(!qxl300_surface_ok(src)||(op==QXL300_COPY_BITS&&(src->id!=dst->id||src->width!=dst->width||src->height!=dst->height||src->pitch!=dst->pitch)))return -1;
 long long l=r.left,t=r.top,rr=r.right,b=r.bottom,dx=(long long)sx-l,dy=(long long)sy-t;
 if(l<0)l=0;
 if(t<0)t=0;
 if(rr>dst->width)rr=dst->width;
 if(b>dst->height)b=dst->height;
 if(op!=QXL300_FILL){
  if(l< -dx)l= -dx;
  if(t< -dy)t= -dy;
  if(rr>(long long)src->width-dx)rr=(long long)src->width-dx;
  if(b>(long long)src->height-dy)b=(long long)src->height-dy;
 }
 if(l>=rr||t>=b)return 0;
 out->op=op;out->dst=dst->id;out->src=op==QXL300_FILL?0:src->id;out->color=color;
 out->target=(qxl300_rect){(int)l,(int)t,(int)rr,(int)b};
 out->source=op==QXL300_FILL?(qxl300_rect){0,0,0,0}:(qxl300_rect){(int)(l+dx),(int)(t+dy),(int)(rr+dx),(int)(b+dy)};
 return 1;
}
/* Software reference path. Same-surface overlap uses memmove ordering.
 * Distinct surfaces must have disjoint backing storage. */
static inline int qxl300_software(const qxl300_plan *p,const qxl300_surface *dst,unsigned short *d,const qxl300_surface *src,const unsigned short *s){
 if(!p||!d||!qxl300_surface_ok(dst)||p->dst!=dst->id)return -1;
 qxl300_plan checked;
 if(qxl300_plan_draw(p->op,dst,src,p->target,p->source.left,p->source.top,p->color,&checked)!=1)return -1;
 if(checked.target.left!=p->target.left||checked.target.top!=p->target.top||checked.target.right!=p->target.right||checked.target.bottom!=p->target.bottom)return -1;
 if(p->op!=QXL300_FILL&&(!s||p->src!=src->id||checked.source.right!=p->source.right||checked.source.bottom!=p->source.bottom||((s==d)!=(src->id==dst->id))||(s==d&&src->pitch!=dst->pitch)))return -1;
 unsigned w=p->target.right-p->target.left,h=p->target.bottom-p->target.top;
 for(unsigned i=0;i<h;i++){
  unsigned y=(p->op!=QXL300_FILL&&s==d&&p->target.top>p->source.top)?h-1-i:i;
  unsigned short *dr=d+(p->target.top+y)*(dst->pitch/2)+p->target.left;
  if(p->op==QXL300_FILL){for(unsigned x=0;x<w;x++)dr[x]=(unsigned short)p->color;continue;}
  const unsigned short *sr=s+(p->source.top+y)*(src->pitch/2)+p->source.left;
  for(unsigned j=0;j<w;j++){unsigned x=(s==d&&p->target.left>p->source.left)?w-1-j:j;dr[x]=sr[x];}
 }
 return 0;
}
#endif
