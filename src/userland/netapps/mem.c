/* Read-only PMM and Ring-3 address-space accounting. */
#include "common.h"
#include "../shell32/memory.h"
static rede_memory snapshot;
static unsigned row;
static void count(rede_app70*r,const char*label,uint32_t value){out70(r,label);num70(r,value);out70(r,"\n");}
static int process_rows(rede_app70*r){
 /* Bounded output: even 32 processes cannot truncate the last record. */
 unsigned end=row+8;if(end>snapshot.process_count)end=snapshot.process_count;
 for(;row<end;row++){
  rede_mem_process*p=&snapshot.processes[row];num70(r,p->pid);out70(r,"     ");num70(r,(p->image_bytes+1023)/1024);out70(r,"     ");num70(r,p->mapped_pages*4);out70(r,"     ");num70(r,p->shared_pages*4);out70(r,"\n");
 }
 if(row<snapshot.process_count){r->status=APP70_RUNNING;return 0;}
 return done70(r);
}
int app_entry(rede_app70*r){
 if(r->op==APP70_STEP)return process_rows(r);
 if(r->op!=APP70_START)return done70(r);
 if(eq70(r->input,"/?")){out70(r,"MEM [/P | /D | /F]\n/P process mappings; /D shared DLL pages; /F free page runs.\n");return done70(r);}
 if(*r->input&&!eq70(r->input,"/P")&&!eq70(r->input,"/D")&&!eq70(r->input,"/F"))return fail70(r,"Usage: MEM [/P | /D | /F | /?]");
 snapshot=(rede_memory){0};snapshot.version=REDE_MEMORY_ABI;row=0;
 if(RedeMemoryInfo(&snapshot)||snapshot.version!=REDE_MEMORY_ABI||snapshot.process_count>REDE_MEMORY_PROCESSES||snapshot.free_pages>snapshot.total_pages)return fail70(r,"Memory service unavailable.");
 out70(r,"ReactOS DE Memory Manager\nPMM-managed memory (KiB; excludes reserved RAM)\n");
 count(r,"Total:              ",snapshot.total_pages*4);count(r,"Allocated:          ",(snapshot.total_pages-snapshot.free_pages)*4);count(r,"Free for programs:  ",snapshot.free_pages*4);count(r,"Active processes:   ",snapshot.process_count);
 if(eq70(r->input,"/P")){out70(r,"PID   Image KiB   Mapped KiB   Shared KiB\n");if(snapshot.process_count){r->status=APP70_RUNNING;return 0;}return done70(r);}
 if(eq70(r->input,"/D")||!*r->input){count(r,"Shared DLL physical KiB: ",snapshot.shared_pages*4);count(r,"Shared mappings:         ",snapshot.shared_refs);}
 if(eq70(r->input,"/F")||!*r->input){count(r,"Free pages (4 KiB):     ",snapshot.free_pages);count(r,"Largest free run KiB:   ",snapshot.largest_run*4);}
 return done70(r);
}
