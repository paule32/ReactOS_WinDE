#include "platform43.h"
#define P 1u
#define W 2u
#define U 4u
#define ADDR 0xfffff000u
static void clear(void*p,ul32 n){ul8*q=p;while(n--)*q++=0;}
static void *memalloc(void*c,ul32 n){ul_platform43*t=c;return t->alloc(t->ctx,n);}
static void memfree(void*c,void*p){ul_platform43*t=c;t->release(t->ctx,p);}
static ul32 page(ul_platform43*t){ul32 a=t->page_alloc(t->ctx);if(!a)return 0;if((a&4095)||!t->phys(t->ctx,a)){t->page_free(t->ctx,a);return 0;}clear(t->phys(t->ctx,a),4096);return a;}
static int create(void*c,ul32*out){ul_platform43*t=c;ul32 a,i,*d;/* Existing supervisor PDEs (heap, UI, framebuffer) stay reserved. */
 for(i=UL_USER_LOW>>22;i<UL_USER_HIGH>>22;i++){if(t->kernel_dir[i]&U)return 0;}
 a=page(t);if(!a)return 0;d=t->phys(t->ctx,a);for(i=0;i<1024;i++)d[i]=t->kernel_dir[i]&~U;*out=a;return 1;}
static int map(void*c,ul32 a,ul32 va,const ul8*src,ul32 n,ul32 flags){ul_platform43*t=c;ul32 *d=t->phys(t->ctx,a),i,j,b,*pt,k;ul8*p;if(!d||!n||(n&4095)||(va&4095)||va<UL_USER_LOW||va>=UL_USER_HIGH||n>UL_USER_HIGH-va||(flags&0xa0000000u)==0xa0000000u)return 0;for(i=0;i<n;i+=4096){j=(va+i)>>22;k=((va+i)>>12)&1023;if(!d[j]){b=page(t);if(!b)return 0;d[j]=b|P|W|U;}if((d[j]&(P|U))!=(P|U))return 0;pt=t->phys(t->ctx,d[j]&ADDR);if(!pt||pt[k])return 0;b=page(t);if(!b)return 0;p=t->phys(t->ctx,b);if(src){ul32 x;for(x=0;x<4096;x++)p[x]=src[i+x];}pt[k]=b|P|U|((flags&0x80000000u)?W:0);}return 1;}
static void destroy(void*c,ul32 a){ul_platform43*t=c;ul32*d=t->phys(t->ctx,a),i,j,*pt;if(!d)return;for(i=UL_USER_LOW>>22;i<UL_USER_HIGH>>22;i++){if((d[i]&(P|U))!=(P|U))continue;pt=t->phys(t->ctx,d[i]&ADDR);for(j=0;j<1024;j++)if(pt[j]&P)t->page_free(t->ctx,pt[j]&ADDR);t->page_free(t->ctx,d[i]&ADDR);}t->page_free(t->ctx,a);}
int ul_platform_backend(ul_platform43*t,ul_backend*b){if(!t||!b||!t->kernel_dir||!t->page_alloc||!t->page_free||!t->phys||!t->alloc||!t->release)return 0;*b=(ul_backend){t,memalloc,memfree,create,map,destroy};return 1;}
int ul_fat_image(fat32*fs,const char*path,const ul_backend*b,ul8**out,ul32*n){fatfile f;ul8*m;u32 got;if(!out||!n)return 0;*out=0;*n=0;if(!fs||!path||!b||!b->alloc||!b->release||fat_open(fs,path,&f)||!f.size||f.size>UL_MAX_IMAGE)return 0;m=b->alloc(b->ctx,f.size);if(!m)return 0;if(fat_read(&f,m,f.size,&got)||got!=f.size){b->release(b->ctx,m);return 0;}*out=m;*n=f.size;return 1;}
ul_process*ul_fat_spawn(ul_processes*t,fat32*fs,const char*path,ul32 base){ul8*m;ul32 n;ul_process*p;if(!t||!ul_fat_image(fs,path,&t->ops,&m,&n))return 0;p=ul_process_create(t,m,n,base);t->ops.release(t->ops.ctx,m);return p;}

int ul_user_range(ul_platform43*t,ul32 space,ul32 va,ul32 n,int write){ul32*d,*pt,a,last,need=P|U|(write?W:0);if(!t||!n||va<UL_USER_LOW||va>=UL_USER_HIGH||n>UL_USER_HIGH-va)return 0;d=t->phys(t->ctx,space);if(!d)return 0;last=(va+n-1)&ADDR;for(a=va&ADDR;;a+=4096){ul32 pde=d[a>>22];if((pde&need)!=need||(pde&128))return 0;pt=t->phys(t->ctx,pde&ADDR);if(!pt||(pt[(a>>12)&1023]&need)!=need)return 0;if(a==last)return 1;}}
