/* Translate the PE32 API to the shared CM and its existing two-copy hive. */
static unsigned registry_child336(u8 *cm,unsigned parent,const char *name)
{
    for (unsigned id=2;id<=REG160_KEYS;++id) {
        const u8 *record=reg377_key_at(cm,id);
        if (reg214_get(record)==parent && reg214_eq((const char *)record+4,name)) return id;
    }
    return 0;
}

static unsigned registry_base336(u8 *cm,unsigned key)
{
    if (key==REDE_HKCU336) return registry_child336(cm,1,"HKEY_CURRENT_USER");
    if (key==REDE_HKLM336) return registry_child336(cm,1,"HKEY_LOCAL_MACHINE");
    return key>1 && key<=REG160_KEYS && reg214_get(reg377_key_at(cm,key))?key:0;
}

static unsigned registry_root336(u8 *cm,unsigned key)
{
    unsigned parent;
    while ((parent=reg214_get(reg377_key_at(cm,key)))>1 && parent<key) key=parent;
    return parent==1?key:0;
}

static unsigned registry_path336(u8 *cm,unsigned *key,const char *path,int create,
                                 u8 *snapshot,unsigned *next)
{
    const char *end=path+sizeof(((rede_registry336 *)0)->path);
    while (path<end && *path) {
        char part[32]={0};
        unsigned n=0;
        while (path<end && *path && *path!='\\') {
            if (n==sizeof part-1) return REG336_INVALID_PARAMETER;
            part[n++]=*path++;
        }
        if (!reg214_name((const u8 *)part)) return REG336_INVALID_PARAMETER;
        unsigned child=registry_child336(cm,*key,part);
        if (!child && !create) return REG336_NOT_FOUND;
        if (!child) {
            unsigned id=*next;
            unsigned persisted=reg214_get(snapshot);
            if (id<persisted) id=persisted;
            if (id>REG160_KEYS) return REG336_NO_MEMORY;
            u8 *disk=reg377_key_at(snapshot+4,id);
            u8 *live=reg377_key_at(cm,id);
            if (reg214_get(disk) || reg214_get(live) ||
                registry_child336(snapshot+4,*key,part)) return REG336_WRITE_FAULT;
            reg214_put(live,*key);
            reg377_set_name(live+4,part);
            reg214_copy(disk,live,40);
            *next=id+1;
            reg214_put(snapshot,*next);
            child=id;
        }
        *key=child;
        if (path<end && *path=='\\') ++path;
    }
    return path==end?REG336_INVALID_PARAMETER:REG336_OK;
}

static int registry_data336(const rede_registry336 *r)
{
    if (r->size>sizeof r->data) return 0;
    switch (r->type) {
    case REG336_BINARY: return 1;
    case REG336_DWORD: return r->size==4;
    case REG336_SZ: return r->size && !r->data[r->size-1];
    case REG336_MULTI_SZ: return r->size>=2 && !r->data[r->size-1] && !r->data[r->size-2];
    default: return 0;
    }
}

static unsigned registry_set336(u8 *cm,u8 *snap,unsigned key,const rede_registry336 *r)
{
    reg375_edit lookup={.key=key};
    reg214_copy(lookup.name,r->name,sizeof lookup.name);
    unsigned free_live,free_disk;
    unsigned slot=reg375_find(cm,&lookup,&free_live);
    unsigned disk=reg375_find(snap+4,&lookup,&free_disk);
    if (slot==REG160_VALUES) slot=free_live;
    if (disk==REG160_VALUES) disk=free_disk;
    if (slot==REG160_VALUES || disk==REG160_VALUES) return REG336_NO_MEMORY;
    u8 *v=reg377_value_at(cm,slot);
    reg214_zero(v,108);
    reg214_put(v,key);
    reg214_put(v+4,r->type);
    reg214_put(v+8,r->size);
    reg377_set_name(v+12,r->name);
    reg214_copy(v+44,r->data,r->size);
    reg214_copy(reg377_value_at(snap+4,disk),v,108);
    return REG336_OK;
}

/* A machine booted directly into the text shell skips the native CM mount.
 * Entering the desktop then attaches the same persisted state HKCU uses at boot. */
