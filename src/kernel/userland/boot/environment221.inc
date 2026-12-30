/* GUI -> other environment. The same supervisor owns the disk, registry,
 * device bindings and arena. Only an idle GUI policy may be retired.
 * Retro transitions are two phase; the old GUI stays live until rendering
 * and any target PE shell have succeeded. */
#define TEXT221 1u
#define C64221 3u
#define AMIGA221 4u
#define POWER228 5u
#define COMMIT221 0x100u
#define ABORT221 0x200u
static unsigned environment_prepared221;
static int gui_switch_idle221(shell_state54 *s)
{
    if(!s || s->service.video351.state==V351_TRIAL || !desktop_policy219.pid || !desktop_policy219.loader || s->pid ||
       s->service.swap_active144 || s->service.foreground141 || s->service.format_pending ||
       s->service.format_space197 || s->service.gui_documents || s->app70.pid || s->ftp117.pid)
        return 0;
    for(unsigned i=0;i<GRAPH_LIMIT238;i++)if(graph159[i])return 0;
    for(unsigned i=0;i<GUI_LIMIT;i++)if(s->gui[i].id || s->gui[i].app.pid || s->gui[i].command141.pid)return 0;
    for(unsigned i=0;i<UL_PROCESS_LIMIT;i++)if(s->processes.slots[i].pid && s->processes.slots[i].state!=UL_RESIDENT &&
        s->processes.slots[i].pid!=desktop_policy219.pid)return 0;
    return 1;
}
static void environment_shell_callbacks221(shell_state54 *s)
{
    s->invoke.service.loader=&s->loader;
    s->invoke.service.extension=ul_shell_service54;
    s->invoke.service.extension_ctx=&s->service;
}
static void environment_text_callbacks221(shell_state54 *s)
{
    s->service.memory_info=memory_info142;s->service.memory_ctx=s;
    s->service.swap_call144=swap_call144;s->service.swap_ctx144=s;
    s->service.gui_call=gui_call;s->service.gui_ctx=s;
    s->gui_next=1;
    s->service.app_call70=app_call70;s->service.app_ctx70=s;
    s->service.dma_audit115=dma115;s->service.dma_ctx115=s;
    s->service.present=present;s->service.present50=present50;
    s->service.present60=present60;s->service.present213=present213;
    s->service.ui=s;s->service.messagebox193=0;
}
static void environment_retire_target221(shell_state54 *s)
{
    if(s->pid){
        ul_process *p=ul_process_find(&s->processes,s->pid);
        if(p){(void)ul_process_exit(&s->processes,p->pid,0);
            if(ul_loader_destroy50(&s->loader))(void)ul_process_reap(&s->processes,s->pid);
        }
        s->pid=0;
    }
    if(amiga_state174==s)amiga_state174=0;
    s->service.shell_space70=desktop_policy219.loader->space;
    s->service.present=0;s->service.present50=0;s->service.present60=0;s->service.present213=0;
    s->service.gui_call=0;s->service.app_call70=0;s->service.swap_call144=0;
    s->service.messagebox193=s->env->messagebox193;
}
static void environment_commit221(shell_state54 *s,unsigned target)
{
#ifdef REDE_RDP278
    remote_stop278(s);
#endif
    v351_drop(&s->service.video351,0);
    wallpaper_drop361(s);
    s->service.video_ticks351=0;
    gui_policy_abort219(s);
    desktop153=0;
    pending160=0;
    if(target!=TEXT221){
        s->service.clipboard_base143=0;s->service.clipboard_size143=0;
        s->service.folder_clip_base193=0;s->service.folder_clip_size193=0;
    }
    if(target==TEXT221)active=s;
    if(target==AMIGA221)amiga_state174=s;
    if(target==C64221)s->service.shell_space70=0;
    environment_prepared221=0;
}
static int text_hardware221(void)
{
    const volatile ul32 *bi=(const volatile ul32*)0x4000u;
    ul16 id=dispi_get219(0);
    return bi[12]==0x39313247u && bi[11]==bi[5] && bi[6]==1600u &&
        id>=0xb0c2u && id<=0xb0c5u && (dispi_get219(4)&0x41u)==0x41u &&
        *(const volatile ul32*)0x4100u==0x31323254u &&
        bi[13]>=0xc0000u && bi[13]<=0xff000u && font214_available();
}
static int text_restore221(void)
{
    const volatile ul32 *bi=(const volatile ul32*)0x4000u;
    const vga_graph_save219 *save=(const vga_graph_save219*)0x4104u;
    const ul8 *rom=(const ul8*)(uintptr_t)bi[13];
    vga_graph_restore219(save);
    /* Restore the firmware's VGA DAC and original 8x16 CP437 font. */
    out8(0x3c6,*(const volatile ul8*)0x4448u);
    out8(0x3c8,0);
    for(unsigned i=0;i<768;i++)out8(0x3c9,((const volatile ul8*)0x4148u)[i]);
    font59_regs r;font59_enter(&r);
    unsigned map=save->seq[3],a=font59_base(((map>>2)&3u)|((map>>3)&4u)),b=font59_base((map&3u)|((map>>2)&4u));
    for(unsigned c=0;c<256;c++)for(unsigned j=0;j<16;j++){
        font59_write(a+c*32u+j,rom[c*16u+j]);
        if(a!=b)font59_write(b+c*32u+j,rom[c*16u+j]);
    }
    int ok=1;
    for(unsigned c=0;c<256;c++)for(unsigned j=0;j<16;j++)if(font59_read(a+c*32u+j)!=rom[c*16u+j]||
        (a!=b&&font59_read(b+c*32u+j)!=rom[c*16u+j]))ok=0;
    font59_leave(&r);
    return ok && !(dispi_get219(4)&1u) && font59_get(0x3d4,1)==79 && (font59_get(0x3d4,9)&31u)==15;
}
static int environment_text221(shell_state54 *s)
{
    if(!text_hardware221())return 0;
    s->service.clipboard_base143=0;s->service.clipboard_size143=0;
    s->service.folder_clip_base193=0;s->service.folder_clip_size193=0;
    environment_shell_callbacks221(s);
    environment_text_callbacks221(s);
    ul_process *p=ul_spawn_source50(&s->loader,&s->processes,&s->shared.platform,&s->shared,
        &s->service.fs,"DBASE      /SHELL32 EXE",0,"DBASE      ",ul_dll_invoke50,&s->invoke,iso_image55,&s->iso);
    if(!p){environment_retire_target221(s);return 0;}
    s->pid=p->pid;s->service.shell_space70=p->space;
    zero(&s->display211,sizeof s->display211);
    if(!text_restore221())goto fail;
    ul32 result,init[4]={0};
    clock_last152=clock_read152();init[1]=clock_last152;init[2]=(ul32)gui_available220();
    clock_next152=s->env->ticks?*s->env->ticks+100u:0;
    if(!call(s,REDE54_INIT,init,&result)||result)goto fail;
    environment_commit221(s,TEXT221);
    return 1;
fail:
    /* A failed target init must not strand the old GUI in text mode. */
    (void)vga_mode213(&s->display211,0);
    (void)vga_graph_start219((volatile ul16*)(uintptr_t)((const volatile ul32*)0x4000u)[5]);
    environment_retire_target221(s);
    return 0;
}
static int environment_amiga221(shell_state54 *s)
{
    environment_shell_callbacks221(s);
    ul_process *p=ul_spawn_source50(&s->loader,&s->processes,&s->shared.platform,&s->shared,
        &s->service.fs,AMIGA_DIR174 "/AMISHELLEXE",0,AMIGA_DIR174,ul_dll_invoke50,&s->invoke,amiga_image174,s);
    if(!p)return 0;
    s->pid=p->pid;s->service.shell_space70=p->space;amiga_state174=s;
    return 1;
}
static int environment_c64221(shell_state54 *s)
{
    iso_node55 f;
    /* C64 and the fallback boot bundle deliberately share this staging slot.
     * At this point SHELL32 can be loaded from the mounted ISO if needed. */
    if(!iso_lookup55(&s->iso,"/C64/chargen-901225-01.bin",&f)||(f.flags&2)||f.size!=4096u)return 0;
    volatile ul32 *header=(volatile ul32*)0x78000u;
    header[0]=0;
    if(!iso_read55(&s->iso,&f,0,(void*)0x78008u,4096u))return 0;
    header[1]=4096;header[0]=0x52343643u;
    return 1;
}
/* QEMU/SeaBIOS PC and Q35: locate the enabled PM I/O BAR instead of
 * blindly writing a fixed port. QEMU implements S5 with SLP_TYP=0. */
