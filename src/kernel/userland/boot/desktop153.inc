/* Optional graphical desktop host, independent of the dBASE shell. Only
 * hash-bound PE images from the ISO are admitted. It owns no hardware
 * mappings, and has no access to the shell's disk/network/clipboard API. */
#include "../../../userland/wdm/wdm.h"
_Static_assert(sizeof(wdm_request153)==68,"WDM153 wire layout");
static shell_state54 *desktop153;
static ul32 desktop_syscall153(void*ctx,ul_platform43*p,ul32 space,ul32 fn,ul32 a,ul32 b){
 shell_state54*s=ctx;(void)p;
 return s&&space==s->loader.space&&fn==REDE_WDM153_VERSION&&!a&&!b?WDM153_ABI:REDE54_ERR;
}
static void desktop_stop153(shell_state54*s){
 boot_env50*e=s->env;desktop153=0;
 if(s->pid){ul_process*p=ul_process_find(&s->processes,s->pid);if(p){
  ul32 pid=p->pid;
  if(p->state!=UL_EXITED)ul_process_exit(&s->processes,pid,0);
  (void)ul_loader_destroy50(&s->loader);(void)ul_process_reap(&s->processes,pid);
 }}
 e->idt[0x80*2]=s->gate_lo;e->idt[0x80*2+1]=s->gate_hi;
 if(s->sata.pa)ahci_release56(e,&s->sata);
 release(e,s);arena_stop(e);
}
static int desktop_exchange153(shell_state54*s,wdm_request153*r){
 ul_process*p=ul_process_find(&s->processes,s->pid);ul32 result,va=UL_STACK_TOP-UL_STACK_SIZE;
 if(!p||!ul_copy46(&s->shared.platform,p->space,va,r,sizeof *r,1)||
    !ul_call_entry50(&s->invoke,p->pid,p->entry,&va,1,0,&result)||result)return 0;
 wdm_request153 q;
 if(!ul_copy46(&s->shared.platform,p->space,va,&q,sizeof q,0))return 0;
 /* The process cannot change the identity or inputs of a kernel request. */
 const ul8*a=(const ul8*)r,*b=(const ul8*)&q;
 for(unsigned i=0;i<48;i++)if(a[i]!=b[i])return 0;
 r->result=q.result;r->rx=q.rx;r->ry=q.ry;r->rw=q.rw;r->rh=q.rh;return 1;
}
static int desktop_rect153(const wdm_request153*r){return r->rx>=0&&r->rx<=WDM153_MAX_X&&r->ry>=0&&r->ry<=WDM153_MAX_Y&&r->rw>=64&&r->rw<=WDM153_WORK_W&&r->rh>=48&&r->rh<=600;}
static int desktop_reply153(const wdm_request153*r){
 unsigned n=(unsigned)r->result;
 switch(r->op){
 case WDM153_WHEEL:return r->a>=-128&&r->a<=127&&r->result==r->a*3;
 case WDM153_FRAME:return n<=3||(!r->flags&&n>16&&n<32&&(n&3u)!=3u&&(n&12u)!=12u);
 case WDM153_TOGGLE:return n==1&&desktop_rect153(r)&&(r->flags?(r->rx==r->a&&r->ry==r->b&&r->rw==r->c&&r->rh==r->d):(!r->rx&&!r->ry&&r->rw==800&&r->rh==566));
 case WDM153_MOVE:return n<=1&&desktop_rect153(r)&&r->rw==r->w&&r->rh==r->h;
 case WDM153_SIZE:return n==1&&desktop_rect153(r);
 case WDM153_CYCLE:return n<=WDM155_MAX_WINDOWS&&(n?((unsigned)r->a&(1u<<n))!=0:r->a==0);
 default:return 0;
 }
}
/* Atlas address shared with compositor.asm; only kernel-owned memory. */
#define UI_ATLAS156 ((ul8*)0x54722000u)
#define UI_BYTES156 (3u*95u*257u)
static void desktop_font156(shell_state54*s){
 const volatile ul32*n=(const volatile ul32*)NATIVE_LOAD_BASE;
 UI_ATLAS156[UI_BYTES156]=0;
 if(n[0]!=0x344e4452u||n[1]!=1||n[0x9c/4]!=0x36464e55u||n[0xa0/4]<NATIVE_LOAD_BASE||n[0xa0/4]>=NATIVE_CODE_END)return;
 iso_node55 f;
 if(!iso_lookup55(&s->iso,"/data/fonts/micross.ttf",&f)||(f.flags&2)||!f.size||f.size>1024u*1024u){message("UI156 MICROSS.TTF MISSING - BITMAP FALLBACK\n");return;}
 ul8*bytes=allocate(s->env,f.size);if(!bytes)return;
 int ok=iso_read55(&s->iso,&f,0,bytes,f.size)&&((int(*)(ul8*,const ul8*,ul32))(uintptr_t)n[0xa0/4])(UI_ATLAS156,bytes,f.size)>0;
 release(s->env,bytes);
 if(ok){UI_ATLAS156[UI_BYTES156]=1;message("UI156 MICROSOFT SANS SERIF READY\n");}
 else message("UI156 FONT INVALID - BITMAP FALLBACK\n");
}
static int boot_desktop153(boot_env50*e){
 if(desktop153)return 1;
 if(started||!valid_env(e))return 0;
 started=1;
 if(!arena_start(e))return 0;
 shell_state54*s=allocate(e,sizeof(*s));if(!s){arena_stop(e);return 0;}
 zero(s,sizeof(*s));s->env=e;install_gate(s);
 ul_platform43 raw={e,e->directory,e->pa,e->pf,phys,allocate,release};
 if(!ul_shared_init50(&s->shared,&raw)||!ul_process_init(&s->processes,&s->shared.backend))goto fail;
 s->invoke.service.platform=&s->shared.platform;s->invoke.service.processes=&s->processes;s->invoke.service.loader=&s->loader;
 s->invoke.service.extension=desktop_syscall153;s->invoke.service.extension_ctx=s;s->invoke.enter=ul_cpu_enter46;s->invoke.esp0=e->esp0;
 s->cd=(atapi55){0x170,0x376,0,0,0};
 int iso=atapi_probe55(&s->cd)&&iso_mount_capacity55(&s->iso,&s->cd,atapi_read55,s->cd.blocks);
 if(!iso&&ahci_boot56(e,&s->sata))iso=iso_mount_capacity55(&s->iso,&s->sata,ahci_read56,s->sata.blocks);
 if(!iso)goto fail;
 s->service.cd=&s->iso;
 desktop_font156(s);
 ul_process*p=ul_spawn_source50(&s->loader,&s->processes,&s->shared.platform,&s->shared,&s->service.fs,"DBASE      /WDMHOST EXE",0,"DBASE      ",ul_dll_invoke50,&s->invoke,app_image70,s);
 if(!p)goto fail;
 s->pid=p->pid;
 wdm_request153 r={.version=WDM153_ABI,.op=WDM153_INIT};
 if(!desktop_exchange153(s,&r))goto fail;
 desktop153=s;message("WDM153 RING3 READY\n");return 1;
 fail:message("WDM153 ISO HOST UNAVAILABLE - KERNEL FALLBACK\n");desktop_stop153(s);return 0;
}
static int boot_desktop_event153(wdm_request153*r){
 if(!desktop153||!r||r->version!=WDM153_ABI||r->op<WDM153_WHEEL||r->op>WDM153_CYCLE)return 0;
 if(desktop_exchange153(desktop153,r)&&desktop_reply153(r))return 1;
 message("WDM153 HOST FAILED - KERNEL FALLBACK\n");desktop_stop153(desktop153);return 0;
}