void ul_registry_restore336(ul_shell54 *s)
{
    if (!s->registry_live336 || !s->registry_next336 || !regedit_mount377(s)) return;
    u32 seq;
    int which;
    if (reg214_load(&s->fs,registry_scratch214,&seq,&which)) return;
    reg214_copy(s->registry_live336,registry_scratch214+4,REG160_BYTES);
    *s->registry_next336=reg214_get(registry_scratch214);
}

unsigned ul_registry_api336(ul_shell54 *s,rede_registry336 *r,int create_on_set)
{
    u32 *cm_next=s->registry_next336;
    u8 *live=s->registry_live336;
    if (!live || !cm_next || *cm_next<2 || *cm_next>REG160_KEYS+1) return REG336_INVALID_PARAMETER;
    unsigned key=registry_base336(live,r->key);
    if (!key) return r->key>1 && r->key<=REG160_KEYS?REG336_KEY_DELETED:REG336_INVALID_HANDLE;
    unsigned operation=r->operation;
    if (r->version!=REDE_REGISTRY_ABI336 || operation<REG336_OPEN || operation>REG336_SET ||
        r->access&~7u || r->path[sizeof r->path-1]) return REG336_INVALID_PARAMETER;
    unsigned root=registry_root336(live,key);
    int writable=root && root==registry_base336(live,REDE_HKCU336);
    if (!writable && (!root || root!=registry_base336(live,REDE_HKLM336))) return REG336_ACCESS_DENIED;
    if (!writable && ((r->access&6u) || operation==REG336_SET)) return REG336_ACCESS_DENIED;

    if (operation==REG336_QUERY || operation==REG336_SET) {
        if ((r->path[0] && (!create_on_set || operation!=REG336_SET)) ||
            (r->name[0] && !reg214_name((const u8 *)r->name))) return REG336_INVALID_PARAMETER;
        if (reg214_eq(r->name,"PrintToken")) return REG336_ACCESS_DENIED;
    }
    if (operation==REG336_QUERY) {
        reg375_edit lookup={.key=key};
        reg214_copy(lookup.name,r->name,sizeof lookup.name);
        unsigned empty,slot=reg375_find(live,&lookup,&empty);
        if (slot==REG160_VALUES) return REG336_NOT_FOUND;
        const u8 *v=reg377_value_at(live,slot);
        r->type=reg214_get(v+4);
        r->size=reg214_get(v+8);
        if (r->size>sizeof r->data) return REG336_INVALID_DATA;
        reg214_copy(r->data,v+44,r->size);
        return REG336_OK;
    }

    unsigned target=key;
    unsigned status=registry_path336(live,&target,r->path,0,0,0);
    if (operation==REG336_OPEN || operation==REG336_CREATE) {
        if (!status) {
            r->key=target;
            r->disposition=2;
            return REG336_OK;
        }
        if (operation==REG336_OPEN || status!=REG336_NOT_FOUND) return status;
        if (!writable) return REG336_ACCESS_DENIED;
    } else if (!registry_data336(r)) return REG336_INVALID_DATA;

    u8 *memory=registry_live_stage378,*snap=registry_scratch214;
    u32 seq;
    int which;
    if (!regedit_mount377(s) || !reg375_load_stage(&s->fs,live,snap,&seq,&which) ||
        !reg375_branch(snap,live,key)) return REG336_WRITE_FAULT;
    reg214_copy(memory+4,live,REG160_BYTES);
    unsigned next=*cm_next;
    status=registry_path336(memory+4,&key,r->path,operation==REG336_CREATE || create_on_set,snap,&next);
    if (status) return status;
    if (!reg375_branch(snap,memory+4,key)) return REG336_WRITE_FAULT;
    if (operation==REG336_SET) {
        status=registry_set336(memory+4,snap,key,r);
        if (status) return status;
    }
    reg214_put(memory,next);
    if (!reg214_valid(memory) || !reg214_valid(snap)) return REG336_INVALID_DATA;
    if (reg214_commit(&s->fs,snap,seq,which)<0) return REG336_WRITE_FAULT;
    reg214_copy(live,memory+4,REG160_BYTES);
    *cm_next=next;
    r->key=key;
    r->disposition=1;
    return REG336_OK;
}
