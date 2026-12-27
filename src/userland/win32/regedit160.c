#include "registry160.h"
#include "../printing/settings209.h"

enum { CM_SZ=1, CM_BINARY=3, CM_DWORD=4, CM_MULTI_SZ=7 };

static struct {
    unsigned width, height, split, name_width, type_width;
    unsigned key, tree_top, value, value_top, data_offset, focus;
    unsigned tree_left, value_left;
    uint32_t collapsed;
} editor;
typedef struct { uint8_t id, depth, branch; } tree_item;
static tree_item tree[REG160_KEYS];
static unsigned keys;
static unsigned values[REG374_MAX_VALUES];

static unsigned min(unsigned a, unsigned b)
{
    return a < b ? a : b;
}

static unsigned clamp(int n, unsigned lo, unsigned hi)
{
    if (n < (int)lo) return lo;
    if (n > (int)hi) return hi;
    return (unsigned)n;
}

static void text(char *dest, unsigned cap, const char *src, unsigned len)
{
    unsigned n = 0;
    while (n+1 < cap && n < len && src[n])
    {
        unsigned char c = (unsigned char)src[n];
        dest[n++] = c >= 32 && c <= 126 ? (char)c : '?';
    }
    dest[n] = 0;
}

static void literal(char *dest, unsigned cap, const char *src)
{
    text(dest,cap,src,cap);
}

static unsigned children(const registry160_wire *w, unsigned id)
{
    /* The CM allocates IDs in parent-before-child order. */
    for (unsigned i=id; i<REG160_KEYS; i++)
        if (w->keys[i].parent == id)
            return 1;
    return 0;
}

static void visit(const registry160_wire *w, unsigned id, unsigned depth)
{
    unsigned branch = REG374_LEAF;
    if (children(w,id))
        branch = editor.collapsed & (1u<<(id-1)) ? REG374_CLOSED : REG374_OPEN;
    tree[keys++] = (tree_item){(uint8_t)id,(uint8_t)depth,(uint8_t)branch};
    if (branch == REG374_OPEN)
        for (unsigned i=id; i<REG160_KEYS; i++)
            if (w->keys[i].parent == id)
                visit(w,i+1,depth+1);
}

static unsigned find_key(unsigned id)
{
    for (unsigned i=0; i<keys; i++)
        if (tree[i].id == id)
            return i;
    return 0;
}

static unsigned collect_values(const registry160_wire *w)
{
    unsigned count=1;
    values[0]=REG160_VALUES; /* Synthetic default if the key has no unnamed record. */
    for (unsigned i=0; i<REG160_VALUES; i++)
    {
        const reg160_value *v=&w->values[i];
        if (v->key != editor.key || v->length > sizeof v->data)
            continue;
        if (!v->name[0])
            values[0]=i;
        else
            values[count++]=i;
    }
    return count;
}

static const char digits[]="0123456789ABCDEF";

static void dword_text(char *d, const unsigned char *b)
{
    uint32_t n=(uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);
    *d++='0'; *d++='x';
    for (unsigned shift=32; shift; shift-=4)
        *d++=digits[(n>>(shift-4))&15];
    *d++=' '; *d++='(';
    char decimal[10];
    unsigned count=0;
    do
    {
        decimal[count++]=(char)('0'+n%10);
        n/=10;
    } while (n);
    while (count)
        *d++=decimal[--count];
    *d++=')';
    *d=0;
}

static void binary_text(char *d, const reg160_value *v)
{
    for (unsigned i=0; i<v->length; i++)
    {
        if (i) *d++=' ';
        unsigned b=v->data[i];
        *d++=digits[b>>4];
        *d++=digits[b&15];
    }
    *d=0;
}

static void multi_text(char *d, const reg160_value *v)
{
    for (unsigned i=0; i<v->length; i++)
    {
        unsigned ch=v->data[i];
        if (!ch)
        {
            if (i+1==v->length || !v->data[i+1]) break;
            *d++=' '; *d++='|'; *d++=' ';
        }
        else
            *d++=ch >= 32 && ch <= 126 ? (char)ch : '?';
    }
    *d=0;
}

static int print_token(const char *name)
{
    const char *secret="printtoken";
    while (*secret)
    {
        unsigned ch=(unsigned char)*name++;
        if (ch>='A' && ch<='Z') ch+='a'-'A';
        if (ch!=(unsigned char)*secret++) return 0;
    }
    return !*name;
}

