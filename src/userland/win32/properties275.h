/* All inspector edits go through the source editor. Never execute a form
   to discover its properties. A handler and its binding share one Undo. */
enum { TEXT275 = 4, CLICK275 = 5, STATE275 = 6, DRAG_DOCK275 = 275 };
static const char *const keys275[] = {"Left","Top","Width","Height","Text","OnClick"};
static Widget273 *current275(Form273 *d)
{
    return d->selected < 0 ? &d->form : d->buttons+d->selected;
}
static int has_state275(Widget273 *w)
{
    return w->kind==CHECK275 || w->kind==RADIO275 || w->kind==LIST275;
}
static const char *key275(Widget273 *w,int field)
{
    if(field>=PROP_FIRST292 && field<PROP_FIRST292+PROP_COUNT292) return prop_keys292[field-PROP_FIRST292];
    return field==STATE275 ? (w->kind==LIST275 ? "ItemIndex" : "Checked") : keys275[field];
}
static void value275(Widget273 *w, int field, char *s)
{
    if (field == STATE275) digits(s,w->state);
    else if (field >= TEXT275)
        copy(s,64,field==CLICK275 ? w->handler : w->text);
    else
    {
        int v[4];
        dimensions273(w->bounds,v);
        if (v[field] < 0) *s++ = '-';
        digits(s,v[field] < 0 ? -v[field] : v[field]);
    }
}
static void value292(Form273 *d,int field,char *s)
{
    if(field>=PROP_FIRST292 && field<PROP_FIRST292+PROP_COUNT292)
        copy(s,64,d->prop292[field-PROP_FIRST292]);
    else value275(current275(d),field,s);
}
static int identifier275(const char *s)
{
    static const char *const reserved[] = {
        "DO","CLASS","OF","ENDCLASS","TRY","CATCH","FINALLY","ENDTRY","END","NEW",
        "THROW","RAISE","WITH","ENDWITH","PROCEDURE","RETURN","PUBLIC","PRIVATE",
        "PROTECTED","LOCAL","IF","ELSE","ENDIF","FUNCTION","WHILE","ENDWHILE",
        "FOR","TO","ENDFOR","BREAK","PROPERTY",0
    };
    if (!s[0] || (s[0]>='0' && s[0]<='9')) return 0;
    for (int i=0; s[i]; i++) if (!is_word243(s[i])) return 0;
    for (int i=0; reserved[i]; i++) if (same273(reserved[i],s)) return 0;
    return 1;
}
/* A method in another class, a commented signature and a string literal
   must never be treated as the handler of this instance. */
