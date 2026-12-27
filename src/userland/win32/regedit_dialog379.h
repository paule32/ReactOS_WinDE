/* Application-owned questions and text entry. The shared USER32 host owns
 * the controls, editing, keyboard focus and the movable desktop frame. */
static unsigned external379;
static char query379[REG374_DATA];
static unsigned match_key379, match_value379;

enum {
    REG380_FIND_KEYS=1u<<0, REG380_FIND_NAMES=1u<<1, REG380_FIND_DATA=1u<<2, REG380_FIND_WHOLE=1u<<3,
    REG380_FIND_FIELDS=REG380_FIND_KEYS|REG380_FIND_NAMES|REG380_FIND_DATA
};
static unsigned find_options380;
static const rede_dialog_checks380 find_checks380={
    .count=4, .required_any=REG380_FIND_FIELDS,
    .label={"Schlü" "ssel","Wertnamen","Daten","Ganze Zeichenfolge vergleichen"}
};

static int contains379(const char *text, const char *needle)
{
    if (!*needle) return 0;
    for (;*text;++text) {
        const char *a=text,*b=needle;
        while (*a && *b) {
            unsigned x=(unsigned char)*a, y=(unsigned char)*b;
            if (x>='A' && x<='Z') x+='a'-'A';
            if (y>='A' && y<='Z') y+='a'-'A';
            if (x!=y) break;
            ++a; ++b;
        }
        if (!*b) return 1;
    }
    return 0;
}

static int match_text380(const char *text)
{
    return find_options380&REG380_FIND_WHOLE ? name_eq(text,query379) : contains379(text,query379);
}

static void find_next379(const registry160_wire *w)
{
    if (!query379[0]) {
        dialog=(reg375_dialog){.type=REG375_SZ,.action=REG379_FIND};
        return;
    }
    uint32_t folded=editor.collapsed;
    editor.collapsed=0;
    keys=0;
    visit(w,1,0);
    editor.collapsed=folded;
    const unsigned stride=REG160_VALUES+1;
    unsigned first=0, target=match_key379?match_key379:editor.key;
    for (unsigned i=0;i<keys;++i)
        if (tree[i].id==target) { first=i*stride; break; }
    if (match_key379) first+=match_value379+1;
    unsigned total=keys*stride;
    for (unsigned i=0;i<total;++i) {
        unsigned cell=(first+i)%total, id=tree[cell/stride].id, slot=cell%stride;
        if (!slot) {
            if (!(find_options380&REG380_FIND_KEYS) ||
                !match_text380(id==1?"Registry":w->keys[id-1].name)) continue;
        } else {
            const reg160_value *v=&w->values[slot-1];
            if (v->key!=id || v->length>sizeof v->data) continue;
            reg374_value_row row;
            value_row(&row,v);
            int name_match=(find_options380&REG380_FIND_NAMES) && match_text380(row.name);
            int data_match=(find_options380&REG380_FIND_DATA) && !print_token(row.name) &&
                           match_text380(row.data);
            if (!name_match && !data_match) continue;
        }
        match_key379=id; match_value379=slot;
        for (unsigned k=id;k>1;) {
            k=w->keys[k-1].parent;
            editor.collapsed&=~(1u<<(k-1));
        }
        editor.key=id;
        editor.value=editor.value_top=editor.data_offset=0;
        editor.tree_left=editor.value_left=0;
        editor.focus=slot!=0;
        preferred_value=slot;
        reveal_key=1;
        feedback=slot?"Registry match in values. F3 finds the next match.":
                      "Registry match in keys. F3 finds the next match.";
        return;
    }
    feedback="No matching registry keys, value names or data.";
}

static void open_find379(void)
{
    dialog=(reg375_dialog){.type=REG375_SZ,.action=REG379_FIND};
    literal(dialog.text,sizeof dialog.text,query379);
}

