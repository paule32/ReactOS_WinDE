/* Shared kernel-side bootstrap allocator. */
#define ARENA 0x56000000u
#ifndef ARENA_SIZE
#define ARENA_SIZE (512u*1024u)
#endif
#define BLOCK_SIZE 16u
#define PTE_ADDR 0xfffff000u
typedef struct {ul32 *directory,*esp0,*idt;ul32 (*pa)(void*);void (*pf)(void*,ul32);ul32 *free_pages,*total_pages,*ticks;const ul8 *pmm_bitmap;} boot_env50;
typedef struct {ul32 size,used,unused1,unused2;} block50;
static void message(const char*s){while(*s){ul8 c=(ul8)*s++;__asm__ volatile("outb %0,$0xe9"::"a"(c));}}
static ul32 cr3(void){ul32 v;__asm__ volatile("mov %%cr3,%0":"=r"(v));return v;}
static void flush(void){ul32 v=cr3();__asm__ volatile("mov %0,%%cr3"::"r"(v):"memory");}
static void *phys(void*c,ul32 a){(void)c;return a>=0x200000u&&a<0x10000000u?(void*)a:0;}
static void zero(void*p,ul32 n){ul8*b=p;while(n--)*b++=0;}
static int arena_start(boot_env50*e){ul32 table,*pt,i;if(e->directory[ARENA>>22])return 0;table=e->pa(e);if(!table)return 0;pt=phys(e,table);if(!pt){e->pf(e,table);return 0;}zero(pt,4096);for(i=0;i<ARENA_SIZE/4096;i++){ul32 a=e->pa(e);if(!a)goto failed;pt[i]=a|3;}e->directory[ARENA>>22]=table|3;flush();((block50*)ARENA)->size=ARENA_SIZE;((block50*)ARENA)->used=0;return 1;
 failed:while(i)e->pf(e,pt[--i]&PTE_ADDR);e->pf(e,table);return 0;}
static void arena_stop(boot_env50*e){ul32 table=e->directory[ARENA>>22]&PTE_ADDR,*pt=phys(e,table);e->directory[ARENA>>22]=0;flush();if(!pt)return;for(ul32 i=0;i<ARENA_SIZE/4096;i++)if(pt[i]&1)e->pf(e,pt[i]&PTE_ADDR);e->pf(e,table);}
static void*allocate(void*c,ul32 n){(void)c;if(!n||n>ARENA_SIZE-BLOCK_SIZE)return 0;n=((n+15u)&~15u)+BLOCK_SIZE;for(ul32 a=ARENA;a<ARENA+ARENA_SIZE;){block50*b=(void*)a;if(b->size<BLOCK_SIZE||b->size>ARENA+ARENA_SIZE-a)return 0;if(!b->used&&b->size>=n){if(b->size-n>=32){block50*z=(void*)(a+n);z->size=b->size-n;z->used=0;b->size=n;}b->used=1;return (void*)(a+BLOCK_SIZE);}a+=b->size;}return 0;}
static void release(void*c,void*p){(void)c;if(!p)return;for(ul32 a=ARENA;a<ARENA+ARENA_SIZE;){block50*b=(void*)a;if(b->size<BLOCK_SIZE||b->size>ARENA+ARENA_SIZE-a)return;if((void*)(a+BLOCK_SIZE)==p){b->used=0;break;}a+=b->size;}for(ul32 a=ARENA;a<ARENA+ARENA_SIZE;){block50*b=(void*)a;ul32 n=a+b->size;if(n<ARENA+ARENA_SIZE&&!b->used&&!((block50*)n)->used){b->size+=((block50*)n)->size;continue;}a=n;}}