static int method275(Form273 *d, const char *name)
{
    int nested = 0;
    for (int ln=max(0,d->classStart); ln<code243.lineCount; ++ln)
    {
        int pos=starts246[ln], end=end243(ln);
        while (pos<end && pos < d->endClass)
        {
            Token273 t[12];
            int n=statement273(&pos,end,t);
            if (!n) continue;
            int k=token273(t[0],"PRIVATE") || token273(t[0],"PUBLIC") ||
                  token273(t[0],"PROTECTED");
            if (n<=k) continue;
            if (d->classStart<0)
            {
                if (token273(t[k],"CLASS")) nested=1;
                if (token273(t[k],"ENDCLASS")) nested=0;
                if (nested) continue;
            }
            if (n>k+1 && (token273(t[k],"PROCEDURE") || token273(t[k],"FUNCTION")) &&
                token273(t[k+1],name))
                return t[k].a;
        }
    }
    return -1;
}
static void goto275(Form273 *d, int pos)
{
    copy(edit241.dock.selected,64,d->selected<0 ? "" : current275(d)->path);
    leave273();
    code243.anchor = edit241.pos = min(edit241.n,pos);
    edit241.left = 0;
    edit241.top = max(0,line243(edit241.pos)-2);
    code243.preferred = -1;
    status("Event handler. F4 returns to the Form Designer.");
}
static int seed_field275(Form273 *d, const char *block, const char *stub);
static int change275(Form273 *d, int field, const char *value, int jump)
{
    Widget273 *w=current275(d);
    const char *nl=newline273();
    int at=d->insert, end=at, selected=d->selected;
    char original[64], literal[150], block[BLOCK273], stub[256];
    value292(d,field,original);
    int event=field==CLICK275, same=equal(original,value);
    int found=event && *value ? method275(d,value) : -1;
    if (same && (!event || !*value || found>=0))
    {
        d->field=-1;
        if (jump && found>=0) goto275(d,found);
        return 1;
    }
    stub[0]=block[0]=literal[0]=0;
    if (event)
    {
        if (*value && !identifier275(value))
        {
            status("Use a procedure name without spaces, brackets or class::.");
            return 0;
        }
        if (*value && found<0)
        {
            if (d->classStart>=0 && d->endClass==edit241.n)
            {
                status("Add ENDCLASS before creating a method.");
                return 0;
            }
            copy(stub,sizeof stub,nl);
            append(stub,sizeof stub,"#ifdef WIN32");
            append(stub,sizeof stub,nl);
            append(stub,sizeof stub,"  PROCEDURE ");
            append(stub,sizeof stub,value);
            append(stub,sizeof stub,nl);
            append(stub,sizeof stub,"    ");
            append(stub,sizeof stub,nl);
            append(stub,sizeof stub,"    RETURN");
            append(stub,sizeof stub,nl);
            append(stub,sizeof stub,"#endif");
            append(stub,sizeof stub,nl);
        }
        if (w->binding && *value && !d->blank)
        {
            at=w->binding;
            end=at+length(original);
            copy(literal,sizeof literal,value);
        }
        else
        {
            copy(literal,sizeof literal,*value ? "class::" : "0");
            append(literal,sizeof literal,value);
        }
    }
    else if (field>=PROP_FIRST292 && field<PROP_FIRST292+PROP_COUNT292)
    {
        /* Store explicit WFM literals. Empty means unset; don't generate invalid code. */
        int j=field-PROP_FIRST292, n=length(value);
        if (d->selected>=0 || !n) { status("Enter a WFM literal, e.g. .T., 12 or \"Arial\"."); return 0; }
        int ok=same273(value,".T.") || same273(value,".F.");
        if(value[0]=='\"' || value[0]=='\'')
        {
            int quote=value[0]; ok=n>=2 && value[n-1]==quote;
            for(int i=1;ok && i<n-1;i++)
                if(value[i]==quote && (i+1>=n-1 || value[++i]!=quote)) ok=0;
        }
        else if(!ok)
        {
            int i=value[0]=='-'; ok=i<n;
            for(;ok && i<n;i++) if(value[i]<'0' || value[i]>'9') ok=0;
        }
        if(!ok) { status("Use a quoted string, integer, .T. or .F."); return 0; }
        if(d->propStart292[j]) { at=d->propStart292[j]; end=d->propEnd292[j]; }
        copy(literal,sizeof literal,value);
    }
    else if (field==TEXT275)
    {
        if (w->textStart)
        {
            at=w->textStart;
            end=w->textEnd;
        }
        int j=0;
        literal[j++]='"';
        for (int i=0; value[i]; ++i)
        {
            if (value[i]=='"') literal[j++]='"';
            literal[j++]=value[i];
        }
        literal[j++]='"';
        literal[j]=0;
    }
    else
    {
        int neg=(*value=='-' && w==&d->form && field<2);
        int n=0, ok=value[neg]!=0;
        for (int i=neg; ok && value[i]; ++i)
            ok=value[i]>='0' && value[i]<='9' &&
               (n=n*10+value[i]-'0')<=DB_PIXEL_MAX272;
        if (field==STATE275)
        {
            if (!ok || n>(w->kind==LIST275?255:1))
            {
                status(w->kind==LIST275?"ItemIndex must be 0..255.":"Checked must be 0 or 1.");
                return 0;
            }
        }
        else if (!ok || (field>=2 && !n))
        {
            status("Use whole pixels up to 16384. Width and Height must be positive.");
            return 0;
        }
        /* A property edit must convert the entire legacy geometry with
           the same atomic Undo semantics as moving the component. */
        if (d->legacy && field < 4 && (selected>=0 || field>=2))
        {
            Rect originalBounds=w->bounds;
            int *axis275[]={&w->bounds.x,&w->bounds.y,&w->bounds.w,&w->bounds.h};
            *axis275[field]=n;
            int ok275=migrate274(d,selected,w,0);
            w->bounds=originalBounds;
            if (!ok275) return 0;
            return refresh273(selected);
        }
        int start=field==STATE275?w->stateAt:w->value[field];
        if (start)
        {
            at=start;
            end=at+(edit241.data[at]=='-');
            while (end<edit241.n && edit241.data[end]>='0' && edit241.data[end]<='9') ++end;
        }
        if (neg) literal[0]='-';
        digits(literal+neg,n);
    }
    if (!same)
    {
        if (end!=at)
            copy(block,sizeof block,literal);
        else
        {
            if (at && edit241.data[at-1]!=10 && edit241.data[at-1]!=13)
                copy(block,sizeof block,nl);
            append(block,sizeof block,"#ifdef WIN32");
            append(block,sizeof block,nl);
            append(block,sizeof block,"  ");
            append(block,sizeof block,w->path);
            append(block,sizeof block,".");
            append(block,sizeof block,key275(w,field));
            append(block,sizeof block," = ");
            append(block,sizeof block,literal);
            append(block,sizeof block,nl);
            append(block,sizeof block,"#endif");
            append(block,sizeof block,nl);
        }
    }
    else at=end=d->endClass;
    if (d->blank)
    {
        if (!seed_field275(d,block,stub)) return 0;
    }
    else if (*stub)
    {
        int gap=d->endClass-end, b=length(block), m=length(stub);
        if (gap<0) return 0;
        unsigned char *patch=do_alloc248(b+gap+m);
        if (!patch) { status("Not enough memory to add this procedure."); return 0; }
        bytes242(patch,(const unsigned char *)block,b);
        bytes242(patch+b,edit241.data+end,gap);
        bytes242(patch+b+gap,(const unsigned char *)stub,m);
        int ok=replace243(at,d->endClass,patch,b+gap+m);
        do_free248(patch);
        if (!ok) return 0;
    }
    else if (!replace243(at,end,(const unsigned char *)block,length(block))) return 0;
    if (!refresh273(selected)) return 0;
    status("Updated WFM. Ctrl+S saves, Ctrl+Z undoes.");
    if (jump)
    {
        int pos=method275(d,value);
        if (pos>=0)
        {
            if (*stub) pos=starts246[line243(pos)+1]+4;
            goto275(d,pos);
        }
    }
    return 1;
}
static int finish275(Form273 *d)
{
    if (d->field<0 || !d->changed) { d->field=-1; return 1; }
    return change275(d,d->field,d->input,0);
}
static void edit_field275(Form273 *d,int field,int dbl)
{
    if (d->field!=field)
    {
        d->field=field;
        d->revealField276=1;
        value292(d,field,d->input);
        d->caret=length(d->input);
        d->changed=0;
        d->all=1;
    }
    if (field==CLICK275 && dbl)
    {
        char handler[64];
        copy(handler,sizeof handler,d->input);
        if (!*handler)
        {
            copy(handler,sizeof handler-8,d->selected<0 ? "Form" : name273(current275(d)));
            append(handler,sizeof handler,"_onClick");
        }
        change275(d,field,handler,1);
        return;
    }
    if (dbl) d->all=1;
    status(field==CLICK275 ? "Enter a method name or double-click to open the procedure." :
           "Enter applies the value. Esc cancels. Tab moves to the next property.");
}
static int next_property292(Form273 *d,int field,int reverse);
static int field_key275(Form273 *d,unsigned c,unsigned sc)
{
    int n=length(d->input), field=d->field;
    /* The wheel can move the active input out of view. Reveal it on typing. */
    d->revealField276=1;
    if (c==27) { d->field=-1; status("Edit cancelled."); return 1; }
    if (c==13 || c==9 || c==19 || sc==0x3c || sc==0x3e || (cursorFlags&32 && sc==0x1f))
    {
        if (!finish275(d)) return 1;
        if (c==9 && field!=CLICK275)
        {
            int next=next_property292(d,field,(cursorFlags&8)!=0);
            if(next>=0) edit_field275(d,next,0);
        }
        return c==13 || c==9;
    }
    if (c==1) { d->all=1; d->caret=n; return 1; }
    if (sc==0x4b || sc==0x4d || sc==0x47 || sc==0x4f)
    {
        d->caret=sc==0x47 ? 0 : sc==0x4f ? n :
                 sc==0x4b ? (d->all ? 0 : max(0,d->caret-1)) :
                             (d->all ? n : min(n,d->caret+1));
        d->all=0;
        return 1;
    }
    if (c==8 || sc==0x53 || (c>=32 && c<256))
    {
        if (d->all) { d->input[0]=0; n=d->caret=0; d->all=0; d->changed=1; }
        if (c==8 || sc==0x53)
        {
            if (c==8 && !d->caret) return 1;
            if (c==8) --d->caret;
            if (d->caret<n)
                memmove(d->input+d->caret,d->input+d->caret+1,n-d->caret);
        }
        else if (n<63)
        {
            memmove(d->input+d->caret+1,d->input+d->caret,n-d->caret+1);
            d->input[d->caret++]=(char)c;
        }
        d->changed=1;
    }
    return 1;
}