static void value_row(reg374_value_row *row, const reg160_value *v)
{
    unsigned type=v ? v->type : CM_SZ;
    const char *type_name=type==CM_SZ ? "REG_SZ" : type==CM_BINARY ? "REG_BINARY" :
                          type==CM_DWORD ? "REG_DWORD" : type==CM_MULTI_SZ ? "REG_MULTI_SZ" :
                          type==0 ? "REG_NONE" : "REG_UNKNOWN";
    literal(row->type,sizeof row->type,type_name);
    if (!v || !v->name[0])
        literal(row->name,sizeof row->name,"(Standard)");
    else
        text(row->name,sizeof row->name,v->name,sizeof v->name);
    if (!v)
        literal(row->data,sizeof row->data,"(not set)");
    else if (print_token(row->name))
        literal(row->data,sizeof row->data,"(hidden)");
    else if (type==CM_SZ)
        text(row->data,sizeof row->data,(const char *)v->data,v->length);
    else if (type==CM_DWORD)
    {
        if (v->length==4) dword_text(row->data,v->data);
        else literal(row->data,sizeof row->data,"(invalid data)");
    }
    else if (type==CM_MULTI_SZ)
        multi_text(row->data,v);
    else
        binary_text(row->data,v);
}

#include "regedit_dialog375.h"
#include "regedit_dialog379.h"
#include "regedit_popup379.h"

static void geometry(reg374_view *v, unsigned command, int arg)
{
    unsigned w=editor.width, h=editor.height;
    if (w<REG374_MIN_W || h<REG374_ROW_TOP+REG374_FOOT+2*REG379_BAR+2)
    {
        v->split=v->type_x=v->data_x=v->right=v->bottom=v->rows=0;
        return;
    }
    v->right=w-REG374_MARGIN;
    v->bottom=h-REG374_FOOT;
    v->rows=min(REG374_MAX_VALUES,(v->bottom-REG374_ROW_TOP-2-REG379_BAR)/REG374_LINE);
    unsigned tree_min=w>=320 ? 84 : REG374_MARGIN+32;
    unsigned name_min=w>=320 ? 58 : 24;
    unsigned type_min=w>=320 ? 76 : 24;
    unsigned data_min=w>=320 ? 56 : 24;
    unsigned right=v->right-REG379_BAR;
    unsigned split_max=right-REG374_GAP-2-name_min-type_min-data_min;
    v->split=clamp(command==REG374_SPLIT ? arg : (int)editor.split,tree_min,split_max);
    if (command==REG374_SPLIT)
        editor.split=v->split;
    unsigned left=v->split+REG374_GAP+2;
    unsigned first=clamp(command==REG374_TYPE_EDGE ? arg : (int)(left+editor.name_width),
                         left+name_min,right-type_min-data_min);
    if (command==REG374_TYPE_EDGE)
        editor.name_width=first-left;
    unsigned second=clamp(command==REG374_DATA_EDGE ? arg : (int)(first+editor.type_width),
                          first+type_min,right-data_min);
    if (command==REG374_DATA_EDGE)
        editor.type_width=second-first;
    v->type_x=first;
    v->data_x=second;
}

static unsigned scroll(unsigned top, int delta, unsigned total, unsigned rows)
{
    if (delta>(int)total) delta=(int)total;
    if (delta<-(int)total) delta=-(int)total;
    return clamp((int)top+delta,0,total>rows ? total-rows : 0);
}

/* A scroll arrow moves one row or column. A track gesture gives an
 * absolute position derived from the exact thumb track in the compositor. */
static unsigned bar_position379(unsigned pos, int arg, unsigned limit)
{
    if (arg==-1) return pos ? pos-1 : 0;
    if (arg==-2) return pos<limit ? pos+1 : limit;
    return clamp(arg,0,limit);
}

static unsigned clipped379(unsigned length,unsigned pixels)
{
    unsigned columns=pixels/8;
    return length>columns ? length-columns : 0;
}

static void pan379(char *caption,unsigned capacity,unsigned offset)
{
    unsigned n=pslen209(caption,capacity);
    offset=min(offset,n);
    text(caption,capacity,caption+offset,n-offset);
}

static unsigned reveal(unsigned at, unsigned top, unsigned total, unsigned rows)
{
    if (at<top) top=at;
    if (rows && at>=top+rows) top=at+1-rows;
    return scroll(top,0,total,rows);
}

