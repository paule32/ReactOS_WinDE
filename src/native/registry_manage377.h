#ifndef REDE_REGISTRY_MANAGE377_H
#define REDE_REGISTRY_MANAGE377_H
#include "registry_edit375.h"

static inline u8 *reg377_key_at(u8 *cm, unsigned key)
{
    return cm+(key-1)*40;
}

static inline u8 *reg377_value_at(u8 *cm, unsigned slot)
{
    return cm+REG160_KEYS*40+slot*108;
}

static inline int reg377_key_name_exists(u8 *cm, unsigned parent, const char *name, unsigned except)
{
    for (unsigned id=2; id<=REG160_KEYS; ++id)
    {
        const u8 *k=reg377_key_at(cm,id);
        if (id!=except && reg214_get(k)==parent && reg214_eq((const char *)k+4,name))
            return 1;
    }
    return 0;
}

static inline void reg377_set_name(u8 *dest, const char *name)
{
    pscopy209((char *)dest,name,32);
}

static inline int reg377_system_key(unsigned id, unsigned parent, const char *name)
{
    return id==1 || (parent==1 && (reg214_eq(name,"HKEY_LOCAL_MACHINE") ||
                                  reg214_eq(name,"HKEY_CURRENT_USER")));
}

static inline int reg377_mask_allowed(u8 *cm, uint32_t mask)
{
    for (unsigned i=0; i<REG160_VALUES; ++i)
    {
        const u8 *v=reg377_value_at(cm,i);
        if (reg377_contains(mask,reg214_get(v)) && reg214_eq((const char *)v+12,"PrintToken"))
            return 0;
    }
    return 1;
}

static inline void reg377_remove_tree(u8 *cm, uint32_t mask)
{
    for (unsigned id=1; id<=REG160_KEYS; ++id)
        if (reg377_contains(mask,id)) reg214_zero(reg377_key_at(cm,id),40);
    for (unsigned i=0; i<REG160_VALUES; ++i)
    {
        u8 *v=reg377_value_at(cm,i);
        if (reg377_contains(mask,reg214_get(v))) reg214_zero(v,108);
    }
}

static inline unsigned reg377_apply_key(u8 *memory, u8 *hive, unsigned *next,
                                       const reg375_edit *r, unsigned *selected)
{
    u8 *cm=memory+4, *saved=hive+4;
    u8 *k=reg377_key_at(cm,r->key), *disk=reg377_key_at(saved,r->key);
    unsigned parent=reg214_get(k), known=reg214_get(disk);
    if (r->action==REG377_KEY_CREATE)
    {
        if (!reg375_branch(hive,cm,r->key)) return REG375_CHANGED;
        if (reg377_key_name_exists(cm,r->key,r->new_name,0) ||
            reg377_key_name_exists(saved,r->key,r->new_name,0)) return REG377_DUPLICATE;
        unsigned id=*next, persisted=reg214_get(hive);
        if (id<persisted) id=persisted;
        if (id>REG160_KEYS) return REG375_FULL;
        u8 *fresh=reg377_key_at(cm,id), *durable=reg377_key_at(saved,id);
        if (reg214_get(fresh) || reg214_get(durable)) return REG375_CHANGED;
        reg214_zero(fresh,40);
        reg214_put(fresh,r->key);
        reg377_set_name(fresh+4,r->new_name);
        reg214_copy(durable,fresh,40);
        reg214_put(hive,id+1);
        *next=id+1;
        *selected=id;
        return REG375_SAVED;
    }

    if (reg377_system_key(r->key,parent,(const char *)k+4)) return REG377_PROTECTED;
    if (parent!=r->parent || !reg214_eq((const char *)k+4,r->name) ||
        (known && known!=parent)) return REG375_CHANGED;
    if (!reg375_branch(hive,cm,parent)) return REG375_CHANGED;
    if (r->action==REG377_KEY_RENAME)
    {
        if (known && !reg214_eq((const char *)disk+4,r->name) &&
                     !reg214_eq((const char *)disk+4,r->new_name)) return REG375_CHANGED;
        if (reg377_key_name_exists(cm,parent,r->new_name,r->key) ||
            reg377_key_name_exists(saved,parent,r->new_name,r->key)) return REG377_DUPLICATE;
        reg377_set_name(k+4,r->new_name);
        if (!known)
        {
            reg214_copy(disk,k,40);
            if (reg214_get(hive)<=r->key) reg214_put(hive,r->key+1);
        }
        else reg377_set_name(disk+4,r->new_name);
        *selected=r->key;
        return REG375_SAVED;
    }

    uint32_t mask=reg377_tree(cm,r->key), persisted=known ? reg377_tree(saved,r->key) : 0;
    if (reg377_stamp(cm,mask)!=r->stamp) return REG375_CHANGED;
    for (unsigned id=r->key; id<=REG160_KEYS; ++id)
    {
        const u8 *a=reg377_key_at(cm,id), *b=reg377_key_at(saved,id);
        if (!reg377_contains(mask|persisted,id) || !reg214_get(a) || !reg214_get(b))
            continue;
        if (reg377_contains(mask,id)!=reg377_contains(persisted,id) ||
            reg214_get(a)!=reg214_get(b) ||
            !reg214_eq((const char *)a+4,(const char *)b+4)) return REG375_CHANGED;
    }
    if (!reg377_mask_allowed(cm,mask) || !reg377_mask_allowed(saved,persisted))
        return REG377_PROTECTED;
    reg377_remove_tree(cm,mask);
    reg377_remove_tree(saved,persisted);
    *selected=parent;
    return REG375_SAVED;
}

