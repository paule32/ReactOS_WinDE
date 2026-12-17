/* The native NIC owns the single listener. Every accepted TCP handle is
 * assigned to exactly one PE process by the existing socket ownership table.
 * No client pointer or pixel buffer is shared with the local desktop. */
#ifdef REDE_RDP278
#include "../../../userland/shell32/heap.h"
static int remote_run278(shell_state54 *,remote_slot278 *,ul32);
static void remote_free278(shell_state54 *,remote_slot278 *);
extern ul32 remote_files278(ul_shell54 *,ul_platform43 *,ul32,ul32,unsigned);
static ul32 remote_call278(void *ctx,ul_platform43 *p,ul32 space,ul32 fn,ul32 a,ul32 b)
{
    remote_slot278 *w=ctx;
    ul_shell54 *svc=w->svc;

    if(fn==REDE_NET70){
        if(space!=w->space)return REDE54_ERR;
        rede_net70 r;
        if(!ul_copy46(p,space,a,&r,sizeof r,0)||r.handle!=w->socket||
           (r.op!=N70_TCP_SEND&&r.op!=N70_TCP_RECV))return REDE54_ERR;
    }else if(fn!=REDE_VM_ALLOC&&fn!=REDE_VM_FREE){
        if(!w->account)return REDE54_ERR;
        if(fn==REDE_BREAK263 && space!=w->space && !a && !b)return 0;
        if(fn==REDE54_FS)return remote_files278(svc,p,space,a,w->account);
        if(fn==REDE56_CD){
            rede_cd56 r;
            static const char prefix[]="D:/WIN32/PROJECT/";
            if(!ul_copy46(p,space,a,&r,sizeof r,0)||(r.op!=R56_STAT&&r.op!=R56_READ))return REDE54_ERR;
            unsigned i=0;
            while(prefix[i]){if(r.path[i]!=prefix[i])return REDE54_ERR;i++;}
            for(;i<sizeof r.path&&r.path[i];i++)
                if(r.path[i]=='/'||r.path[i]=='\\'||r.path[i]==':'||
                   (r.path[i]=='.'&&r.path[i-1]=='.'))return REDE54_ERR;
            if(i==sizeof r.path)return REDE54_ERR;
        }else if(fn!=REDE54_DATE)return REDE54_ERR;
    }
    return ul_shell_service54(svc,p,space,fn,a,b);
}
static int tcp278(shell_state54 *s,unsigned op,unsigned handle)
{
    rede_net70 r={.version=REDE_NET70_ABI,.op=op,.handle=handle,.port=3389};
    if(!s->service.net_call70||s->service.net_call70(&r))return -1;
    return r.result?r.result:(int)r.handle;
}
static void remote_end278(shell_state54 *s,remote_slot278 *w)
{
    if(w->account)zero(&s->tray279.rows[w->account-1],sizeof(remote_stats284));
    app_release117(s,&w->app);
    remote_free278(s,w);
    zero(w,sizeof *w);
}
static void remote_stop278(shell_state54 *s)
{
    for(unsigned i=0;i<16;i++){
        remote_slot278 *w=s->remote+i;
        remote_end278(s,w);
    }
    if(s->listener278)tcp278(s,N70_TCP_ABORT,s->listener278);
    s->listener278=0;
}
static void remote_accept278(shell_state54 *s,unsigned socket)
{
    unsigned i=0,j=0,used=0;
    for(unsigned k=0;k<16;k++)used+=s->remote[k].app.pid!=0;
    if(s->tray279.paused || used>=s->tray279.limit)goto reject;
    while(i<16&&s->remote[i].app.pid)++i;
    while(j<NET117_OWNERS&&s->service.net_owners117[j].space)++j;
    if(i==16||j==NET117_OWNERS||s->service.format_pending)goto reject;
    remote_slot278 *w=s->remote+i;
    if(!app_start_slot160(s,&w->app,"RDPSRV  EXE",0,NET_WIN232)){
        message("RDP278 PE LOAD FAILED\n");
        goto reject;
    }
    ul_process *proc=ul_process_find(&s->processes,w->app.pid);
    if(!proc){app_release117(s,&w->app);goto reject;}
    w->space=proc->space;
    w->socket=socket;
    w->svc=&s->service;
    w->app.invoke.service.extension=remote_call278;
    w->app.invoke.service.extension_ctx=w;
    s->service.net_owners117[j]=(net_owner117){proc->space,socket};
    message("RDP278 CLIENT\n");
    return;
reject:
    /* ABORT alone drops the socket silently, leaving a forwarded client waiting. */
    (void)tcp278(s,N70_TCP_CLOSE,socket);
    (void)tcp278(s,N70_TCP_ABORT,socket);
}
static void remote_tick278(shell_state54 *s,unsigned now)
{
    if(!s||!s->service.net_call70||!s->service.net_tracking117||
       (int)(now-s->due278)<0)return;
    s->due278=now+1;
    if(!s->listener278){
        int h=tcp278(s,N70_TCP_LISTEN,1u<<16); /* primary adapter */
        if(h<=0){
            if(!s->retry279)message("RDP279 WAIT NETWORK/PORT\n");
            s->retry279=1;
            s->due278=now+100;
            return;
        }
        s->retry279=0;
        s->listener278=(unsigned)h;
        message("RDP278 LISTEN 3389\n");
    }
    int accepted=tcp278(s,N70_TCP_ACCEPT,s->listener278);
    if(accepted>0)remote_accept278(s,(unsigned)accepted);
    else if(accepted!=N70_AGAIN){
        remote_stop278(s);
        s->retry279=1;
        message("RDP279 LISTENER LOST\n");
        s->due278=now+100;
        return;
    }
    for(unsigned i=0;i<16;i++){
        remote_slot278 *w=s->remote+((s->first278+i)%16);
        if(!w->app.pid)continue;
        rede_app70 r={.version=REDE_APP70_ABI,.op=w->stepped?APP70_STEP:APP70_START};
        w->stepped=1;
        for(unsigned j=0;j<4;j++){
            r.input[j]=(char)(w->socket>>(j*8));
            r.input[j+4]=(char)(now>>(j*8));
        }
        r.input[8]=(char)w->account;
        app_run117(s,&w->app,&r);
        if(!w->app.pid){remote_end278(s,w);message("RDP278 END\n");continue;}
        if(w->account && r.length==4+sizeof(remote_stats284)){
            remote_stats284 *row=&s->tray279.rows[w->account-1];
            for(unsigned k=0;k<sizeof *row;k++)((ul8*)row)[k]=r.output[4+k];
            continue;
        }
        if(w->account && r.length==5){
            ul32 va=0;
            for(unsigned k=0;k<4;k++)va|=(ul32)r.output[1+k]<<(k*8);
            if(!remote_run278(s,w,va))remote_end278(s,w);
            continue;
        }
        unsigned user=r.output[0];
        if(!user)continue;
        int valid=!w->account&&user<=REDE_RDP278;
        for(unsigned j=0;j<16;j++)if(s->remote[j].account==user)valid=0;
        if(valid){w->account=user;message("RDP278 LOGIN\n");}
        else remote_end278(s,w);
    }
    s->first278=(s->first278+1)%16;
}

