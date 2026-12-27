#include "../../../userland/shell32/savefile362_wire.h"

/* There is one shared file dialog session on the desktop. Authenticated by
 * address space in both directions. The helper owns no caller pointers. */
static struct {
    unsigned owner, helper, owner_space, helper_space, result, opening, prepare;
    rede_file_dialog363 config;
    REDE_OPENFILE_RESULTA selected;
    void *data;
    rede_save_payload364 payload;
    rede_dialog_answer379 answer;
} save362;

static void save_drop362(shell_state54 *s)
{
    if (save362.data) release(s->env,save362.data);
    save362.data=0;
}

static void save_complete362(shell_state54 *s,unsigned result)
{
    save_drop362(s);
    save362.opening=0;
    save362.result=result;
}

static void save_window_closed362(shell_state54 *s,unsigned slot)
{
    if (slot==save362.owner) {
        save_drop362(s);
        zero(&save362,sizeof save362);
    } else if (slot==save362.helper) {
        save362.helper=save362.helper_space=0;
        if (!save362.result) {
            int published=(save362.config.flags&REDE_FILE_OWNER_WRITES365) &&
                          save362.prepare==2 && !save362.payload.error[0];
            save_complete362(s,published?REDE_SAVE_WRITTEN:REDE_SAVE_CANCELLED);
        }
    }
}

static int file_dialog_owner364(unsigned kind)
{
    return kind==1 || kind==REG160_KIND || kind==PAINT247 || kind==IDE240 ||
           kind==HOSTWIN357 || kind==DISPLAY359;
}

static int file_dialog_mode364(unsigned slot)
{
    if (save362.owner!=slot || !save362.opening) return 0;
    if (save362.config.app.buttons) {
        const rede_app_dialog379 *d=&save362.config.app;
        if (d->checks.count) return APP380_OPTIONS_MODE;
        return d->input?APP379_INPUT_MODE:APP379_OPEN_MODE;
    }
    if (save362.config.flags&REDE_FILE_FOLDER366) return FOLDER366_OPEN_MODE;
    return save362.config.open?OPEN363_OPEN_MODE:SAVE362_OPEN_MODE;
}

static int open_options_valid364(const REDE_OPENFILEA *options)
{
    if (options->caption[sizeof options->caption-1] ||
        options->filename[sizeof options->filename-1]) return 0;
    for (unsigned i=0;i<REDE_OPEN_FILTER_COUNT;++i)
        if (options->extensions[i][3]) return 0;
    return 1;
}

static int save_start362(shell_state54 *s,ul_platform43 *p,ul32 space,rede_request54 *r)
{
    int app=r->offset==APP379_START;
    int extended_open=r->offset==OPEN364_START;
    int open=r->offset==OPEN363_START || extended_open;
    int deferred=r->offset==SAVE364_START;
    unsigned length=app?sizeof(rede_app_dialog379):deferred || extended_open?sizeof(rede_save_options364):
        open?sizeof(REDE_OPENFILEA):sizeof(rede_savefile362);
    if (save362.owner || r->length!=length) return 0;
    unsigned slot=0, kind=0;
    for (unsigned i=0;i<GRAPH_LIMIT238;++i) {
        graph_slot159 *g=graph159[i];
        if (g && g->app.loader && g->app.loader->space==space &&
            file_dialog_owner364(g->kind)) { slot=i+4; kind=g->kind; break; }
    }
    if (!slot || !ul_user_range(p,space,r->buffer,length,0)) return 0;
    rede_file_dialog363 config={.open=(unsigned)open,.deferred=(unsigned)deferred};
    void *data=0;
    if (app) {
        rede_app_dialog379 *d=&config.app;
        if (!ul_copy46(p,space,r->buffer,d,length,0) || !d->buttons || d->buttons>3 ||
            d->input>1 || d->title[47] || d->label[79] || d->detail[79] || d->initial[191])
            return 0;
        for (unsigned i=0;i<d->buttons;++i)
            if (!d->caption[i][0] || d->caption[i][15]) return 0;
        if (d->checks.count>APP380_CHECK_LIMIT || (d->checks.count && !d->input))
            return 0;
        unsigned available=(1u<<d->checks.count)-1u;
        if ((d->checks.selected|d->checks.required_any)&~available) return 0;
        for (unsigned i=0;i<d->checks.count;++i)
            if (!d->checks.label[i][0] || d->checks.label[i][sizeof d->checks.label[i]-1])
                return 0;
    } else if (extended_open || deferred) {
        rede_save_options364 options;
        if (!ul_copy46(p,space,r->buffer,&options,length,0) ||
            !open_options_valid364(&options.choices) || options.extension[3] ||
            options.initial_file.path[REDE_FILE_PATH_CAPACITY-1] ||
            options.cd_root[sizeof options.cd_root-1] || (options.drives>>26))
            return 0;
        unsigned allowed=extended_open?REDE_FILE_FOLDER366:
            REDE_FILE_NEW_ONLY365|REDE_FILE_OWNER_WRITES365|REDE_FILE_CREATE_DIR366;
        if (kind==1) allowed|=REDE_FILE_DOCX369;
        if ((options.flags&~allowed) ||
            ((options.flags&REDE_FILE_OWNER_WRITES365) && kind!=IDE240))
            return 0;
        for (unsigned i=0;i<REDE_EXTRA_FILTERS365;++i) {
            if (options.extra_extensions[i][3]) return 0;
            for (unsigned j=0;j<4;++j) config.extra_extensions[i][j]=options.extra_extensions[i][j];
        }
        config.initial_file=options.initial_file;
        config.drives=options.drives;
        config.flags=options.flags;
        for (unsigned i=0;i<sizeof config.cd_root;++i) config.cd_root[i]=options.cd_root[i];
        if (extended_open) config.options.open=options.choices;
        else {
            config.options.save_as.choices=options.choices;
            for (unsigned i=0;i<sizeof options.extension;++i)
                config.options.save_as.extension[i]=options.extension[i];
        }
    } else if (open) {
        REDE_OPENFILEA *options=&config.options.open;
        if (!ul_copy46(p,space,r->buffer,options,length,0) || !open_options_valid364(options))
            return 0;
    } else {
        rede_savefile362 req;
        if (!ul_copy46(p,space,r->buffer,&req,length,0) || req.size>REDE_SAVE_FILE_LIMIT ||
            req.options.caption[sizeof req.options.caption-1] ||
            req.options.filename[sizeof req.options.filename-1] || req.options.extension[3]) return 0;
        if (req.size) {
            if (!ul_user_range(p,space,req.data,req.size,0)) return 0;
            data=allocate(s->env,req.size);
            if (!data) return 0;
            if (!ul_copy46(p,space,req.data,data,req.size,0)) {
                release(s->env,data);
                return 0;
            }
        }
        config.size=req.size;
        config.options.save=req.options;
    }
    save362.owner=slot; save362.owner_space=space; save362.opening=1;
    save362.config=config; save362.data=data;
    return 1;
}

