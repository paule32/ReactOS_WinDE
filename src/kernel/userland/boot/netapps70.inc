/* Run only build-bound cooperative PE32 applications. Untrusted arbitrary
 * executables cannot be run on this non-preemptive ring-3 trampoline. */
static int app_equal70(const char*a,const char*b){while(*a&&*b&&*a==*b){a++;b++;}return *a==*b;}
static int app_image70(void*ctx,const char*path,const ul_backend*b,ul8**out,ul32*n){
 shell_state54*s=ctx;const char*prefix="DBASE      /";*out=0;*n=0;
 for(unsigned i=0;i<12;i++)if(!path[i]||path[i]!=prefix[i])return 0;
 for(unsigned i=0;i<sizeof net_images70/sizeof net_images70[0];i++)if(app_equal70(path+12,net_images70[i].packed)){
  int ok=s->service.cd&&iso_image55(s->service.cd,path,b,out,n);
#ifdef REDE_USB_BOOT69
  if(!ok&&usb_media){ul32 generation=0;fat32*f=usb_media_lookup69(usb_media,'E',0,&generation);if(f&&generation==boot_generation69)ok=ul_fat_image(f,path+12,b,out,n);}
#endif
  if(!ok)return 0;
  ul8 hash[32];sha256_sum75(*out,*n,hash);unsigned diff=0;for(unsigned j=0;j<32;j++)diff|=hash[j]^net_images70[i].hash[j];if(*n!=net_images70[i].size||diff){b->release(b->ctx,*out);*out=0;*n=0;return 0;}return 1;
 }return 0;
}
static void app_cleanup70(shell_state54*s){if(!s->app_loader70)return;ul_process*p=ul_process_find(&s->processes,s->app_pid70);if(p){ul32 pid=p->pid;if(p->state!=UL_EXITED)ul_process_exit(&s->processes,pid,0);(void)ul_loader_destroy50(s->app_loader70);(void)ul_process_reap(&s->processes,pid);}if(s->service.net_call70){rede_net70 r={0};r.version=REDE_NET70_ABI;r.op=N70_RESET;s->service.net_call70(&r);}release(s->env,s->app_loader70);s->app_loader70=0;s->app_pid70=0;}
static int app_error70(rede_app70*r,const char*msg){r->status=APP70_FAILED;r->length=0;while(*msg&&r->length<sizeof r->output)r->output[r->length++]=(ul8)*msg++;return 0;}
static int app_call70(void*ctx,rede_app70*r){shell_state54*s=ctx;ul32 result;
 if(r->op==APP70_START&&s->app_pid70)return app_error70(r,"Another network program is active.\n");
 if(kmod_app91(r))return 0;
 if(r->op==APP70_START){const char*name=0;for(unsigned i=0;i<sizeof net_images70/sizeof net_images70[0];i++)if(net_images70[i].executable&&app_equal70(r->program,net_images70[i].name)){name=net_images70[i].packed;break;}if(!name)return app_error70(r,"Program is not in the trusted network application set.\n");
  char path[24]="DBASE      /";for(unsigned i=0;i<12;i++)path[12+i]=name[i];s->app_loader70=allocate(s->env,sizeof(*s->app_loader70));if(!s->app_loader70)return app_error70(r,"No kernel memory for application.\n");zero(s->app_loader70,sizeof(*s->app_loader70));s->app_invoke70=s->invoke;s->app_invoke70.service.loader=s->app_loader70;
  ul_process*p=ul_spawn_source50(s->app_loader70,&s->processes,&s->shared.platform,&s->shared,&s->service.fs,path,0,"DBASE      ",ul_dll_invoke50,&s->app_invoke70,app_image70,s);if(!p){app_cleanup70(s);return app_error70(r,"Network PE missing, changed, or could not be loaded. Rebuild ISO.\n");}s->app_pid70=p->pid;message("NET70 RING3 APP LOADED\n");
 }
 ul_process*p=ul_process_find(&s->processes,s->app_pid70);if(!p)return app_error70(r,"No network program active.\n");
 /* Request is at the bottom of the mapped 64 KiB user stack. The upper
  * 60 KiB are available to the bounded, build-owned app entry function. */
 ul32 va=UL_STACK_TOP-UL_STACK_SIZE;r->status=APP70_RUNNING;r->length=0;r->prompt[0]=0;
 if(!ul_copy46(&s->shared.platform,p->space,va,r,sizeof *r,1)||!ul_call_entry50(&s->app_invoke70,p->pid,p->entry,&va,1,0,&result)||result||!ul_copy46(&s->shared.platform,p->space,va,r,sizeof *r,0)||r->length>sizeof r->output||r->status<APP70_RUNNING||r->status>APP70_FAILED){app_cleanup70(s);return app_error70(r,"Network program stopped after execution error.\n");}
 /* Password/command input is never echoed back from the child request. */
 zero(r->input,sizeof r->input);ul8 wiped[sizeof(rede_app70)]={0};(void)ul_copy46(&s->shared.platform,p->space,va,wiped,sizeof wiped,1);
 if(r->status>=APP70_DONE||r->op==APP70_STOP){if(r->status<APP70_DONE)r->status=APP70_DONE;app_cleanup70(s);}return 0;
}
