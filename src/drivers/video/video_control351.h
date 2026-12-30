#ifndef REDE_VIDEO_CONTROL351_H
#define REDE_VIDEO_CONTROL351_H
#include "video_modes351.h"
/* Kernel-only contract. query must describe verified scanout AND compositor
 * bindings; set must prepare/commit both, return only after readback and
 * support idempotent restoration of a previously reported mode even when
 * query temporarily fails; ctx must remain attached to that same backend
 * throughout a trial. Never
 * register set until framebuffer ownership, mapping and redraw are safe.
 * Calls are serialized in supervisor context, never in the PIT ISR. */
typedef struct {
    void *ctx;
    int (*query)(void *,video351_catalog *);
    int (*set)(void *,const video351_mode *);
    video351_catalog catalog;
    video351_mode previous,target;
    uint32_t generation,owner,token,started,state,last;
    uint32_t backend,adapter,scanout;
} video351_control;
static inline uint32_t v351_next(uint32_t n){return ++n?n:1;}
static inline int v351_catalog_eq(const video351_catalog *a,const video351_catalog *b){
    if(a->size!=b->size||a->abi!=b->abi||a->backend!=b->backend||a->flags!=b->flags||
       a->count!=b->count||a->active!=b->active||a->adapter!=b->adapter||a->scanout!=b->scanout)return 0;
    for(unsigned i=0;i<sizeof a->monitor_name;i++)
        if(a->monitor_name[i]!=b->monitor_name[i])return 0;
    for(unsigned i=0;i<a->count;i++)if(!v351_mode_eq(&a->modes[i],&b->modes[i]))return 0;
    return 1;
}
static inline int v351_refresh(video351_control *c){
    video351_catalog n={0};
    int bad=!c->query||c->query(c->ctx,&n)||!v351_catalog_valid(&n);
    if(bad)n=(video351_catalog){0};
    else {
        /* Do not expose tail garbage or advertise unsupported callbacks. */
        for(unsigned i=n.count;i<V351_MAX;i++)n.modes[i]=(video351_mode){0};
        if(!c->set)n.flags&=~V351_SWITCH;
    }
    if(!v351_catalog_eq(&n,&c->catalog)){
        c->catalog=n;c->generation=v351_next(c->generation);
    }
    return bad?-1:0;
}
static inline int v351_matches(video351_control *c,const video351_mode *m){
    return !v351_refresh(c)&&c->catalog.backend==c->backend&&c->catalog.adapter==c->adapter&&
           c->catalog.scanout==c->scanout&&v351_mode_eq(&c->catalog.modes[c->catalog.active],m);
}
static inline unsigned v351_restore(video351_control *c,unsigned reason){
    int ok=v351_matches(c,&c->previous);
    /* A backend identity change is never grounds to write to another adapter. */
    if(!ok&&c->set&&(!c->catalog.size||(c->catalog.backend==c->backend&&
       c->catalog.adapter==c->adapter&&c->catalog.scanout==c->scanout))){
        int rc=c->set(c->ctx,&c->previous);
        ok=v351_matches(c,&c->previous)&&!rc;
    }
    c->owner=0;
    c->state=ok?V351_IDLE:V351_FAULT;
    c->last=ok?reason:V351_RECOVERY_FAILED;
    return c->last;
}
static inline unsigned v351_poll(video351_control *c,uint32_t now){
    if(c->state!=V351_TRIAL)return V351_OK;
    if(now-c->started>=V351_TIMEOUT)return v351_restore(c,V351_EXPIRED);
    if(!v351_matches(c,&c->target))return v351_restore(c,V351_LOST);
    return V351_OK;
}
static inline unsigned v351_begin(video351_control *c,uint32_t owner,uint32_t now,
                                  uint32_t generation,unsigned mode){
    (void)v351_poll(c,now);
    if(c->state==V351_FAULT)return V351_RECOVERY_FAILED;
    if(c->state==V351_TRIAL)return V351_BUSY;
    if(!owner)return V351_NOT_OWNER;
    if(v351_refresh(c))return V351_UNAVAILABLE;
    if(generation!=c->generation)return V351_STALE;
    if(mode>=c->catalog.count)return V351_INVALID;
    if(mode==c->catalog.active)return V351_SAME;
    if(!(c->catalog.flags&V351_SWITCH)||!c->set)return V351_UNSUPPORTED;
    c->previous=c->catalog.modes[c->catalog.active];c->target=c->catalog.modes[mode];
    c->backend=c->catalog.backend;c->adapter=c->catalog.adapter;c->scanout=c->catalog.scanout;
    c->owner=owner;c->token=v351_next(c->token);c->started=now;c->state=V351_TRIAL;
    int rc=c->set(c->ctx,&c->target);
    if(rc||!v351_matches(c,&c->target))return v351_restore(c,V351_APPLY_FAILED);
    c->last=V351_OK;return V351_OK;
}
static inline unsigned v351_finish(video351_control *c,uint32_t owner,uint32_t token,
                                   uint32_t now,int keep){
    unsigned rc=v351_poll(c,now);
    if(rc)return rc;
    if(c->state==V351_FAULT)return V351_RECOVERY_FAILED;
    if(c->state!=V351_TRIAL)return V351_INVALID;
    if(!owner||owner!=c->owner)return V351_NOT_OWNER;
    if(token!=c->token)return V351_STALE;
    if(!keep)return v351_restore(c,V351_CANCELLED);
    c->owner=0;c->state=V351_IDLE;c->last=V351_CONFIRMED;
    return c->last;
}
static inline void v351_drop(video351_control *c,uint32_t owner){
    if(c->state==V351_TRIAL&&(!owner||owner==c->owner))(void)v351_restore(c,V351_CANCELLED);
}
static inline void v351_view(video351_control *c,uint32_t owner,uint32_t now,video351_view *out){
    (void)v351_poll(c,now);
    if(c->state!=V351_TRIAL)(void)v351_refresh(c);
    *out=(video351_view){0};
    out->catalog=c->catalog;out->generation=c->generation;out->state=c->state;
    out->last=c->last;
    if(c->state==V351_TRIAL){
        out->owned=owner&&owner==c->owner;out->token=out->owned?c->token:0;
        out->remaining=V351_TIMEOUT-(now-c->started);
    }
}
#endif