static void launch_dialog379(void)
{
    unsigned action=dialog.action;
    if (!dialog.type || external379) return;
    static rede_app_dialog379 request;
    request=(rede_app_dialog379){.buttons=2,.input=1};
    const char *title=0,*label=dialog.name,*hint=0;
    switch (action) {
    case REG379_FIND:
        title="Find in Registry"; label="Search text";
        request.checks=find_checks380;
        request.checks.selected=find_options380;
        break;
    case REG378_CONFIRM_IMPORT:
        title="Import Registry File"; label="Apply the selected .reg file?";
        hint=dialog.name;
        request.input=0;
        break;
    case REG377_KEY_DELETE:
        title="Delete Key"; label="Delete this key and its subkeys?";
        hint=dialog.name;
        request.input=0;
        break;
    case REG377_VALUE_DELETE:
        title="Delete Value"; label="Delete the selected registry value?";
        hint=dialog.name;
        request.input=0;
        break;
    case REG377_KEY_CREATE: title="New Key"; label="New key name"; break;
    case REG377_KEY_RENAME: title="Rename Key"; label="New key name"; break;
    case REG377_VALUE_CREATE: title="New Value"; label="New value name"; break;
    case REG377_VALUE_RENAME: title="Rename Value"; label="New value name"; break;
    default:
        if (dialog.type==REG375_BINARY) { title="Edit Binary Value"; hint="Hex bytes (00 11 FF), up to 64 bytes"; }
        else if (dialog.type==REG375_DWORD) {
            title="Edit DWORD (32-bit) Value";
            hint=(dialog.flags&REG375_BASE_HEX)?"Hexadecimal":"Decimal";
            request.buttons=3;
            literal(request.caption[1],sizeof request.caption[1],
                    dialog.flags&REG375_BASE_HEX?"Decimal":"Hex");
        } else title="Edit String";
        break;
    }
    literal(request.title,sizeof request.title,title);
    literal(request.label,sizeof request.label,label);
    literal(request.detail,sizeof request.detail,dialog.message[0]?dialog.message:hint?hint:"");
    literal(request.initial,sizeof request.initial,dialog.text);
    literal(request.caption[0],sizeof request.caption[0],action==REG379_FIND?"Find Next":
            action==REG378_CONFIRM_IMPORT?"Import":
            action==REG377_VALUE_DELETE || action==REG377_KEY_DELETE?"Delete":"OK");
    literal(request.caption[request.buttons-1],sizeof request.caption[0],"Cancel");
    if (file_dialog364(APP379_START,&request,sizeof request)<0) {
        feedback="Could not open the Registry dialog.";
        dialog.type=0;
    } else external379=1;
}

static int read_dialog379(registry160_wire *w)
{
    if (!external379) return 0;
    static rede_dialog_answer379 answer;
    int result=file_dialog364(APP379_RESULT,&answer,sizeof answer);
    if (result==REDE_SAVE_WAITING) return 1;
    external379=0;
    if (result!=REDE_SAVE_WRITTEN || answer.choice>2 ||
        (answer.choice==2 && (dialog.action || dialog.type!=REG375_DWORD))) {
        if (dialog.action==REG379_FIND) dialog.type=0;
        else edit_event(w,REG375_CANCEL,0,0,0);
        return 1;
    }
    if (dialog.action==REG379_FIND) {
        dialog.type=0;
        if (!answer.text[0]) {
            feedback="Enter text to search for.";
            return 1;
        }
        if (!(answer.checked&REG380_FIND_FIELDS)) {
            feedback="Select keys, value names or data to search.";
            return 1;
        }
        literal(query379,sizeof query379,answer.text);
        find_options380=answer.checked&(REG380_FIND_FIELDS|REG380_FIND_WHOLE);
        match_key379=match_value379=0;
        find_next379(w);
        return 1;
    }
    literal(dialog.text,sizeof dialog.text,answer.text);
    dialog.caret=pslen209(dialog.text,sizeof dialog.text);
    dialog.first=0;
    dialog.flags&=~REG375_SELECT_ALL;
    edit_event(w,answer.choice==1?REG375_OK:
               (dialog.flags&REG375_BASE_HEX)?REG375_DECIMAL:REG375_HEX,0,0,0);
    return 1;
}
