/* Included by regedit160.c. The PE owns the draft until a verified commit. */
static reg375_dialog dialog;
static reg375_edit draft;
static const char *feedback;
static unsigned preferred_value, reveal_key;
static unsigned context_key, context_has_value;
static char context_value[32];
#include "regedit_file378.h"

static int name_eq(const char *a, const char *b)
{
    while (*a && *b)
    {
        unsigned x=(unsigned char)*a++, y=(unsigned char)*b++;
        if (x>='a' && x<='z') x-='a'-'A';
        if (y>='a' && y<='z') y-='a'-'A';
        if (x!=y) return 0;
    }
    return *a==*b;
}

static unsigned key_menu_mask(const registry160_wire *w, unsigned id)
{
    const reg160_key *key=&w->keys[id-1];
    if (id==1 || (key->parent==1 && (name_eq(key->name,"HKEY_LOCAL_MACHINE") ||
                                    name_eq(key->name,"HKEY_CURRENT_USER")))) return 0;
    uint32_t mask=reg377_tree((const unsigned char *)w->keys,id);
    for (unsigned i=0; i<REG160_VALUES; ++i)
        if (reg377_contains(mask,w->values[i].key) && print_token(w->values[i].name))
            return 1;
    return 3;
}

static unsigned value_menu_mask(const reg160_value *value)
{
    return !value || print_token(value->name) ? 0 : value->name[0] ? 12 : 8;
}

static void start_manage(registry160_wire *w, unsigned command, const reg160_value *value)
{
    unsigned id=editor.key;
    const reg160_key *key=&w->keys[id-1];
    unsigned action, type=REG375_SZ;
    const char *name=id==1 ? "Registry" : key->name;
    switch (command)
    {
    case REG377_NEW_KEY: action=REG377_KEY_CREATE; break;
    case REG377_RENAME_KEY: action=REG377_KEY_RENAME; break;
    case REG377_DELETE_KEY: action=REG377_KEY_DELETE; break;
    case REG377_RENAME_VALUE:
    case REG377_DELETE_VALUE:
        action=command==REG377_RENAME_VALUE ? REG377_VALUE_RENAME : REG377_VALUE_DELETE;
        name=value && value->name[0] ? value->name : "(Standard)";
        break;
    default:
        action=REG377_VALUE_CREATE;
        type=command==REG377_NEW_BINARY ? REG375_BINARY :
             command==REG377_NEW_DWORD ? REG375_DWORD : REG375_SZ;
        break;
    }
    if ((action==REG377_KEY_RENAME && !(key_menu_mask(w,id)&1)) ||
        (action==REG377_KEY_DELETE && !(key_menu_mask(w,id)&2)) ||
        (action==REG377_VALUE_RENAME && !(value_menu_mask(value)&4)) ||
        (action==REG377_VALUE_DELETE && !(value_menu_mask(value)&8)))
    {
        feedback="This registry item is protected.";
        return;
    }
    draft=(reg375_edit){.key=id,.type=type,.action=action,.parent=key->parent};
    dialog=(reg375_dialog){.type=REG375_SZ,.action=action};
    literal(dialog.name,sizeof dialog.name,name);
    if (action==REG377_KEY_RENAME || action==REG377_KEY_DELETE)
    {
        literal(draft.name,sizeof draft.name,key->name);
        if (action==REG377_KEY_DELETE)
        {
            const unsigned char *cm=(const unsigned char *)w->keys;
            draft.stamp=reg377_stamp(cm,reg377_tree(cm,id));
        }
    }
    else if (action==REG377_VALUE_RENAME || action==REG377_VALUE_DELETE)
    {
        draft.type=value->type;
        draft.before=value->length+1;
        literal(draft.name,sizeof draft.name,value->name);
        for (unsigned i=0; i<value->length; ++i) draft.old_data[i]=value->data[i];
    }
    if (action!=REG377_KEY_DELETE && action!=REG377_VALUE_DELETE)
    {
        const char *initial=action==REG377_KEY_CREATE ? "New Key" :
                            action==REG377_VALUE_CREATE ? "New Value" : name;
        literal(dialog.text,sizeof dialog.text,initial);
        dialog.caret=pslen209(dialog.text,sizeof dialog.text);
        dialog.flags=REG375_SELECT_ALL;
    }
    feedback=0;
}

static int hex_digit(unsigned c)
{
    if (c>='0' && c<='9') return (int)c-'0';
    if (c>='A' && c<='F') return (int)c-'A'+10;
    if (c>='a' && c<='f') return (int)c-'a'+10;
    return -1;
}

static int parse_binary(const char *s, unsigned char *data, uint32_t *length)
{
    unsigned n=0;
    while (*s)
    {
        if (*s==' ' || *s=='\t') { ++s; continue; }
        int hi=hex_digit((unsigned char)*s++);
        int lo=hex_digit((unsigned char)*s);
        if (hi<0 || lo<0 || n>=64) return 0;
        ++s;
        data[n++]=(unsigned char)(hi*16+lo);
    }
    *length=n;
    return 1;
}

