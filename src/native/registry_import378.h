#ifndef REDE_REGISTRY_IMPORT378_H
#define REDE_REGISTRY_IMPORT378_H

#include "registry_manage377.h"
#include "registry_reg378.h"

/* Both mirrors are staged. Value slots may differ between the live and
 * on-disk registries, but a key must keep its CM identity. */
typedef struct {
    u8 *cm[2];
    unsigned next, key, dirty;
} reg378_stage;

static inline unsigned reg378_child(u8 *cm, unsigned parent, const char *name)
{
    if (!parent) return 0;
    for (unsigned id=2; id<=REG160_KEYS; ++id)
    {
        const u8 *k=reg377_key_at(cm,id);
        if (reg214_get(k)==parent && reg214_eq((const char *)k+4,name)) return id;
    }
    return 0;
}

static inline unsigned reg378_ensure(reg378_stage *s, unsigned ids[2], unsigned parent,
                                     const char *name)
{
    unsigned id=ids[0] ? ids[0] : ids[1];
    if (!id)
    {
        if (s->next>REG160_KEYS) return REG378_FULL;
        id=s->next++;
    }
    for (unsigned d=0; d<2; ++d)
    {
        if (ids[d]) continue;
        u8 *node=reg377_key_at(s->cm[d],id);
        if (reg214_get(node)) return REG378_CONFLICT;
        reg214_zero(node,40);
        reg214_put(node,parent);
        reg377_set_name(node+4,name);
        ids[d]=id;
        s->dirty=1;
    }
    return REG378_OK;
}

static inline unsigned reg378_remove_section(reg378_stage *s, const unsigned ids[2])
{
    uint32_t mask[2]={0,0};
    for (unsigned d=0; d<2; ++d)
    {
        if (!ids[d]) continue;
        const u8 *node=reg377_key_at(s->cm[d],ids[d]);
        if (reg377_system_key(ids[d],reg214_get(node),(const char *)node+4))
            return REG378_PROTECTED;
        mask[d]=reg377_tree(s->cm[d],ids[d]);
        if (!reg377_mask_allowed(s->cm[d],mask[d])) return REG378_PROTECTED;
    }
    for (unsigned id=1; id<=REG160_KEYS; ++id)
    {
        const u8 *a=reg377_key_at(s->cm[0],id), *b=reg377_key_at(s->cm[1],id);
        if (!reg377_contains(mask[0]|mask[1],id) || !reg214_get(a) || !reg214_get(b))
            continue;
        if (reg377_contains(mask[0],id)!=reg377_contains(mask[1],id) ||
            reg214_get(a)!=reg214_get(b) ||
            !reg214_eq((const char *)a+4,(const char *)b+4))
            return REG378_CONFLICT;
    }
    for (unsigned d=0; d<2; ++d)
        if (mask[d])
        {
            reg377_remove_tree(s->cm[d],mask[d]);
            s->dirty=1;
        }
    return REG378_OK;
}

static inline unsigned reg378_section(void *context, char *path, int remove)
{
    reg378_stage *s=context;
    unsigned ids[2]={1,1};
    if (!(path[0]=='\\' && !path[1]))
    {
        for (char *part=path;;)
        {
            unsigned n=0;
            while (part[n] && part[n]!='\\') ++n;
            if (!n || n>=32) return REG378_SYNTAX;
            char separator=part[n];
            part[n]=0;
            if (!reg214_name((const u8 *)part)) return REG378_SYNTAX;
            unsigned parent=ids[0];
            for (unsigned d=0; d<2; ++d)
                ids[d]=reg378_child(s->cm[d],ids[d],part);
            if (ids[0] && ids[1] && ids[0]!=ids[1]) return REG378_CONFLICT;
            if (!remove)
            {
                unsigned rc=reg378_ensure(s,ids,parent,part);
                if (rc) return rc;
            }
            if (!separator) break;
            part+=n+1;
        }
    }
    if (remove)
    {
        s->key=0;
        return reg378_remove_section(s,ids);
    }
    s->key=ids[0];
    return REG378_OK;
}

static inline unsigned reg378_assign(void *context, const reg378_value *v)
{
    reg378_stage *s=context;
    if (!s->key) return REG378_SYNTAX;
    if (reg214_eq(v->name,"PrintToken")) return REG378_PROTECTED;
    reg375_edit lookup={.key=s->key};
    reg377_set_name((u8 *)lookup.name,v->name);
    for (unsigned d=0; d<2; ++d)
    {
        unsigned empty;
        unsigned slot=reg375_find(s->cm[d],&lookup,&empty);
        if (v->remove)
        {
            if (slot==REG160_VALUES) continue;
            reg214_zero(reg377_value_at(s->cm[d],slot),108);
        }
        else
        {
            if (slot==REG160_VALUES) slot=empty;
            if (slot==REG160_VALUES) return REG378_FULL;
            u8 *target=reg377_value_at(s->cm[d],slot);
            if (reg214_get(target) && reg375_equal(target,v->type,v->length,v->data))
                continue;
            reg214_zero(target,108);
            reg214_put(target,s->key);
            reg214_put(target+4,v->type);
            reg214_put(target+8,v->length);
            reg377_set_name(target+12,v->name);
            reg214_copy(target+44,v->data,v->length);
        }
        s->dirty=1;
    }
    return REG378_OK;
}

static inline unsigned reg378_import(fat32 *fs, u8 *live, u32 *live_next, u8 *disk, u8 *memory,
                                      const u8 *data, unsigned size)
{
    if (*live_next<2 || *live_next>REG160_KEYS+1) return REG378_CONFLICT;
    reg214_copy(memory+4,live,REG160_BYTES);
    reg214_put(memory,*live_next);
    if (!reg214_valid(memory)) return REG378_CONFLICT;
    u32 seq;
    int which;
    if (!reg375_load_stage(fs,live,disk,&seq,&which)) return REG378_IO;
    unsigned next=reg214_get(disk);
    if (next<*live_next) next=*live_next;
    reg378_stage state={{memory+4,disk+4},next,0,0};
    reg378_sink sink={&state,reg378_section,reg378_assign};
    unsigned status=reg378_parse(data,size,&sink);
    if (status) return status;
    if (!state.dirty) return REG378_EMPTY;
    reg214_put(memory,state.next);
    reg214_put(disk,state.next);
    if (!reg214_valid(memory) || !reg214_valid(disk)) return REG378_CONFLICT;
    int rc=reg214_commit(fs,disk,seq,which);
    if (rc<0) return REG378_IO;
    reg214_copy(live,memory+4,REG160_BYTES);
    *live_next=state.next;
    return rc ? REG378_ONE_COPY : REG378_OK;
}

#endif
