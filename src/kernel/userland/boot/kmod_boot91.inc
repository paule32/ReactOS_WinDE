/* Trusted build-embedded PE32 modules. No user-supplied Ring-0 code. */
#include "../../kmod/runtime91.h"
#include "../../kmod/broker91.h"
#include "../../kmod/dispatch91.h"
#include "kmod_images91.h"
#include "kmod_files91.h"
typedef struct {kmod_runtime91 runtime;kmod_broker91 broker;} boot_kmods91;
static boot_kmods91 *boot_kmods;
static int kprotect91(void*c,void*p,size_t n,unsigned flags){boot_env50*e=c;ul32 a=(ul32)(uintptr_t)p; if((a&4095)||a<ARENA||a>=ARENA+ARENA_SIZE||!n||n>ARENA+ARENA_SIZE-a)return -1;ul32*pt=phys(e,e->directory[ARENA>>22]&PTE_ADDR);if(!pt)return -1;for(ul32 i=0;i<n;i+=4096){ul32 j=(a+i-ARENA)>>12;pt[j]=(pt[j]&PTE_ADDR)|(flags?1u:0u)|(flags&2?2u:0u);}flush();return 0;}
/* The prefix and allocator metadata are outside all protected image pages. */
static void *kalloc91(void*c,size_t n){if(!n||n>ARENA_SIZE-8192)return 0;void*raw=allocate(c,(ul32)n+8192);if(!raw)return 0;ul32 a=((ul32)(uintptr_t)raw+4099u)&~4095u;((void**)a)[-1]=raw;return (void*)a;}
static void kfree91(void*c,void*p,size_t n){void*raw=((void**)p)[-1];if(!kprotect91(c,p,n,3))release(c,raw);}
static void kmods_boot91(boot_env50*e){boot_kmods=allocate(e,sizeof(*boot_kmods));if(!boot_kmods)return;zero(boot_kmods,sizeof(*boot_kmods));kmod_runtime91*r=&boot_kmods->runtime;r->memory=(kmod_memory91){e,kalloc91,kfree91,kprotect91};kmod_broker_init91(&boot_kmods->broker,r);pe_dispatch91_set(&boot_kmods->broker);int id=kmod_image_register91(r,kmod_peloader91,sizeof kmod_peloader91);if(id>=0&&!kmod_load91(&r->manager,(unsigned)id))message("KMOD91 PELOADER RUNNING\n");else message("KMOD91 PELOADER UNAVAILABLE - STATIC FALLBACK\n");if(kmod_image_register91(r,kmod_probe91,sizeof kmod_probe91)<0)message("KMOD91 PROBE REGISTER FAILED\n");}
static void kmods_iso91(boot_env50*e,iso_fs55*fs){if(!boot_kmods)return;message(kmod_marker91);message("\n");for(unsigned i=0;i<sizeof kmod_files91/sizeof kmod_files91[0];i++){iso_node55 n;if(!iso_lookup55(fs,kmod_files91[i].path,&n)||n.size!=kmod_files91[i].size||(n.flags&2))continue;ul8*p=allocate(e,n.size);if(!p)continue;if(!iso_read55(fs,&n,0,p,n.size)){release(e,p);continue;}ul8 hash[32];sha256_sum75(p,n.size,hash);unsigned diff=0;for(unsigned j=0;j<32;j++)diff|=hash[j]^kmod_files91[i].hash[j];if(diff||kmod_image_register91(&boot_kmods->runtime,p,n.size)<0){release(e,p);message("KMOD91 MEDIA REJECTED\n");}else message("KMOD91 MEDIA REGISTERED\n");}}
static int kmods_cleanup91(boot_env50*e){if(!boot_kmods)return 1;pe_dispatch91_set(0);kmod_manager91*m=&boot_kmods->runtime.manager;for(unsigned i=m->count;i>0;i--)while(m->slots[i-1].owners){if(kmod_unload91(m,i-1)){message("KMOD91 STOP FAILED - ARENA RETAINED\n");return 0;}}release(e,boot_kmods);boot_kmods=0;return 1;}
static void kmod_output91(void*c,const char*s){rede_app70*r=c;while(*s&&r->length<sizeof r->output-1)r->output[r->length++]=(ul8)*s++;if(r->length<sizeof r->output)r->output[r->length++]='\n';}
static int kmod_app91(rede_app70*r){if(r->op!=APP70_START||!boot_kmods)return 0;r->length=0;if(!kmod_command91(&boot_kmods->runtime,r->program,r->input,kmod_output91,r))return 0;r->status=APP70_DONE;return 1;}