static int file_dialog_output363(ul_platform43 *p,ul32 space,ul32 address,
                                 rede_request54 *r,void *buffer,unsigned length)
{
    return r->length==length &&
           !((uint64_t)r->buffer<(uint64_t)address+sizeof *r &&
             (uint64_t)address<(uint64_t)r->buffer+length) &&
           ul_user_range(p,space,r->buffer,length,1) &&
           ul_copy46(p,space,r->buffer,buffer,length,1);
}

static ul32 save_service362(shell_state54 *s,ul_platform43 *p,ul32 space,ul32 address,rede_request54 *r)
{
    if (r->version!=REDE54_ABI || !space || r->path[0]) return REDE54_ERR;
    r->result=0;
    switch (r->offset) {
    case SAVE362_START:
    case OPEN363_START:
    case OPEN364_START:
    case SAVE364_START:
    case APP379_START:
        return save_start362(s,p,space,r)?0:REDE54_ERR;
    case APP379_SUBMIT: {
        const rede_dialog_checks380 *checks=&save362.config.app.checks;
        unsigned available=(1u<<checks->count)-1u;
        if (space!=save362.helper_space || !save362.config.app.buttons || save362.result ||
            r->length!=sizeof save362.answer ||
            !ul_copy46(p,space,r->buffer,&save362.answer,sizeof save362.answer,0) ||
            !save362.answer.choice || save362.answer.choice>save362.config.app.buttons ||
            save362.answer.text[191] || (save362.answer.checked&~available) ||
            (save362.answer.choice==1 && checks->required_any &&
             !(save362.answer.checked&checks->required_any))) return REDE54_ERR;
        save_complete362(s,REDE_SAVE_WRITTEN);
        return 0;
    }
    case APP379_RESULT:
        if (space!=save362.owner_space || !save362.config.app.buttons ||
            r->length!=sizeof save362.answer) return REDE54_ERR;
        r->result=save362.helper?REDE_SAVE_WAITING:save362.result;
        if (r->result==REDE_SAVE_WRITTEN &&
            !file_dialog_output363(p,space,address,r,&save362.answer,sizeof save362.answer))
            return REDE54_ERR;
        if (!ul_copy46(p,space,address,r,sizeof *r,1)) return REDE54_ERR;
        if (r->result) save_window_closed362(s,save362.owner);
        return 0;
    case SAVE362_RESULT:
    case OPEN363_RESULT: {
        int open=r->offset==OPEN363_RESULT;
        if (space!=save362.owner_space || save362.config.app.buttons || open!=(int)save362.config.open ||
            r->length!=(open?sizeof save362.selected:0) ||
            !ul_user_range(p,space,address,sizeof *r,1)) return REDE54_ERR;
        r->result=save362.helper?REDE_SAVE_WAITING:save362.result;
        if (open && r->result==REDE_OPEN_SELECTED &&
            !file_dialog_output363(p,space,address,r,&save362.selected,sizeof save362.selected))
            return REDE54_ERR;
        if (!ul_copy46(p,space,address,r,sizeof *r,1)) return REDE54_ERR;
        if (r->result) save_window_closed362(s,save362.owner);
        return 0;
    }
    case SAVE362_CONFIG:
        return space==save362.helper_space &&
               file_dialog_output363(p,space,address,r,&save362.config,sizeof save362.config)
               ?0:REDE54_ERR;
    case SAVE362_READ:
        if (space!=save362.helper_space || save362.result || save362.config.open ||
            r->length!=(save362.config.deferred?save362.payload.size:save362.config.size) ||
            (save362.config.deferred && (save362.prepare!=2 || save362.payload.error[0] ||
             (save362.config.flags&REDE_FILE_OWNER_WRITES365)))) return REDE54_ERR;
        if (!r->length) return 0;
        return ul_user_range(p,space,r->buffer,r->length,1) &&
               ul_copy46(p,space,r->buffer,save362.data,r->length,1)?0:REDE54_ERR;
    case SAVE362_COMPLETE:
        if (space!=save362.helper_space || save362.result || save362.config.open ||
            (r->length!=REDE_SAVE_WRITTEN && r->length!=REDE_SAVE_CANCELLED) ||
            (save362.config.deferred && r->length==REDE_SAVE_WRITTEN &&
             (save362.prepare!=2 || save362.payload.error[0]))) return REDE54_ERR;
        save_complete362(s,r->length);
        return 0;
    case OPEN363_SELECT:
    case SAVE364_PICK: {
        REDE_OPENFILE_RESULTA selected;
        int open=r->offset==OPEN363_SELECT;
        if (space!=save362.helper_space || save362.result || save362.prepare ||
            (open?!save362.config.open:!save362.config.deferred) ||
            r->length!=sizeof selected || !ul_user_range(p,space,r->buffer,r->length,0) ||
            !ul_copy46(p,space,r->buffer,&selected,sizeof selected,0) ||
            selected.drive<'C' || selected.drive>'Z' ||
            (!selected.path[0] && !(save362.config.flags&REDE_FILE_FOLDER366)) ||
            selected.path[sizeof selected.path-1]) return REDE54_ERR;
        save362.selected=selected;
        if (open) save_complete362(s,REDE_OPEN_SELECTED);
        else save362.prepare=1;
        return 0;
    }
    case SAVE364_TARGET:
        return space==save362.owner_space && save362.prepare==1 &&
               file_dialog_output363(p,space,address,r,&save362.selected,sizeof save362.selected)
               ?0:REDE54_ERR;
    case SAVE364_SUPPLY:
    case SAVE365_PUBLISHED: {
        rede_save_payload364 payload;
        int delegated=(save362.config.flags&REDE_FILE_OWNER_WRITES365)!=0;
        if (space!=save362.owner_space || save362.prepare!=1 ||
            (r->offset==SAVE365_PUBLISHED)!=delegated ||
            r->length!=sizeof payload ||
            !ul_user_range(p,space,r->buffer,r->length,0) ||
            !ul_copy46(p,space,r->buffer,&payload,sizeof payload,0) ||
            payload.error[sizeof payload.error-1] || payload.size>REDE_SAVE_FILE_LIMIT ||
            ((payload.error[0] || delegated) && payload.size)) return REDE54_ERR;
        if (payload.size) {
            if (!ul_user_range(p,space,payload.data,payload.size,0)) return REDE54_ERR;
            void *data=allocate(s->env,payload.size);
            if (!data) return REDE54_ERR;
            if (!ul_copy46(p,space,payload.data,data,payload.size,0)) {
                release(s->env,data);
                return REDE54_ERR;
            }
            save362.data=data;
        }
        payload.data=0;
        save362.payload=payload;
        save362.prepare=2;
        return 0;
    }
    case SAVE364_STATUS:
        return space==save362.helper_space && save362.prepare==2 &&
               file_dialog_output363(p,space,address,r,&save362.payload,sizeof save362.payload)
               ?0:REDE54_ERR;
    case SAVE364_RESET:
        if (space!=save362.helper_space || !save362.prepare || r->length || save362.result)
            return REDE54_ERR;
        save_drop362(s);
        save362.prepare=0;
        zero(&save362.payload,sizeof save362.payload);
        return 0;
    }
    return REDE54_ERR;
}
