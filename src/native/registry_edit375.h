#ifndef REDE_REGISTRY_EDIT375_H
#define REDE_REGISTRY_EDIT375_H
#include "registry214.h"
#include "../userland/win32/registry160.h"

static inline int reg375_edit_valid(const reg375_edit *r)
{
    if (r->action || !r->key || r->key>REG160_KEYS || r->before>65 || r->length>64 ||
        (r->name[0] && (!reg214_name((const u8 *)r->name) || reg214_eq(r->name,"PrintToken"))))
        return 0;
    if (!r->before && (r->name[0] || r->type!=REG375_SZ))
        return 0;
    if (r->type==REG375_SZ)
    {
        if (!r->length || r->data[r->length-1]) return 0;
        for (unsigned i=0; i+1<r->length; i++)
            if (r->data[i]<32 || r->data[i]>126) return 0;
        return 1;
    }
    return r->type==REG375_BINARY || (r->type==REG375_DWORD && r->length==4);
}

static inline unsigned reg375_find(const u8 *keys, const reg375_edit *r, unsigned *empty)
{
    const u8 *v=keys+REG160_KEYS*40;
    *empty=REG160_VALUES;
    for (unsigned i=0; i<REG160_VALUES; i++, v+=108)
    {
        unsigned key=reg214_get(v);
        if (!key && *empty==REG160_VALUES) *empty=i;
        if (key==r->key && reg214_eq((const char *)v+12,r->name)) return i;
    }
    return REG160_VALUES;
}

static inline int reg375_equal(const u8 *v, unsigned type, unsigned n, const u8 *data)
{
    if (reg214_get(v+4)!=type || reg214_get(v+8)!=n) return 0;
    for (unsigned i=0; i<n; i++)
        if (v[44+i]!=data[i]) return 0;
    return 1;
}

/* Since calls are serialized, the live slot stays stable until publication. */
static inline unsigned reg375_slot(const u8 *live, const reg375_edit *r, unsigned *slot)
{
    if (!reg375_edit_valid(r) || !reg214_get(live+(r->key-1)*40))
        return REG375_INVALID;
    unsigned empty;
    unsigned index=reg375_find(live,r,&empty);
    if (index!=REG160_VALUES)
    {
        const u8 *v=live+REG160_KEYS*40+index*108;
        if (!r->before || !reg375_equal(v,r->type,r->before-1,r->old_data))
            return REG375_CHANGED;
        *slot=index;
        return REG375_SAVED;
    }
    if (r->before) return REG375_CHANGED;
    if (empty==REG160_VALUES) return REG375_FULL;
    *slot=empty;
    return REG375_SAVED;
}

static inline int reg375_branch(u8 *snap, const u8 *live, unsigned key)
{
    unsigned next=reg214_get(snap);
    for (; key>1;)
    {
        const u8 *src=live+(key-1)*40;
        u8 *dest=snap+4+(key-1)*40;
        unsigned parent=reg214_get(src), known=reg214_get(dest);
        if (!parent || parent>=key || !reg214_name(src+4) ||
            (known && (known!=parent || !reg214_eq((const char *)src+4,(const char *)dest+4))))
            return 0;
        if (!known) reg214_copy(dest,src,40);
        if (key>=next) next=key+1;
        key=parent;
    }
    reg214_put(snap,next);
    return 1;
}

static inline int reg375_load_stage(fat32 *fs, const u8 *live, u8 *snap, u32 *seq, int *which)
{
    if (!fs->write) return 0;
    int loaded=reg214_load(fs,snap,seq,which);
    if (loaded==-1)
    {
        fatfile file;
        /* An existing unreadable pair must never be treated as a new hive. */
        if (!fat_open(fs,REG214_A,&file) || !fat_open(fs,REG214_B,&file))
            return 0;
        loaded=reg214_open(fs,snap,seq,which);
    }
    if (loaded<0 || (*which&8)) return 0;
    if (loaded==1)
    {
        unsigned next=2;
        for (unsigned i=1; i<REG160_KEYS; i++)
            if (reg214_get(live+i*40)) next=i+2;
        reg214_put(snap,next);
        reg214_copy(snap+4,live,REG160_BYTES);
    }
    return 1;
}

static inline unsigned reg375_store(fat32 *fs, u8 *live, u8 *snap, const reg375_edit *r)
{
    unsigned slot;
    unsigned status=reg375_slot(live,r,&slot);
    if (status!=REG375_SAVED) return status;
    u32 seq;
    int which;
    if (!reg375_load_stage(fs,live,snap,&seq,&which)) return REG375_STORAGE;
    if (!reg375_branch(snap,live,r->key)) return REG375_CHANGED;

    /* Update only the chosen record in the durable snapshot. Live and
       durable values can occupy different slots during a boot. */
    unsigned empty;
    unsigned index=reg375_find(snap+4,r,&empty);
    u8 *disk_values=snap+4+REG160_KEYS*40;
    if (index!=REG160_VALUES)
    {
        const u8 *old=disk_values+index*108;
        if ((!r->before || !reg375_equal(old,r->type,r->before-1,r->old_data)) &&
            !reg375_equal(old,r->type,r->length,r->data))
            return REG375_CHANGED;
    }
    else
    {
        if (empty==REG160_VALUES) return REG375_FULL;
        index=empty;
    }
    u8 *v=disk_values+index*108;
    reg214_zero(v,108);
    reg214_put(v,r->key);
    reg214_put(v+4,r->type);
    reg214_put(v+8,r->length);
    pscopy209((char *)v+12,r->name,32);
    reg214_copy(v+44,r->data,r->length);
    int rc=reg214_commit(fs,snap,seq,which);
    if (rc<0) return REG375_STORAGE;
    reg214_copy(live+REG160_KEYS*40+slot*108,v,108);
    return rc ? REG375_ONE_COPY : REG375_SAVED;
}
#endif