static unsigned move(unsigned at, unsigned total, unsigned scan, unsigned rows)
{
    if (scan==0x48) return at ? at-1 : 0;
    if (scan==0x50) return min(at+1,total-1);
    if (scan==0x47) return 0;
    if (scan==0x4f) return total-1;
    if (scan==0x49) return at>rows ? at-rows : 0;
    if (scan==0x51) return min(at+rows,total-1);
    return at;
}

uint32_t panel_entry159(panel159_wire *p)
{
    if (!p || p->version!=PANEL159_ABI || p->kind!=REG160_KIND ||
        (p->op>3 && (p->op!=6 || p->b!=REDE_FILE_DIALOG_EVENT)))
        return 1;
    registry160_wire *w=(registry160_wire *)p;
    if (w->keys[0].parent!=UINT32_MAX)
        return 1;
    if (p->op==0)
    {
        print_settings209 cfg;
        (void)psregistry209(&cfg,0);
        volatile char *secret=(volatile char *)&cfg;
        for (unsigned i=0; i<sizeof cfg; i++) secret[i]=0;
        dialog.type=0; feedback=0; preferred_value=reveal_key=0;
        context_key=context_has_value=0;
        pending378=imported378=0;
        external379=match_key379=match_value379=0;
        query379[0]=0;
        find_options380=REG380_FIND_FIELDS;
        editor.width=REG374_DEFAULT_W; editor.height=REG374_DEFAULT_H;
        editor.split=170; editor.name_width=112; editor.type_width=96;
        editor.key=1;
        editor.tree_left=editor.value_left=0;
        popup_input379(REG379_DISMISS,0);
        editor.tree_top=editor.value=editor.value_top=editor.data_offset=editor.focus=editor.collapsed=0;
    }
    int layout=p->op==1 && p->a && p->b && p->a<=REG374_LIMIT && p->b<=REG374_LIMIT;
    if (layout)
    {
        layout=p->a!=editor.width || p->b!=editor.height;
        editor.width=p->a; editor.height=p->b;
    }
    unsigned command=p->op==2 ? p->a : 0;
    unsigned scan=p->op==3 ? p->b : 0;
    if (command>=REG379_MOVE && command<=REG379_DISMISS)
        command=popup_input379(command,p->b);
    w->edit.key=0;
    w->import_size=0;
    if (p->op==6 && !read_dialog379(w))
        file_event378();
    if (dialog.type)
    {
        edit_event(w,command,p->b,p->op==3 ? p->a : 0,scan);
        command=scan=0;
    }
    if (scan==0x21 && p->a==6) { open_find379(); scan=0; }
    if (scan==0x3d) { find_next379(w); scan=0; }
    reg374_view *v=&w->view;
    geometry(v,command,(int32_t)p->b);
    unsigned tree_rows=v->bottom?(v->bottom-REG379_TREE_TOP-2-REG379_BAR)/REG374_LINE:0;
    unsigned step_page=editor.focus?v->rows:tree_rows;
    if (!step_page) step_page=1;

    keys=0;
    visit(w,1,0);
    unsigned at=find_key(editor.key);
    editor.tree_top=scroll(editor.tree_top,0,keys,tree_rows);
    if (scan==0x0f) editor.focus^=1;
    int reveal_tree=reveal_key || layout || (scan==0x0f && !editor.focus);
    reveal_key=0;
    int reveal_value=layout || (scan==0x0f && editor.focus);
    int toggle=0;
    if ((command==REG374_SELECT_KEY || command==REG374_TOGGLE_KEY || command==REG377_CONTEXT_KEY) &&
        p->b<tree_rows && p->b+editor.tree_top<keys)
    {
        at=p->b+editor.tree_top;
        editor.focus=0;
        reveal_tree=1;
        toggle=command==REG374_TOGGLE_KEY;
    }
    if (scan && !editor.focus && scan!=0x0f)
    {
        at=move(at,keys,scan,step_page);
        reveal_tree=1;
        unsigned branch=tree[at].branch;
        toggle=scan==0x1c || (scan==0x4b && branch==REG374_OPEN) ||
                              (scan==0x4d && branch==REG374_CLOSED);
        if (!toggle)
        {
            if (scan==0x4b && at)
                at=find_key(w->keys[tree[at].id-1].parent);
            else if (scan==0x4d && branch==REG374_OPEN && at+1<keys)
                ++at;
        }
    }
    unsigned id=tree[at].id, branch=tree[at].branch;
    if (command>=REG378_IMPORT && command<=REG378_EXPORT_BRANCH)
        start_file378(w,command,id);
    if (toggle && branch!=REG374_LEAF)
    {
        editor.collapsed^=1u<<(id-1);
        keys=0;
        visit(w,1,0);
        at=find_key(id);
        reveal_tree=1;
    }
    if (editor.key!=id)
    {
        editor.key=id;
        editor.value=editor.value_top=editor.data_offset=editor.value_left=0;
    }
    if (command==REG379_SCROLL_TREE)
        editor.tree_top=bar_position379(editor.tree_top,(int32_t)p->b,keys>tree_rows?keys-tree_rows:0);
    else if (command==REG374_WHEEL_TREE)
        editor.tree_top=scroll(editor.tree_top,(int32_t)p->b,keys,tree_rows);
    else if (reveal_tree)
        editor.tree_top=reveal(at,editor.tree_top,keys,tree_rows);
    else
        editor.tree_top=scroll(editor.tree_top,0,keys,tree_rows);

    unsigned count=collect_values(w), value=min(editor.value,count-1);
    editor.value_top=scroll(editor.value_top,0,count,v->rows);
    if (preferred_value)
    {
        for (unsigned i=0; i<count; ++i)
            if (values[i]+1==preferred_value) { value=i; break; }
        preferred_value=0;
        reveal_value=1;
    }
    if ((command==REG374_SELECT_VALUE || command==REG375_OPEN_VALUE || command==REG377_CONTEXT_VALUE) &&
        p->b<v->rows && p->b+editor.value_top<count)
    {
        editor.focus=1;
        value=p->b+editor.value_top;
        reveal_value=1;
        if (command==REG375_OPEN_VALUE)
        {
            unsigned index=values[value];
            start_edit(editor.key,index==REG160_VALUES ? 0 : &w->values[index]);
        }
    }
    if (scan && editor.focus && scan!=0x0f)
    {
        value=move(value,count,scan,step_page);
        reveal_value=1;
        if (scan==0x1c)
        {
            unsigned index=values[value];
            start_edit(editor.key,index==REG160_VALUES ? 0 : &w->values[index]);
        }
    }
    if (value!=editor.value) editor.data_offset=0;
    editor.value=value;
    unsigned index=values[value];
    const reg160_value *selected=index==REG160_VALUES ? 0 : &w->values[index];
    if (command==REG377_CONTEXT_KEY || command==REG377_CONTEXT_VALUE)
    {
        context_key=editor.key;
        popup_context379(command==REG377_CONTEXT_VALUE,p->b==UINT32_MAX);
        context_has_value=command==REG377_CONTEXT_VALUE && p->b<v->rows && selected &&
                          p->b+editor.value_top<count;
        if (context_has_value) literal(context_value,sizeof context_value,selected->name);
    }
    if (command>=REG377_NEW_KEY && command<=REG377_DELETE_VALUE)
    {
        if (context_key!=editor.key)
            feedback="The selected key changed. Open its context menu again.";
        else
        {
            const reg160_value *target=0;
            if (context_has_value)
                for (unsigned i=0; i<REG160_VALUES; ++i)
                    if (w->values[i].key==context_key && w->values[i].length<=64 &&
                        name_eq(w->values[i].name,context_value)) { target=&w->values[i]; break; }
            start_manage(w,command,target);
        }
        context_key=context_has_value=0;
    }
    if (command==REG379_SCROLL_VALUES)
        editor.value_top=bar_position379(editor.value_top,(int32_t)p->b,count>v->rows?count-v->rows:0);
    else if (command==REG374_WHEEL_VALUES)
        editor.value_top=scroll(editor.value_top,(int32_t)p->b,count,v->rows);
    else if (reveal_value)
        editor.value_top=reveal(value,editor.value_top,count,v->rows);

    v->focus=editor.focus;
    v->tree_visible=min(tree_rows,keys-editor.tree_top);
    v->value_visible=min(v->rows,count-editor.value_top);
    v->tree_selected=at-editor.tree_top<v->tree_visible ? at-editor.tree_top : UINT32_MAX;
    v->value_selected=value-editor.value_top<v->value_visible ? value-editor.value_top : UINT32_MAX;
    unsigned tree_max=0,value_max=0;
    if (v->right) {
        for (unsigned i=0;i<keys;++i) {
            unsigned start=min(14+tree[i].depth*12,(v->split>44?v->split-44:10))+14;
            unsigned edge=v->split-3-REG379_BAR;
            unsigned pixels=edge>start?edge-start:0;
            unsigned length=pslen209(tree[i].id==1?"Registry":w->keys[tree[i].id-1].name,32);
            unsigned hidden=clipped379(length,pixels);
            if (hidden>tree_max) tree_max=hidden;
        }
        for (unsigned i=0;i<count;++i) {
            reg374_value_row row;
            unsigned slot=values[i];
            value_row(&row,slot==REG160_VALUES?0:&w->values[slot]);
            unsigned name=clipped379(pslen209(row.name,sizeof row.name),v->type_x-v->split-16);
            unsigned type=clipped379(pslen209(row.type,sizeof row.type),v->data_x-v->type_x-8);
            unsigned data=clipped379(pslen209(row.data,sizeof row.data),v->right-v->data_x-9-REG379_BAR);
            if (name>value_max) value_max=name;
            if (type>value_max) value_max=type;
            if (data>value_max) value_max=data;
        }
    }
    editor.tree_left=min(editor.tree_left,tree_max);
    editor.value_left=min(editor.value_left,value_max);
    if (command==REG379_LEFT_TREE)
        editor.tree_left=bar_position379(editor.tree_left,(int32_t)p->b,tree_max);
    if (command==REG379_LEFT_VALUES)
        editor.value_left=bar_position379(editor.value_left,(int32_t)p->b,value_max);
    w->scroll=(reg379_scrolls){tree_rows,editor.tree_top,keys,editor.value_top,count,
                               editor.tree_left,tree_max,editor.value_left,value_max};
    for (unsigned i=0; i<v->tree_visible; i++)
    {
        tree_item item=tree[editor.tree_top+i];
        reg374_tree_row *r=&v->tree[i];
        r->depth=item.depth; r->branch=item.branch;
        literal(r->name,sizeof r->name,item.id==1 ? "Registry" : w->keys[item.id-1].name);
        pan379(r->name,sizeof r->name,editor.tree_left);
    }
    for (unsigned i=0; i<v->value_visible; i++)
    {
        reg374_value_row *r=&v->values[i];
        unsigned index=values[editor.value_top+i];
        const reg160_value *record=index==REG160_VALUES ? 0 : &w->values[index];
        value_row(r,record);
        if (i==v->value_selected)
        {
            unsigned len=pslen209(r->data,sizeof r->data);
            unsigned stride=record && record->type==CM_BINARY && !print_token(r->name) ? 3 : 1;
            if (editor.focus && scan==0x4b)
                editor.data_offset=editor.data_offset>=stride ? editor.data_offset-stride : 0;
            if (editor.focus && scan==0x4d)
                editor.data_offset+=stride;
            editor.data_offset=min(editor.data_offset,len ? len-1 : 0);
            if (stride==3) editor.data_offset-=editor.data_offset%3;
            text(r->data,sizeof r->data,r->data+editor.data_offset,len-editor.data_offset);
        }
        pan379(r->name,sizeof r->name,min(editor.value_left,
               clipped379(pslen209(r->name,sizeof r->name),v->type_x-v->split-16)));
        pan379(r->type,sizeof r->type,min(editor.value_left,
               clipped379(pslen209(r->type,sizeof r->type),v->data_x-v->type_x-8)));
        pan379(r->data,sizeof r->data,editor.value_left);
    }
    if (!w->edit.key && !w->import_size) launch_dialog379();
    w->dialog=dialog;
    w->dialog.menu_mask=key_menu_mask(w,editor.key)|value_menu_mask(selected);
    if (command==REG379_POPUP)
        popup_open379(w->dialog.menu_mask,p->b);
    popup_snapshot379(w);
    p->mode=dialog.type!=0;
    p->adapter=p->available=p->automatic=p->focus=p->help=p->selected=0;
    literal(p->status,sizeof p->status,feedback ? feedback : editor.focus ?
            "Double-click or Enter to edit | Left/Right scroll data" :
            "Left/Right expand/collapse | Tab switches panes");
    return 0;
}
