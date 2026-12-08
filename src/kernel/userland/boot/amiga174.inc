/* Amiga boot has a separate process set and a strictly scoped ISO namespace. */
#include "../../../userland/amiga/amiga174.h"
static shell_state54 *amiga_state174;
#define AMIGA_DIR174 "AMIGA      /APPS       "
static int amiga_image174(void*ctx,const char*path,const ul_backend*b,ul8**out,ul32*n){
 shell_state54*s=ctx;const char*prefix=AMIGA_DIR174 "/";const char*packed=0;*out=0;*n=0;
 for(unsigned i=0;i<24;i++)if(path[i]!=prefix[i])return 0;
 const char*name=path+24;const char*actual=path;
 if(app_equal70(name,"AMISHELLEXE"))packed="AMISHELLEXE";
 else if(app_equal70(name,"WDM     DLL"))packed="AWDM    DLL";
 else if(app_equal70(name,"FORMAT  EXE"))packed="AFORMAT EXE";
 else if(app_equal70(name,"MKDIR   EXE"))packed="AMKDIR  EXE";
 else if(app_equal70(name,"DIR     EXE"))packed="ADIR    EXE";
 else if(app_equal70(name,"KERNEL32DLL")){packed=name;actual="DBASE      /KERNEL32DLL";}
 else if(app_equal70(name,"CABINET DLL")){packed=name;actual="DBASE      /CABINET DLL";}
 if(!packed)return 0;
 for (unsigned i = 0; i < sizeof net_images70 / sizeof net_images70[0]; i++) {
  if (!app_equal70(packed, net_images70[i].packed)) {
   continue;
  }
  if (!iso_image55(&s->iso, actual, b, out, n)) {
   return 0;
  }
  ul8 hash[32];
  sha256_sum75(*out, *n, hash);
  unsigned diff = 0;
  for (unsigned j = 0; j < 32; j++) {
   diff |= hash[j] ^ net_images70[i].hash[j];
  }
  if (*n != net_images70[i].size || diff) {
   b->release(b->ctx, *out);
   *out = 0;
   *n = 0;
   return 0;
  }
  return 1;
 }
 return 0;
}
static int boot_amiga174(boot_env50*e){
 if(amiga_state174)return 1;
 if(started||!valid_env(e))return 0;
 started=1;
 if(!arena_start(e))return 0;
 shell_state54*s=allocate(e,sizeof(*s));if(!s){arena_stop(e);return 0;}zero(s,sizeof(*s));s->env=e;install_gate(s);
 ul_platform43 raw={e,e->directory,e->pa,e->pf,phys,allocate,release};if(!ul_shared_init50(&s->shared,&raw)||!ul_process_init(&s->processes,&s->shared.backend))goto fail;
 s->invoke.service.platform=&s->shared.platform;s->invoke.service.processes=&s->processes;s->invoke.service.loader=&s->loader;s->invoke.service.extension=ul_shell_service54;s->invoke.service.extension_ctx=&s->service;s->invoke.enter=ul_cpu_enter46;s->invoke.esp0=e->esp0;
 s->service.disk=&s->disk;s->service.read=ata_pio_read;s->service.write=ata_pio_write;s->service.probe=probe;s->service.date=date;s->service.beep=beep;
 s->cd=(atapi55){0x170,0x376,0,0,0};int iso=atapi_probe55(&s->cd)&&iso_mount_capacity55(&s->iso,&s->cd,atapi_read55,s->cd.blocks);
 if(!iso&&ahci_boot56(e,&s->sata))iso=iso_mount_capacity55(&s->iso,&s->sata,ahci_read56,s->sata.blocks);
 if(!iso)goto fail;
 s->service.cd=&s->iso;
 ul_process*p=ul_spawn_source50(&s->loader,&s->processes,&s->shared.platform,&s->shared,&s->service.fs,AMIGA_DIR174 "/AMISHELLEXE",0,AMIGA_DIR174,ul_dll_invoke50,&s->invoke,amiga_image174,s);
 if(!p)goto fail;
 s->pid=p->pid;s->service.shell_space70=p->space;amiga_state174=s;message("AMIGA174 RING3 SHELL /AMIGA/APPS/AMISHELL.EXE READY\n");return 1;
 fail:desktop_stop153(s);message("AMIGA174 PE HOST UNAVAILABLE\n");return 0;
}
static int amiga_exchange174(shell_state54*s,amiga174*r){
 ul_process*p=ul_process_find(&s->processes,s->pid);ul32 result,va=UL_STACK_TOP-UL_STACK_SIZE;
 return p&&ul_copy46(&s->shared.platform,p->space,va,r,sizeof *r,1)&&ul_call_entry50(&s->invoke,p->pid,p->entry,&va,1,0,&result)&&!result&&ul_copy46(&s->shared.platform,p->space,va,r,sizeof *r,0)&&r->count>=0&&r->count<=A174_ROWS&&r->len>=0&&r->len<=A174_INPUT;
}
static int amiga_output174(shell_state54*s,amiga174*r,rede_app70*q){
 unsigned n=q->length<sizeof r->output-1?q->length:sizeof r->output-1;for(unsigned i=0;i<n;i++)r->output[i]=(char)q->output[i];r->output[n]=0;
 r->success=q->status==APP70_RUNNING?2u:q->status==APP70_DONE?1u:0u;r->op=A174_RESULT;
 return amiga_exchange174(s,r);
}
static int amiga_command174(shell_state54*s,amiga174*r){
 const char*name=app_equal70(r->program,"FORMAT.EXE")?"FORMAT  EXE":app_equal70(r->program,"MKDIR.EXE")?"MKDIR   EXE":app_equal70(r->program,"DIR.EXE")?"DIR     EXE":0;
 rede_app70 q={0};q.version=REDE_APP70_ABI;q.op=APP70_START;
 for(unsigned i=0;i<sizeof q.program;i++)q.program[i]=r->program[i];
 for(unsigned i=0;i<sizeof q.input;i++)q.input[i]=r->argument[i];
 q.program[sizeof q.program-1]=0;q.input[sizeof q.input-1]=0;
 app_slot117 slot={0};slot.loader=allocate(s->env,sizeof(*slot.loader));int ok=1;
 if(name&&slot.loader){char path[36]=AMIGA_DIR174 "/";for(unsigned i=0;i<12;i++)path[24+i]=name[i];zero(slot.loader,sizeof(*slot.loader));slot.invoke=s->invoke;slot.invoke.service.loader=slot.loader;
  ul_process*p=ul_spawn_source50(slot.loader,&s->processes,&s->shared.platform,&s->shared,&s->service.fs,path,0,AMIGA_DIR174,ul_dll_invoke50,&slot.invoke,amiga_image174,s);
  if(p){slot.pid=p->pid;s->service.foreground141++;
   for(unsigned step=0;step<1760;step++){(void)app_run117(s,&slot,&q);if(q.status!=APP70_RUNNING)break;if(!amiga_output174(s,r,&q)){ok=0;break;}q.op=APP70_STEP;}
   if(q.status==APP70_RUNNING)app_error70(&q,"Amiga application step limit.\n");
  }else app_error70(&q,"Amiga application unavailable.\n");
  app_release117(s,&slot);
 }else{if(slot.loader)release(s->env,slot.loader);app_error70(&q,"Amiga application unavailable.\n");}
 return ok&&amiga_output174(s,r,&q);
}
static int amiga_snapshot174(amiga174*r){
 amiga_wm174*m=&r->wm;unsigned seen=0;
 if(m->front < -1||m->front>=A174_WINDOWS||m->shell_slot < -1||m->shell_slot>=A174_WINDOWS||m->selected_window < -1||m->selected_window>=A174_WINDOWS||m->selection < -1||m->selection>14||m->menu < -1||m->menu>2||m->hover < -1||m->hover>2||m->drag < -3||m->drag>=A174_WINDOWS||m->screen_top<36||m->screen_top>541||m->mx<36||m->mx>=764||m->my<m->screen_top||m->my>=564||m->dirty<0||m->dirty>2||m->dirty_slot < -1||m->dirty_slot>=A174_WINDOWS||(m->dirty==2&&m->dirty_slot<0))return 0;
 for(int i=0;i<A174_WINDOWS;i++){int j=m->order[i];if(j<0||j>=A174_WINDOWS||(seen&(1u<<j)))return 0;seen|=1u<<j;amiga_window174*v=&m->win[i];if(v->open!=0&&v->open!=1)return 0;if(v->open&&(v->kind<0||v->kind>15||v->x < -800||v->x>800||v->y < -600||v->y>600||v->w<150||v->w>800||v->h<90||v->h>600||v->sx<0||v->sx>10000||v->sy<0||v->sy>20000||v->selected < -1||v->selected>14))return 0;}
 if(m->front>=0&&!m->win[m->front].open)return 0;
 if(m->shell_slot>=0&&(!m->win[m->shell_slot].open||m->win[m->shell_slot].kind!=15))return 0;
 r->input[r->len]=0;r->program[15]=0;r->argument[255]=0;for(int i=0;i<r->count;i++)r->lines[i][A174_COLS]=0;
 return 1;
}
static int boot_amiga_event174(amiga174*r){
 shell_state54*s=amiga_state174;if(!s||!r)return 0;
 unsigned op=r->op;if(op!=A174_KEY&&op!=A174_WM_INIT&&op!=A174_MOUSE)return 0;
 if(!amiga_exchange174(s,r)||r->op!=op||!amiga_snapshot174(r))return 0;
 if(op==A174_KEY&&r->program[0]){if(!amiga_command174(s,r)||r->op!=A174_RESULT||!amiga_snapshot174(r))return 0;}
 return 1;
}
