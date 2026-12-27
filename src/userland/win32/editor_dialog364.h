static REDE_OPENFILE_RESULTA editor_target364;
static char editor_path364[128];

static int editor_path_from_selection364(char out[128],const REDE_OPENFILE_RESULTA *file)
{
    if (file->drive=='D') {
        if (length(file->path)>=128) return 0;
        strcopy(out,file->path,128);
        return 1;
    }
    unsigned at=0;
    if (file->drive>='E') {
        out[at++]=file->drive;
        out[at++]=':';
        out[at++]='/';
    }
    for (const char *part=file->path;*part;) {
        unsigned n=0;
        while (part[n] && part[n]!='/') ++n;
#ifdef REDE_WORDPAD367
        if (!part[n] && docx_leaf369(part)) {
            if (at+n>=128) return 0;
            strcopy(out+at,part,128-at);
            return 1;
        }
#endif
        if (n!=11 || at+13>=128) return 0;
        pretty(out+at,part);
        at+=length(out+at);
        part+=n;
        if (*part=='/') {
            out[at++]='/';
            ++part;
        }
    }
    out[at]=0;
    return at!=0;
}

static void editor_begin364(document159 *e,u32 mode)
{
#ifndef REDE_WORDPAD367
    int rich=mode==2 && (formatted215(e) || rpt215(e->path));
#endif
    static rede_save_options364 options;
    options=(rede_save_options364){.choices={.caption="Save Document As"}};
    const char *path=e->path;
    int qualified=path[0] && path[1]==':';
    char drive=qualified?path[0]:'C';
    if (drive!='D') {
#ifdef REDE_WORDPAD367
        if (wordpad_path369(qualified?path+3:path,options.initial_file.path)) {
#else
        if (shortpath(qualified?path+3:path,options.initial_file.path)) {
#endif
            options.initial_file.drive=drive;
            options.initial_file.generation=e->generation364;
        } else options.initial_file.path[0]=0;
    } else if (mode==1) {
        options.initial_file.drive='D';
        strcopy(options.initial_file.path,path,sizeof options.initial_file.path);
    }
    unsigned command=SAVE364_START;
#ifdef REDE_WORDPAD367
    options.flags|=REDE_FILE_DOCX369;
    strcopy(options.choices.extensions[0],"DOC",sizeof options.choices.extensions[0]);
    strcopy(options.choices.extensions[1],"RTF",sizeof options.choices.extensions[1]);
    strcopy(options.choices.caption,mode==1 ? "Open DOC, RTF or DOCX" : "Save DOC, RTF or DOCX As",
            sizeof options.choices.caption);
#endif
#ifdef REDE_WORDPAD367
    if (mode==3) {
        options=(rede_save_options364){.choices={.caption="Open TrueType Font",
                                                 .extensions={"TTF"}}};
        options.initial_file.drive='C';
        strcopy(options.initial_file.path,"FONTS      /FONT    TTF",sizeof options.initial_file.path);
        command=OPEN364_START;
    } else
#endif
    if (mode==1) {
#ifndef REDE_WORDPAD367
        strcopy(options.choices.caption,"Open Document",sizeof options.choices.caption);
#endif
        command=OPEN364_START;
    } else {
        const char *leaf=e->path;
        for (const char *part=e->path;*part;) if (*part++=='/') leaf=part;
#ifdef REDE_WORDPAD367
        int rich=is_rtf(e->path) || wordpad_has_extra(e);
        if (!docx_ending369(e->path))
            strcopy(options.extension,rich?"RTF":"DOC",sizeof options.extension);
        strcopy(options.choices.filename,*leaf ? leaf : rich?"DOCUMENT.RTF":"DOCUMENT.DOC",
                sizeof options.choices.filename);
        if (rich && is_doc(options.choices.filename)) {
            unsigned n=length(options.choices.filename);
            strcopy(options.choices.filename+n-3,"RTF",4);
        }
#else
        if (rich) strcopy(options.extension,"RPT",sizeof options.extension);
        strcopy(options.choices.filename,*leaf?leaf:(rich?"DOCUMENT.RPT":"DOCUMENT.TXT"),
                sizeof options.choices.filename);
        if (rich && !rpt215(options.choices.filename)) {
            unsigned n=0;
            while (options.choices.filename[n] && options.choices.filename[n]!='.') ++n;
            if (n<sizeof options.choices.filename-4)
                strcopy(options.choices.filename+n,".RPT",sizeof options.choices.filename-n);
        }
#endif
    }
    if (file_dialog364(command,&options,sizeof options)<0) {
        e->pending=0;
        status(e,"Could not open the file dialog.");
        return;
    }
    e->mode=0;
    e->file_dialog_mode364=mode;
}

static void editor_prepare364(document159 *e)
{
    static rede_save_payload364 payload;
    payload=(rede_save_payload364){0};
    const char *error=0;
    void *data=0;
    if (file_dialog364(SAVE364_TARGET,&editor_target364,sizeof editor_target364)<0 ||
        !editor_path_from_selection364(editor_path364,&editor_target364))
        error="Choose a file in a shorter path.";
#ifdef REDE_WORDPAD367
    else error=encode_wordpad(e,editor_path364,&data,&payload.size);
#else
    else if (rpt215(editor_path364)) {
        const unsigned capacity=1048576u;
        data=HeapAlloc(GetProcessHeap(),0,capacity);
        if (data) payload.size=r215_encode((const u8*)e->data,e->styles215,e->len,data,capacity);
        if (!payload.size) error="Could not encode the RPT document.";
    } else if (formatted215(e)) {
        error="Use an .RPT file to preserve formatting.";
    } else {
        unsigned size=e->len;
        if (size<=REDE_SAVE_FILE_LIMIT)
            for (unsigned i=0;i<e->len;++i) if (e->data[i]=='\n') ++size;
        if (size>REDE_SAVE_FILE_LIMIT) error="Document exceeds the 8 MiB save limit.";
        else if (size) {
            data=HeapAlloc(GetProcessHeap(),0,size);
            if (!data) error="Not enough memory to prepare the document.";
            else {
                char *text=data;
                unsigned n=0;
                for (unsigned i=0;i<e->len;++i) {
                    if (e->data[i]=='\n') text[n++]='\r';
                    text[n++]=e->data[i];
                }
                payload.size=n;
            }
        }
    }
#endif
    if (error) strcopy(payload.error,error,sizeof payload.error);
    else payload.data=(uint32_t)(uintptr_t)data;
    (void)file_dialog364(SAVE364_SUPPLY,&payload,sizeof payload);
    if (data) HeapFree(GetProcessHeap(),0,data);
}

static void editor_dialog_event364(document159 *e,fat32 *fs,unsigned prepare)
{
    if (prepare) {
        if (e->file_dialog_mode364==2) editor_prepare364(e);
        return;
    }
    if (e->file_dialog_mode364==1 || e->file_dialog_mode364==3) {
        int result=file_dialog364(OPEN363_RESULT,&editor_target364,sizeof editor_target364);
        if (result==REDE_OPEN_WAITING) return;
#ifdef REDE_WORDPAD367
        if (e->file_dialog_mode364==3) {
            e->file_dialog_mode364=0;
            if (result==REDE_OPEN_SELECTED) {
                int slot=wp_ttf_choose(&editor_target364,&e->fonts);
                if (slot>=0) {
                    index_reset160(e);
                    e->total_cols=0;
                    format_rtf(e,WP_FONT_COMMAND,(unsigned)slot);
                }
                else status(e,"Could not load the TrueType font.");
            } else status(e,result==REDE_OPEN_CANCELLED?"Font selection canceled.":
                                                         "Could not open the font dialog.");
            return;
        }
#endif
        e->file_dialog_mode364=0;
        if (result==REDE_OPEN_SELECTED) {
            if (!editor_path_from_selection364(editor_path364,&editor_target364))
                status(e,"Choose a file in a shorter path.");
            else
                load_selected364(e,fs,editor_path364,&editor_target364);
        } else status(e,result==REDE_OPEN_CANCELLED?"Open canceled.":"Could not open the file dialog.");
    } else if (e->file_dialog_mode364==2) {
        int result=file_dialog364(SAVE362_RESULT,0,0);
        if (result==REDE_SAVE_WAITING) return;
        e->file_dialog_mode364=0;
        if (result==REDE_SAVE_WRITTEN) {
            strcopy(e->path,editor_path364,sizeof e->path);
            e->generation364=editor_target364.generation;
#ifdef REDE_WORDPAD367
            e->imported_doc=0;
#endif
            e->dirty=0;
            e->saved=e->revision;
            status(e,"Saved");
            after(e,fs);
        } else {
            e->pending=0;
            status(e,result==REDE_SAVE_CANCELLED?"Save canceled.":"Could not open the file dialog.");
        }
    }
}
