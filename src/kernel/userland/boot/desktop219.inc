/* Live dBASE -> GUI, QEMU/Bochs standard VGA only. The BIOS has queried
 * the exact RGB565 LFB; no real-mode BIOS call from protected mode. */
static void dispi_put219(ul16 index, ul16 value)
{
    __asm__ volatile("outw %0,%1"::"a"(index),"Nd"((ul16)0x1ce));
    __asm__ volatile("outw %0,%1"::"a"(value),"Nd"((ul16)0x1cf));
}
static ul16 dispi_get219(ul16 index)
{
    ul16 value;
    __asm__ volatile("outw %0,%1"::"a"(index),"Nd"((ul16)0x1ce));
    __asm__ volatile("inw %1,%0":"=a"(value):"Nd"((ul16)0x1cf));
    return value;
}
#include "vga_graph219.h"

static int gui_adapter219(ul32 fb)
{
    /* Do not program unrelated I/O hardware or trust an arbitrary BAR. */
    for(unsigned d=0;d<32;d++)for(unsigned f=0;f<8;f++){
        ul32 dev=0x80000000u|(d<<11)|(f<<8);
        if(pci_read56(dev,0)==0x11111234u && (pci_read56(dev,8)>>16)==0x0300u &&
           (pci_read56(dev,4)&2u) && (pci_read56(dev,0x10)&~15u)==fb)
            return vga_graph_supported219();
    }
    return 0;
}
static int gui_idle219(shell_state54 *s)
{
    if(!s || s->service.swap_active144 || s->service.foreground141 ||
       s->service.format_pending || s->service.format_space197 ||
       s->app70.pid || s->ftp117.pid)return 0;
    ul_process *old=ul_process_find(&s->processes,s->pid);
    if(!old || old->state!=UL_READY)return 0;
    for(unsigned i=0;i<GUI_LIMIT;i++)if(s->gui[i].id || s->gui[i].app.pid ||
        s->gui[i].command141.pid)return 0;
    for(unsigned i=0;i<UL_PROCESS_LIMIT;i++)if(s->processes.slots[i].pid && s->processes.slots[i].state!=UL_RESIDENT &&
        s->processes.slots[i].pid!=s->pid)return 0;
    return 1;
}
static void gui_policy_abort219(shell_state54 *s)
{
    app_slot117 *w=&desktop_policy219;
    if(w->pid){
        ul_process *p=ul_process_find(&s->processes,w->pid);
        if(p){
            (void)ul_process_exit(&s->processes,p->pid,0);
            if(!ul_loader_destroy50(w->loader)){
                message("GUI219 POLICY CLEANUP FAILED - LOADER RETAINED\n");return;
            }
            (void)ul_process_reap(&s->processes,w->pid);
        }
    }
    if(w->loader)release(s->env,w->loader);
    zero(w,sizeof *w);
}
static int gui_policy_prepare219(shell_state54 *s)
{
    app_slot117 *w=&desktop_policy219;
    w->loader=allocate(s->env,sizeof *w->loader);
    if(!w->loader)return 0;
    zero(w->loader,sizeof *w->loader);
    w->invoke=s->invoke;
    w->invoke.service.loader=w->loader;
    w->invoke.service.extension=desktop_syscall153;
    w->invoke.service.extension_ctx=s;
    ul_process *p=ul_spawn_source50(w->loader,&s->processes,&s->shared.platform,&s->shared,
        &s->service.fs,"DBASE      /WDMHOST EXE",0,"DBASE      ",ul_dll_invoke50,&w->invoke,
        gui_image386,s);
    if(!p){gui_policy_abort219(s);return 0;}
    w->pid=p->pid;
    wdm_request153 r={.version=WDM153_ABI,.op=WDM153_INIT,
        .work_width=WDM153_WORK_W,.work_height=WDM153_WORK_H};
    if(!desktop_exchange153(s,&r)){gui_policy_abort219(s);return 0;}
    return 1;
}
static int gui_available220(void)
{
    const volatile ul32 *bi=(const volatile ul32*)0x4000u;
    ul32 fb=bi[11];
    return bi[12]==0x39313247u && fb>=0x80000000u && fb<=0xfff15000u &&
           !(fb&4095u) && gui_adapter219(fb);
}
static int boot_start_gui219(boot_env50 *e)
{
    shell_state54 *s=active?active:amiga_state174;
    int from_amiga=s && s==amiga_state174;
    if(!s || s->env!=e || !s->service.cd || desktop153 || desktop_policy219.loader)return REDE219_GUI_RESOURCES;
    if(!gui_idle219(s))return REDE219_GUI_BUSY;
    const volatile ul32 *bi=(const volatile ul32*)0x4000u;
    ul32 fb=bi[11];
    if(from_amiga ? bi[4]!=1u || bi[6]!=1600u || bi[7]!=800u || bi[8]!=600u : !gui_available220())
        return REDE219_GUI_UNSUPPORTED;
    if(!gui_policy_prepare219(s))return REDE219_GUI_RESOURCES;
    /* No shell state is changed unless the hardware accepts the new mode. */
    restore248(&s->display211.bold);
    if(!from_amiga && !vga_graph_start219((volatile ul16*)(uintptr_t)fb)){
        gui_policy_abort219(s);return REDE219_GUI_UNSUPPORTED;
    }
    /* Reuse the supervisor, disk and existing module bindings. */
    s->service.present=0;s->service.present50=0;s->service.present60=0;s->service.present213=0;
    s->service.clipboard_base143=0;s->service.clipboard_size143=0;
    s->service.folder_clip_base193=0;s->service.folder_clip_size193=0;
    ul_process *old=ul_process_find(&s->processes,s->pid);
    if(old){
        ul_net_release117(&s->service,old->space);
        if(s->service.pcm_call187){
            rede_pcm187 audio={0};audio.version=PCM187_ABI;audio.op=PCM189_CLOSE;audio.queued=old->space;
            (void)s->service.pcm_call187(&audio,0);
        }
        (void)ul_process_exit(&s->processes,s->pid,0);
        if(ul_loader_destroy50(&s->loader)) (void)ul_process_reap(&s->processes,s->pid);
        else message("GUI219 OLD SHELL RETIRED - LOADER RETAINED\n");
    }
    s->pid=0;
    s->service.shell_space70=desktop_policy219.loader->space;
    s->service.gui_call=0;s->service.app_call70=0;s->service.swap_call144=0;
    s->service.messagebox193=e->messagebox193;
    boot_video_init351(s);
    ul_registry_restore336(&s->service);
    wallpaper_restore336(s);
    active=0;amiga_state174=0;desktop153=s;desktop_policy_failed159=0;
    desktop_font156(s);desktop_assets157(s);desktop_mono158(s);
    message("GUI219 LIVE DESKTOP READY\n");
    return 1;
}