/* Called only by the local supervisor, never exported as a PE syscall.
 * 278 is the idle slice. Control commands run synchronously in idle context.
 * No pending or authenticated client is evicted by an admission change. */
static remote_view279 *remote_control279(shell_state54 *s,unsigned now,unsigned command)
{
    remote_view279 *v=&s->tray279;
    if(!v->capacity)v->limit=v->capacity=REDE_RDP278;
    switch(command){
    case 278:
        if(!s->stopped279)remote_tick278(s,now);
        break;
    case 279: /* start */
        if(!s->stopped279)break;
        s->stopped279=s->retry279=0;
        s->due278=now;
        message("RDP279 START\n");
        break;
    case 280: /* stop */
    case 281: /* restart */
        remote_stop278(s);
        s->stopped279=command==280;
        s->retry279=0;
        s->due278=now;
        message(s->stopped279?"RDP279 STOP\n":"RDP279 RESTART\n");
        break;
    case 282:
        if(v->limit>1)--v->limit;
        break;
    case 283:
        if(v->limit<v->capacity)++v->limit;
        break;
    case 284:
        v->paused=!v->paused;
        message(v->paused?"RDP279 PAUSE ACCEPT\n":"RDP279 RESUME ACCEPT\n");
        break;
    }
    v->accounts=v->active=v->pending=0;
    for(unsigned k=0;k<16;k++){
        remote_slot278 *w=s->remote+k;
        if(!w->app.pid)continue;
        if(!w->account){++v->pending;continue;}
        v->accounts|=1u<<(w->account-1);
        ++v->active;
    }
    v->state=s->stopped279?0:s->listener278?(v->active?4:2):s->retry279?3:1;
    return v;
}
#endif