static inline unsigned reg377_apply_value(u8 *cm, u8 *hive, const reg375_edit *r, unsigned *selected)
{
    if (!reg375_branch(hive,cm,r->key)) return REG375_CHANGED;
    u8 *saved=hive+4;
    reg375_edit lookup={.key=r->key};
    reg377_set_name((u8 *)lookup.name,r->name);
    unsigned empty, free_disk;
    unsigned slot=reg375_find(cm,&lookup,&empty), disk=reg375_find(saved,&lookup,&free_disk);
    if (r->action==REG377_VALUE_CREATE)
    {
        reg377_set_name((u8 *)lookup.name,r->new_name);
        if (reg375_find(cm,&lookup,&empty)!=REG160_VALUES ||
            reg375_find(saved,&lookup,&free_disk)!=REG160_VALUES) return REG377_DUPLICATE;
        if (empty==REG160_VALUES || free_disk==REG160_VALUES) return REG375_FULL;
        u8 *v=reg377_value_at(cm,empty);
        reg214_zero(v,108);
        reg214_put(v,r->key);
        reg214_put(v+4,r->type);
        reg214_put(v+8,r->type==REG375_SZ ? 1 : r->type==REG375_DWORD ? 4 : 0);
        reg377_set_name(v+12,r->new_name);
        reg214_copy(reg377_value_at(saved,free_disk),v,108);
        *selected=empty+1;
        return REG375_SAVED;
    }

    if (slot==REG160_VALUES) return REG375_CHANGED;
    u8 *v=reg377_value_at(cm,slot);
    u8 *dv=disk==REG160_VALUES ? 0 : reg377_value_at(saved,disk);
    if (!reg375_equal(v,r->type,r->before-1,r->old_data) ||
        (dv && !reg375_equal(dv,r->type,r->before-1,r->old_data))) return REG375_CHANGED;

    if (r->action==REG377_VALUE_DELETE)
    {
        reg214_zero(v,108);
        if (dv) reg214_zero(dv,108);
        *selected=0;
        return REG375_SAVED;
    }
    reg377_set_name((u8 *)lookup.name,r->new_name);
    unsigned unused;
    unsigned other=reg375_find(cm,&lookup,&unused);
    if (other!=REG160_VALUES && other!=slot) return REG377_DUPLICATE;
    other=reg375_find(saved,&lookup,&unused);
    if (other!=REG160_VALUES && other!=disk) return REG377_DUPLICATE;
    if (!dv && free_disk==REG160_VALUES) return REG375_FULL;
    reg377_set_name(v+12,r->new_name);
    reg214_copy(dv ? dv : reg377_value_at(saved,free_disk),v,108);
    *selected=slot+1;
    return REG375_SAVED;
}

static inline unsigned reg377_store(fat32 *fs, u8 *live, u32 *cm_next,
                                    u8 *snap, u8 *memory, const reg375_edit *r)
{
    unsigned next=*cm_next;
    int key=r->action>=REG377_KEY_CREATE && r->action<=REG377_KEY_DELETE;
    if (next<2 || next>REG160_KEYS+1 || !r->key || r->key>=next ||
        !reg214_get(reg377_key_at(live,r->key)) ||
        !r->action || r->action>REG377_VALUE_DELETE)
        return REG375_INVALID;
    if (r->action==REG377_KEY_RENAME || r->action==REG377_KEY_DELETE)
    {
        if (r->key==1) return REG377_PROTECTED;
        if (!r->parent || r->parent>=r->key || !reg214_name((const u8 *)r->name))
            return REG375_INVALID;
    }
    if (r->action!=REG377_KEY_DELETE && r->action!=REG377_VALUE_DELETE &&
        !reg214_name((const u8 *)r->new_name))
        return REG375_INVALID;
    if (!key)
    {
        if ((r->action!=REG377_VALUE_CREATE &&
             (!r->before || r->before>65 || (r->name[0] && !reg214_name((const u8 *)r->name)))) ||
            (r->action==REG377_VALUE_CREATE && r->type!=REG375_SZ &&
             r->type!=REG375_BINARY && r->type!=REG375_DWORD))
            return REG375_INVALID;
        if (reg214_eq(r->new_name,"PrintToken") ||
            (r->action!=REG377_VALUE_CREATE && reg214_eq(r->name,"PrintToken")) ||
            (r->action==REG377_VALUE_RENAME && !r->name[0]))
            return REG377_PROTECTED;
    }
    if (r->action==REG377_KEY_CREATE && next>REG160_KEYS) return REG375_FULL;

    u32 seq;
    int which;
    if (!reg375_load_stage(fs,live,snap,&seq,&which)) return REG375_STORAGE;
    reg214_copy(memory+4,live,REG160_BYTES);
    unsigned selected=0;
    unsigned status=key ? reg377_apply_key(memory,snap,&next,r,&selected) :
                          reg377_apply_value(memory+4,snap,r,&selected);
    if (status!=REG375_SAVED) return status;
    reg214_put(memory,next);
    if (!reg214_valid(memory)) return REG375_INVALID;

    int rc=reg214_commit(fs,snap,seq,which);
    if (rc<0) return REG375_STORAGE;
    reg214_copy(live,memory+4,REG160_BYTES);
    *cm_next=next;
    return (selected<<8)|(rc ? REG375_ONE_COPY : REG375_SAVED);
}
#endif