static int parse_number(const char *s, unsigned base, uint32_t *out)
{
    while (*s==' ') ++s;
    if (base==16 && s[0]=='0' && (s[1]=='x' || s[1]=='X')) s+=2;
    uint32_t n=0;
    unsigned count=0;
    while (*s && *s!=' ')
    {
        int d=hex_digit((unsigned char)*s++);
        if (d<0 || (unsigned)d>=base || n>(UINT32_MAX-(unsigned)d)/base)
            return 0;
        n=n*base+(unsigned)d;
        ++count;
    }
    while (*s==' ') ++s;
    if (*s || !count) return 0;
    *out=n;
    return 1;
}

static void format_number(uint32_t n, unsigned base)
{
    char reversed[10];
    unsigned count=0;
    do
    {
        reversed[count++]=digits[n%base];
        n/=base;
    } while (n);
    unsigned i=0;
    while (count) dialog.text[i++]=reversed[--count];
    dialog.text[i]=0;
    dialog.caret=i;
    dialog.first=0;
}

static void start_edit(unsigned key, const reg160_value *value)
{
    const char *name=value ? value->name : "";
    unsigned type=value ? value->type : REG375_SZ;
    if (print_token(name) || (type!=REG375_SZ && type!=REG375_BINARY && type!=REG375_DWORD))
    {
        feedback="This registry value is read-only.";
        return;
    }
    if (value && ((type==REG375_DWORD && value->length!=4) ||
                  (type==REG375_SZ && (!value->length || value->data[value->length-1]))))
    {
        feedback="The value has an invalid data length.";
        return;
    }
    draft=(reg375_edit){.key=key,.type=type};
    literal(draft.name,sizeof draft.name,name);
    if (value)
    {
        draft.before=value->length+1;
        for (unsigned i=0; i<value->length; i++) draft.old_data[i]=value->data[i];
    }
    dialog=(reg375_dialog){.flags=REG375_SELECT_ALL};
    literal(dialog.name,sizeof dialog.name,*name ? name : "(Standard)");
    if (value && type==REG375_SZ)
    {
        unsigned n=pslen209((const char *)value->data,value->length);
        for (unsigned i=0; i<n; i++)
            if (value->data[i]<32 || value->data[i]>126)
            {
                feedback="The string contains non-displayable bytes.";
                return;
            }
        text(dialog.text,sizeof dialog.text,(const char *)value->data,n);
    }
    else if (value && type==REG375_BINARY)
        binary_text(dialog.text,value);
    else if (value)
    {
        uint32_t number=0;
        for (unsigned i=0; i<4; i++) number|=(uint32_t)value->data[i]<<(8*i);
        dialog.flags|=REG375_BASE_HEX;
        format_number(number,16);
    }
    dialog.type=type;
    dialog.caret=pslen209(dialog.text,sizeof dialog.text);
    dialog.first=0;
    feedback=0;
}

static void submit_edit(registry160_wire *w)
{
    unsigned len=pslen209(dialog.text,sizeof dialog.text);
    if (dialog.action)
    {
        if (dialog.action!=REG377_KEY_DELETE && dialog.action!=REG377_VALUE_DELETE)
        {
            for (unsigned i=0; i<len; ++i)
                if (dialog.text[i]=='/' || dialog.text[i]=='\\')
                {
                    literal(dialog.message,sizeof dialog.message,"Names cannot contain / or \\.");
                    return;
                }
            if (!len || len>=sizeof draft.new_name)
            {
                literal(dialog.message,sizeof dialog.message,"Enter a name of 1 to 31 ASCII characters.");
                return;
            }
            literal(draft.new_name,sizeof draft.new_name,dialog.text);
        }
        w->edit=draft;
        return;
    }
    if (dialog.type==REG375_SZ)
    {
        if (len>=64)
        {
            literal(dialog.message,sizeof dialog.message,"Use up to 63 ASCII characters.");
            return;
        }
        draft.length=len+1;
        for (unsigned i=0; i<=len; i++) draft.data[i]=(unsigned char)dialog.text[i];
    }
    else if (dialog.type==REG375_BINARY)
    {
        if (!parse_binary(dialog.text,draft.data,&draft.length))
        {
            literal(dialog.message,sizeof dialog.message,"Enter up to 64 hexadecimal bytes, for example 00 11 FF.");
            return;
        }
    }
    else
    {
        uint32_t number;
        unsigned base=dialog.flags&REG375_BASE_HEX ? 16 : 10;
        if (!parse_number(dialog.text,base,&number))
        {
            literal(dialog.message,sizeof dialog.message,"Enter a value between 0 and 4294967295 (FFFFFFFF hex).");
            return;
        }
        draft.length=4;
        for (unsigned i=0; i<4; i++) draft.data[i]=(unsigned char)(number>>(8*i));
    }
    w->edit=draft;
}