static unsigned power_port228(void)
{
    for(unsigned d=0;d<32;d++)for(unsigned f=0;f<8;f++){
        ul32 dev=0x80000000u|(d<<11)|(f<<8),id=pci_read56(dev,0);
        unsigned base=0;
        if(id==0x71138086u && (pci_read56(dev,0x80)&1u))
            base=pci_read56(dev,0x40)&0xffc0u;
        else if(id==0x29188086u && (pci_read56(dev,0x44)&0x80u))
            base=pci_read56(dev,0x40)&0xff80u;
        /* Only the standard QEMU/SeaBIOS PM ranges are supported. */
        if(base==0x600u||base==0xb000u)return base+4u;
    }
    return 0;
}
static int power_prepare228(shell_state54 *s)
{
    unsigned port=power_port228();
    if(ul_transfer_busy300(&s->service)||!port||!ul_registry_flush228(&s->service)||ata_pio_flush(&s->disk))return 0;
#ifdef REDE_USB_KERNEL69
    if(usb_media && usb_media->device){
        if(usb_storage_sync69(usb_media->device)||!usb_media_stop69(usb_media))return 0;
    }
#endif
    cache_report291();
    message("POWER228 REGISTRY AND STORAGE SYNC OK\n");
    return (int)port;
}
static void retire_amiga_shell(shell_state54 *s, ul_loader50 *loader, ul32 pid)
{
    ul_process *old=ul_process_find(&s->processes,pid);
    if (!old) return;
    ul_net_release117(&s->service,old->space);
    (void)ul_process_exit(&s->processes,pid,0);
    if (ul_loader_destroy50(loader)) (void)ul_process_reap(&s->processes,pid);
}
static int amiga_to_text(shell_state54 *s)
{
    if (!text_hardware221()) return 0;
    ul_loader50 *old=allocate(s->env,sizeof *old);
    if (!old) return 0;
    *old=s->loader;
    ul32 old_pid=s->pid,old_space=s->service.shell_space70;
    zero(&s->loader,sizeof s->loader);
    environment_shell_callbacks221(s);
    environment_text_callbacks221(s);
    ul_process *p=ul_spawn_source50(&s->loader,&s->processes,&s->shared.platform,&s->shared,
        &s->service.fs,"DBASE      /SHELL32 EXE",0,"DBASE      ",ul_dll_invoke50,&s->invoke,iso_image55,&s->iso);
    if (p) {
        s->pid=p->pid;
        s->service.shell_space70=p->space;
        zero(&s->display211,sizeof s->display211);
        ul32 result,init[4]={0};
        clock_last152=clock_read152();init[1]=clock_last152;init[2]=(ul32)gui_available220();
        clock_next152=s->env->ticks?*s->env->ticks+100u:0;
        if (text_restore221() && call(s,REDE54_INIT,init,&result) && !result) {
            s->invoke.service.loader=old;
            retire_amiga_shell(s,old,old_pid);
            s->invoke.service.loader=&s->loader;
            release(s->env,old);
            amiga_state174=0;
            active=s;
            message("AMIGA WORKBENCH TO DBASE\n");
            return 1;
        }
        restore248(&s->display211.bold);
        retire_amiga_shell(s,&s->loader,s->pid);
        (void)vga_graph_start219((volatile ul16*)(uintptr_t)((const volatile ul32*)0x4000u)[5]);
    }
    s->loader=*old;
    release(s->env,old);
    s->pid=old_pid;
    s->service.shell_space70=old_space;
    s->service.present=0;s->service.present50=0;s->service.present60=0;s->service.present213=0;
    s->service.gui_call=0;s->service.app_call70=0;s->service.swap_call144=0;
    return 0;
}
static int switch_from_amiga(shell_state54 *s,unsigned op)
{
    unsigned target=op&255u;
    if (op==C64221+ABORT221 && environment_prepared221==C64221) {
        environment_prepared221=0;
        return 1;
    }
    if (op==C64221+COMMIT221 && environment_prepared221==C64221) {
        retire_amiga_shell(s,&s->loader,s->pid);
        s->pid=s->service.shell_space70=0;
        amiga_state174=0;
        environment_prepared221=0;
        message("AMIGA WORKBENCH TO C64\n");
        return 1;
    }
    if (op!=target || environment_prepared221 || target<1 || target>3 ||
        format_slot179.pid || ul_transfer_busy300(&s->service)) return 0;
    app_stop_slot141(s,&s->app70);
    app_stop_slot141(s,&s->ftp117);
    if (!gui_idle219(s)) return 0;
    if (target==TEXT221) return amiga_to_text(s);
    if (target==2) return boot_start_gui219(s->env)==1;
    if (!environment_c64221(s)) return 0;
    environment_prepared221=C64221;
    return 1;
}
static int boot_switch_environment221(unsigned op)
{
    shell_state54 *s=desktop153;
    unsigned target=op&255u;
    if(target==POWER228 && op==POWER228 && active && !s)
        return gui_idle219(active)?power_prepare228(active):0;
    if(!s)return amiga_state174?switch_from_amiga(amiga_state174,op):0;
    if(op&ABORT221){
        if(environment_prepared221!=target)return 0;
        if(target==AMIGA221)environment_retire_target221(s);
        environment_prepared221=0;return 1;
    }
    if(op&COMMIT221){
        if(environment_prepared221!=target)return 0;
        environment_commit221(s,target);return 1;
    }
    if(environment_prepared221||!gui_switch_idle221(s))return 0;
    if(target==POWER228)return power_prepare228(s);
    if(s->service.mounted&&s->service.fs.write&&ata_pio_flush(&s->disk))return 0;
    if(!boot_video_reset391(s))return 0;
    if(target==TEXT221)return environment_text221(s);
    if(target==C64221){if(ul_transfer_busy300(&s->service)||!environment_c64221(s))return 0;}
    else if(target==AMIGA221){if(!environment_amiga221(s))return 0;}
    else return 0;
    environment_prepared221=target;return 1;
}
