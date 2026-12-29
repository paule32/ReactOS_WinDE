/* Standalone, dynamically validated PE entry points. The existing cooperative GUI/network
 * app protocols are not executable entry points and must not be called as such. */
static fat32 *boot_dos_volume288(void *ctx,const char *path,int write,ul32 *epoch)
{
    shell_state54 *s=ctx;return ul_shell_dos_volume288(&s->service,path,write,epoch);
}
static fat32 *boot_dos_removable343(void *ctx,char drive)
{
    shell_state54 *s=ctx;
    ul32 generation;
    return s->service.usb_fs?
           s->service.usb_fs(s->service.usb_ctx,drive,0,&generation):0;
}
static int boot_dos_output288(void *ctx,const char *text,ul32 n)
{
    shell_state54 *s=ctx;
    if(desktop153==s){
        if(!s->service.messagebox193)return 0;
        rede_messagebox193 m={.type=MB_OK|MB_ICONINFORMATION,.caption="DOS21 Output"};
        for(ul32 off=0;off<n;){
            unsigned k=0;while(off<n&&k<sizeof m.text-1){char c=text[off++];m.text[k++]=c?c:' ';}
            m.text[k]=0;(void)s->service.messagebox193(&m);
        }
        return 1;
    }
    if(active!=s)return 0;
    /* Output from a directly invoked process (rather than a DOS21 EXEC child)
     * goes to the currently visible VGA text console. Use the current mode. */
    unsigned mode=s->display211.mode213,cols=display213_cols(mode),rows=display213_rows(mode);
    if(!rows)return 0;
    unsigned cells=cols*rows;
    volatile ul16 *v=(volatile ul16*)0xb8000;
    out8(0x3d4,0x0e);unsigned pos=(unsigned)in8(0x3d5)<<8;
    out8(0x3d4,0x0f);pos|=in8(0x3d5);if(pos>=cells)pos=0;
    for(ul32 i=0;i<n;i++){
        unsigned c=(ul8)text[i];
        if(c=='\r')pos-=pos%cols;
        else if(c=='\n')pos+=cols-pos%cols;
        else if(c==8){if(pos)pos--;}
        else v[pos++]=(ul16)(0x0700u|(c>=32?c:' '));
        if(pos>=cells){for(unsigned j=0;j<cells-cols;j++)v[j]=v[j+cols];
            for(unsigned j=cells-cols;j<cells;j++)v[j]=0x0720;
            pos=cells-cols;}
    }
    out8(0x3d4,0x0e);out8(0x3d5,(ul8)(pos>>8));out8(0x3d4,0x0f);out8(0x3d5,(ul8)pos);
    return 1;
}
static int boot_dos_control288(void *ctx,ul_process *p)
{
    shell_state54 *s=ctx;
    if(active==s&&s->pid==p->pid)return 1;
    if(desktop153==s){
        for(unsigned i=0;i<GRAPH_LIMIT238;i++)if(graph159[i]&&graph159[i]->kind==7&&graph159[i]->app.pid==p->pid)return 1;
        for(unsigned i=0;i<GUI_LIMIT;i++)if(s->gui[i].kind==GUI_CONSOLE&&s->gui[i].app.pid==p->pid)return 1;
    }
    return 0;
}
static void dos_invoker288(shell_state54 *s,ul_invoker50 *inv,int resident)
{
    *inv=s->invoke;inv->service.loader=0;inv->service.modules=0;inv->service.fs=0;
    inv->service.ui=0;inv->service.extension=0;inv->service.extension_ctx=0;
    inv->service.dos_standalone288=DOS288_STANDALONE;inv->service.dos_resident_call288=(unsigned)resident;
}
static int boot_dos_callback288(void *ctx,ul_process *p,ul32 address,const ul32 *args,ul32 *out)
{
    shell_state54 *s=ctx;ul_invoker50 inv;
    if(p->state!=UL_RESIDENT||s->dos_depth288>=2)return 0;
    dos_invoker288(s,&inv,1);s->dos_depth288++;
    int ok=ul_call_entry50(&inv,p->pid,address,args,7,0,out);
    s->dos_depth288--;
    if(!ok){(void)ul_process_exit(&s->processes,p->pid,0xffffffffu);(void)ul_process_reap(&s->processes,p->pid);}
    return ok;
}
#include "dos_exec289.h"
static unsigned dos_open289(shell_state54 *s,const char *name,int gui,ul8 **image,
                            ul32 *n,ul32 *base,unsigned *sub,int *linked)
{
    ul_backend *b=&s->processes.ops;
    dos_exec_source289 source={s,boot_dos_volume288,&s->iso,b,boot_dos_removable343};
    unsigned rc=dos_image_load289(&source,name,gui,image,n);
    if(rc)return rc;
    ul_pe *pe=b->alloc(b->ctx,sizeof *pe);
    rc=pe?dos_image_validate289(*image,*n,pe,base,sub):8;
    if(!rc){
        if(linked) *linked=pe->dir[1][0]!=0;
        else if(pe->dir[1][0]){
            ul8 *mapped=b->alloc(b->ctx,pe->size);
            if(!mapped)rc=8;
            else{
                if(!ul_pe_map(*image,*n,pe,mapped,pe->size,*base)||!dos_imports386(pe,mapped))rc=11;
                b->release(b->ctx,mapped);
            }
        }
    }
    if(pe)b->release(b->ctx,pe);
    if(rc){b->release(b->ctx,*image);*image=0;}
    return rc;
}
/* FEDE retains its ABI number, but is a dynamic eligibility probe now. */
static unsigned boot_dos_catalog288(void *ctx,const char *name)
{
    shell_state54 *s=ctx;ul8 *image=0;ul32 n,base;unsigned sub=0;
    unsigned env=boot_dos21_287(s,0);
    if((env!=DOS21_GUI287&&env!=DOS21_TEXT287)||s->service.format_pending)return 0;
    if(dos_open289(s,name,env==DOS21_GUI287,&image,&n,&base,&sub,0))return 0;
    s->processes.ops.release(s->processes.ops.ctx,image);
    return sub;
}
static unsigned boot_dos_exec288(void *ctx,ul_process *parent,const char *name,ul32 *result,ul32 *resident)
{
    shell_state54 *s=ctx;
    unsigned env=boot_dos21_287(s,0),sub=0;
    if(env!=DOS21_TEXT287&&env!=DOS21_GUI287)return 5;
    if(s->dos_depth288>=2||s->service.format_pending)return 5;
    ul_backend *b=&s->processes.ops;ul8 *image=0;ul32 n=0,base=0;
    int linked=0;
    unsigned rc=dos_open289(s,name,env==DOS21_GUI287,&image,&n,&base,&sub,&linked);
    if(sub&&sub!=(env==DOS21_GUI287?DOS21_WIN32_PE287:DOS21_DOS32_PE287)){
        if(image)b->release(b->ctx,image);
        if(env==DOS21_GUI287&&s->service.messagebox193){rede_messagebox193 m={.type=MB_OK|MB_ICONERROR,.caption="Application Error",.text="This DOS32 application cannot run under WIN32."};(void)s->service.messagebox193(&m);}
        return 11;
    }
    if(rc)return rc;
    ul_loader50 *loader=0;
    ul_process *p;
    if(linked){
        loader=b->alloc(b->ctx,sizeof *loader);
        if(!loader){b->release(b->ctx,image);return 8;}
        dos_link_source386 source={image,n,app_image70,s};
        p=dos_link_spawn386(loader,&s->processes,&s->shared.platform,&s->shared,
                            &s->service.fs,base,&source);
        if(!p){
            unsigned failure=loader->spawn_error229;
            b->release(b->ctx,loader);
            return failure==UL_SPAWN_IMPORT229||failure==UL_SPAWN_PE229?11:8;
        }
    }else{
        p=ul_process_create(&s->processes,image,n,base);
        b->release(b->ctx,image);
        if(!p)return 8;
    }
    ul_dos_state288 *state=ul_dos_state_get288(&s->processes,p,1);
    rc=8;
    if(!state) goto done;
    state->parent=parent->pid;
    ul_invoker50 inv;dos_invoker288(s,&inv,0);
    if(linked)inv.service.dos_standalone288=DOS386_LINKED;
    s->dos_depth288++;
    int ok=ul_exec50(&inv,p->pid,result);
    s->dos_depth288--;
    rc=ok?0:11;
    ul_dos_append288(&s->processes,parent,state->output,state->output_len);
    if(state->output_dropped){ul_dos_state288 *dst=ul_dos_state_get288(&s->processes,parent,0);if(dst)dst->output_dropped=1;}
    if(ok&&p->state==UL_RESIDENT){*resident=p->pid;return 0;}
done:
    if(p->state!=UL_EXITED)(void)ul_process_exit(&s->processes,p->pid,0);
    if(loader){
        (void)ul_loader_destroy50(loader);
        b->release(b->ctx,loader);
    }
    (void)ul_process_reap(&s->processes,p->pid);
    return rc;
}