static void edit_result(unsigned result)
{
    unsigned status=result&255, selected=result>>8;
    if (status==REG375_SAVED || status==REG375_ONE_COPY)
    {
        dialog.type=0;
        if (dialog.action==REG377_KEY_CREATE || dialog.action==REG377_KEY_DELETE)
        {
            if (dialog.action==REG377_KEY_CREATE)
                editor.collapsed&=~(1u<<(draft.key-1));
            editor.key=selected;
            editor.value=editor.value_top=editor.data_offset=0;
            reveal_key=1;
        }
        else if (dialog.action==REG377_VALUE_CREATE || dialog.action==REG377_VALUE_RENAME)
            preferred_value=selected;
        else if (dialog.action==REG377_VALUE_DELETE)
            editor.value=editor.value_top=editor.data_offset=0;
        feedback=status==REG375_ONE_COPY ? "Saved in one hive. Backup copy could not be updated." :
                 dialog.action ? "Registry change saved." : "Registry value saved.";
        return;
    }
    const char *message=status==REG375_STORAGE ? "Could not write the registry hive. Your draft is still open." :
                        status==REG375_CHANGED ? (dialog.action ?
                            "The item changed. Cancel and reopen it before trying again." :
                            "The value changed. Cancel and reopen it before editing again.") :
                        status==REG375_FULL ? "No free registry IDs or value entries." :
                        status==REG377_DUPLICATE ? "This name already exists here." :
                        status==REG377_PROTECTED ? "This registry item is protected." :
                        "The registry rejected this value.";
    literal(dialog.message,sizeof dialog.message,message);
}

static void edit_event(registry160_wire *w, unsigned command, unsigned arg,
                       unsigned ch, unsigned scan)
{
    if (dialog.action==REG378_CONFIRM_IMPORT)
    {
        confirm_import378(w,command,arg,ch,scan);
        return;
    }
    if (command==REG375_CANCEL || ch==27 || scan==0x01)
    {
        dialog.type=0;
        return;
    }
    if (command==REG375_OK || scan==0x1c)
    {
        submit_edit(w);
        return;
    }
    if (command==REG375_RESULT)
    {
        edit_result(arg);
        return;
    }
    if (dialog.action==REG377_KEY_DELETE || dialog.action==REG377_VALUE_DELETE) return;
    if ((command==REG375_HEX || command==REG375_DECIMAL) && dialog.type==REG375_DWORD)
    {
        unsigned base=dialog.flags&REG375_BASE_HEX ? 16 : 10;
        unsigned target=command==REG375_HEX ? 16 : 10;
        uint32_t number;
        if (target==base) return;
        if (!parse_number(dialog.text,base,&number))
        {
            literal(dialog.message,sizeof dialog.message,"Correct the number before changing its base.");
            return;
        }
        dialog.flags=target==16 ? REG375_BASE_HEX : 0;
        format_number(number,target);
        dialog.message[0]=0;
        return;
    }

    unsigned n=pslen209(dialog.text,sizeof dialog.text);
    unsigned pos=dialog.caret;
    unsigned all=dialog.flags&REG375_SELECT_ALL;
    if (ch==1)
    {
        dialog.flags|=REG375_SELECT_ALL;
        dialog.first=0;
        return;
    }
    if (command==REG375_CARET)
        pos=min(n,dialog.first+min(arg,REG375_VISIBLE-1));
    else if (scan==0x4b)
        pos=all || !pos ? 0 : pos-1;
    else if (scan==0x4d)
        pos=all ? n : min(n,pos+1);
    else if (scan==0x47)
        pos=0;
    else if (scan==0x4f)
        pos=n;
    else if (ch==8 || scan==0x0e || scan==0x53)
    {
        if (all) { dialog.text[0]=0; pos=0; }
        else if (scan==0x53 || pos)
        {
            unsigned at=scan==0x53 ? pos : --pos;
            if (at<n)
                for (unsigned i=at; i<n; i++) dialog.text[i]=dialog.text[i+1];
        }
        dialog.message[0]=0;
    }
    else if (ch>=32 && ch<=126)
    {
        unsigned limit=dialog.action ? 31 : dialog.type==REG375_SZ ? 63 : REG374_DATA-1;
        if (all) n=pos=0;
        if (n>=limit) return;
        for (unsigned i=n; i>pos; i--) dialog.text[i]=dialog.text[i-1];
        dialog.text[pos++]=(char)ch;
        dialog.text[n+1]=0;
        dialog.message[0]=0;
    }
    else
        return;

    dialog.flags&=~REG375_SELECT_ALL;
    dialog.caret=pos;
    if (pos<dialog.first) dialog.first=pos;
    if (pos-dialog.first>=REG375_VISIBLE)
        dialog.first=pos-(REG375_VISIBLE-1);
}
