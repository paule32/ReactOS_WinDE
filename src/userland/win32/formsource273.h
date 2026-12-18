/* The WFM buffer is authoritative. Never run constructors or event handlers
   while designing. The editor lexer has already marked comments and inactive
   preprocessor lines. Store offsets, never pointers into a movable buffer. */
#include "../dbasec/formprops292.h"
enum { MAX_BUTTONS273 = DB_FORM_COMPONENTS293, FIELD273 = 64 };
static const char *const names275[] = {"PushButton","CheckBox","RadioButton","ListBox","Grid",
                                       "Session","DataSource","Table","Query",
                                       "Rectangle", "Browse", "ComboBox", "DateTimePicker", "Entryfield", "Image", "TextLabel", "Line", "ListView", "Editor", "NoteBook", "PaintBox", "Container", "Progress", "ReportViewer", "RichEdit", "VScrollBar", "HScrollBar", "Shape", "Text", "Slider", "SpinBox", "TabBox", "TreeView", "Database"};
typedef struct
{
    Rect bounds;
    char path[FIELD273], text[64];
    int value[4], declaration, assigned, kind;
    char handler[64];
    int binding, textStart, textEnd, state, stateAt;
} Widget273;
struct Form273
{
    Widget273 form, *buttons;
    int capacity293;
    int count, insert, selected, adding, scroll[2];
    int legacy, blank, line;
    const char *error;
    Rect client, viewport, panes[3], workspace;
    int type, endClass, classStart, collapsed, overflow[2];
    Bar242 bar276[3];
    int rows276[3], revealField276;
    int field, caret, all, changed;
    char prop292[PROP_COUNT292][64];
    int propStart292[PROP_COUNT292], propEnd292[PROP_COUNT292];
    char input[64];
};
static void free_form293(Form273 *d)
{
    if (d) { free261(d->buttons); free261(d); }
}
typedef struct
{
    int a, b;
} Token273;
static int same273(const char *a, const char *b)
{
    while (*a && pp_upper218(*a) == pp_upper218(*b))
        a++, b++;
    return !*a && !*b;
}
static int token273(Token273 t, const char *s)
{
    for (int i = t.a; i < t.b; i++)
        if (!*s || pp_upper218(edit241.data[i]) != pp_upper218(*s++))
            return 0;
    return !*s;
}
static int type275(Token273 t)
{
    if (token273(t,"TBUTTON")) return PUSH275;
    if (token273(t,"GRID")) return GRID275;
    for (int k = 0; k < TYPES275; k++)
        if (token273(t,classes275[k])) return k;
    return -1;
}
static int read273(Token273 t, char *outText, int cap)
{
    const unsigned char *v = edit241.data;
    int a = t.a, b = t.b, n = 0;
    int quote = a < b && (v[a] == 34 || v[a] == 39) ? v[a++] : 0;
    if (quote && (b <= a || v[--b] != quote))
        return 0;
    while (a < b && n + 1 < cap)
    {
        if (quote && v[a] == quote && a + 1 < b && v[a + 1] == quote)
            a++;
        outText[n++] = v[a++];
    }
    outText[n] = 0;
    return quote || a == b;
}
/* Split on semicolons only outside strings. Long unrecognised statements
   cannot accidentally be treated as a literal assignment. */
static int statement273(int *pos, int end, Token273 *t)
{
    const unsigned char *v = edit241.data;
    int n = 0, i = *pos;
    while (i < end)
    {
        int a = i, c = v[i++];
        if (attrs246[a] == CODE_COMMENT243 || attrs246[a] == CODE_INACTIVE265 ||
            c == ' ' || c == 9)
            continue;
        if (c == ';')
            break;
        if (c == 39 || c == 34)
        {
            while (i < end)
                if (v[i++] == c)
                {
                    if (i == end || v[i] != c)
                        break;
                    ++i;
                }
        }
        else if (is_word243(c))
            while (i < end && (is_word243(v[i]) || v[i] == '.'))
                i++;
        if (n < 12)
            t[n++] = (Token273){a, i};
    }
    *pos = i;
    return n;
}
static Widget273 *widget273(Form273 *d, const char *path)
{
    if (same273(path, d->form.path))
        return &d->form;
    for (int i = 0; i < d->count; i++)
        if (same273(path, d->buttons[i].path))
            return d->buttons + i;
    return 0;
}
static const char *const fields273[] = {"Left", "Top", "Width", "Height"};
static int property273(Form273 *d, Widget273 *context, Token273 *t, int n, int gui)
{
    char path[FIELD273 + 12];
    if (!read273(t[0], path, sizeof path))
        return 0;
    char *key = path;
    for (char *p = path; *p; p++)
        if (*p == '.')
            key = p + 1;
    if (key != path)
    {
        key[-1] = 0;
        context = widget273(d, path);
    }
    if (!context)
        return 1;
    if (context == &d->form)
        for (int j=0;j<PROP_COUNT292;j++) if (same273(key,prop_keys292[j]))
        {
            int a=t[2].a,b=t[n-1].b;
            /* Preserve a single literal/expression verbatim; source is authoritative. */
            int len=b-a;
            if (len>=64) len=63;
            for(int i=0;i<len;i++) d->prop292[j][i]=edit241.data[a+i];
            d->prop292[j][len]=0;
            d->propStart292[j]=gui?a:0;
            d->propEnd292[j]=b;
            return 1;
        }
    if (same273(key, "Text") && n == 3 &&
        (edit241.data[t[2].a] == 34 || edit241.data[t[2].a] == 39))
    {
        context->textStart = gui ? t[2].a : 0;
        context->textEnd = t[2].b;
        return read273(t[2], context->text, sizeof context->text);
    }
    if (((context->kind==CHECK275 || context->kind==RADIO275) && same273(key,"Checked")) ||
        (context->kind==LIST275 && same273(key,"ItemIndex")))
    {
        if (n!=3) return 0;
        int state=0;
        for (int i=t[2].a;i<t[2].b;i++)
        {
            int digit=edit241.data[i]-'0';
            if (digit<0 || digit>9 || (state=state*10+digit)>255) return 0;
        }
        if (context->kind!=LIST275 && state>1) return 0;
        context->state=state;
        context->stateAt=gui?t[2].a:0;
        return 1;
    }
    if (same273(key,"OnClick"))
    {
        if (n == 3 && token273(t[2],"0"))
        {
            context->handler[0] = 0;
            context->binding = 0;
            return 1;
        }
        if (n != 6 || !token273(t[2],"CLASS") || !token273(t[3],":") ||
            !token273(t[4],":")) return 0;
        context->binding = gui ? t[5].a : 0;
        return read273(t[5],context->handler,sizeof context->handler);
    }
    for (int j = 0; j < 4; j++)
    {
        if (!same273(key, fields273[j]))
            continue;
        int neg = n == 4 && context == &d->form && j < 2 && token273(t[2],"-");
        if (n != 3 + neg)
            return 0;
        int value = 0;
        for (int k = t[2+neg].a; k < t[2+neg].b; k++)
        {
            int c = edit241.data[k] - '0';
            if (c < 0 || c > 9 || (value = value * 10 + c) > DB_PIXEL_MAX272)
                return 0;
        }
        if (j >= 2 && !value)
            return 0;
        int *dest[] = {&context->bounds.x, &context->bounds.y,
                       &context->bounds.w, &context->bounds.h};
        *dest[j] = neg ? -value : value;
        context->assigned |= 1 << j;
        /* Only replace literal spans private to WIN32. For shared code
           append a WIN32 override so DOS32 keeps its cell dimensions. */
        context->value[j] = gui ? t[2].a : 0;
    }
    return 1;
}
/* Before Project 272, GUI forms were measured in character cells. Only
   infer this for a short shared form with no usable pixel client. A normal
   pixel form, including Height = 100, is never scaled. */
static void preview_cells274(Form273 *d)
{
    Rect *f = &d->form.bounds;
    d->legacy = 1;
    f->w = (d->form.assigned & 4) ? max(350, min(f->w, 92) * 7 + 18) : 350;
    f->h = max(174, min(f->h, 26) * 16 + 66);
    for (int i = 0; i < d->count; i++)
    {
        Widget273 *button = d->buttons + i;
        Rect *r = &button->bounds;
        if (!button->value[0]) r->x = min(r->x, 92) * 7;
        if (!button->value[1]) r->y = min(r->y, 26) * 16;
        if (!button->value[2] && (button->assigned & 4)) r->w = limit(r->w, 5, 92) * 7 + 10;
        if (!button->value[3] && (button->assigned & 8)) r->h = min(r->h, 26) * 16 + 8;
    }
}
/* As in the interpreter, unqualified members inside WITH belong to
   the current object. Resolve their full names for subsequent edits. */
static int member274(char *path, Token273 t, Widget273 *context)
{
    char member[FIELD273];
    if (!read273(t, member, FIELD273))
        return 0;
    for (int i = 0; member[i]; i++)
        if (member[i] == '.')
            context = 0;
    if (!context || same273(member, "THIS"))
        copy(path, FIELD273, member);
    else
    {
        if (length(context->path) + length(member) + 2 > FIELD273)
            return 0;
        copy(path, FIELD273, context->path);
        append(path, FIELD273, ".");
        append(path, FIELD273, member);
    }
    return 1;
}
static int parse_form273(Form273 *d)
{
    int kind = 0, done = 0, gui = 0, level = 0, insideClass = 0;
    Widget273 *context = 0, *parents[8];
    int depth = 0;
    d->legacy = d->blank = 0;
    d->classStart = -1;
    d->endClass = edit241.n;
    d->line = 0;
    d->error = "Unsupported FORM statement.";
    d->count = 0;
    /* Each constructor needs an assignment. Reserve an upper bound before
       parsing so WITH contexts remain stable even for semicolon statements. */
    int need293=0;
    for(int i=0;i<edit241.n && need293<MAX_BUTTONS273;i++)
        if(edit241.data[i]=='=') need293++;
    if(need293>d->capacity293) {
        Widget273 *next=resize261(d->buttons,(unsigned)need293*sizeof *next);
        if(!next){d->error="Not enough memory for form components.";return 0;}
        d->buttons=next; d->capacity293=need293;
    }
    for(int j=0;j<PROP_COUNT292;j++) { d->prop292[j][0]=0; d->propStart292[j]=d->propEnd292[j]=0; }
    d->insert = -1;
    d->form = (Widget273){.bounds = {50, 50, 354, 226}, .text = "FORM"};
    int first = 0;
    while (first < edit241.n && (edit241.data[first] == ' ' || edit241.data[first] == 9 ||
           edit241.data[first] == 10 || edit241.data[first] == 13))
        first++;
    if (first == edit241.n)
    {
        d->blank = 1;
        d->insert = edit241.n;
        copy(d->form.path, FIELD273, "THIS");
        short241(d->form.text, edit241.path);
        return 1;
    }
    for (int ln = 0; ln < code243.lineCount; ++ln)
    {
        d->line = ln;
        int start = starts246[ln], end = end243(ln), pos = start;
        if (!ln && end >= 3 && edit241.data[0] == 0xef && edit241.data[1] == 0xbb &&
            edit241.data[2] == 0xbf)
            pos += 3;
        while (pos < end && (edit241.data[pos] == ' ' || edit241.data[pos] == 9))
            ++pos;
        Token273 t[12];
        if (pos < end && edit241.data[pos] == '#' && attrs246[pos] != CODE_COMMENT243)
        {
            /* Track simple target guards, including inactive #else/#endif.
               The editor has already chosen the active branch for parsing. */
            int p = pos + 1, a[2], b[2];
            for (int k = 0; k < 2; k++)
            {
                while (p < end && (edit241.data[p] == ' ' || edit241.data[p] == 9))
                    ++p;
                a[k] = p;
                while (p < end && is_word243(edit241.data[p]))
                    ++p;
                b[k] = p;
            }
            Token273 op = {a[0], b[0]}, arg = {a[1], b[1]};
            if (token273(op, "IFDEF") || token273(op, "IFNDEF") || token273(op, "IF"))
            {
                level++;
                if (!gui && ((token273(op, "IFDEF") && token273(arg, "WIN32")) ||
                             (token273(op, "IFNDEF") && token273(arg, "DOS32"))))
                    gui = level;
            }
            else if (token273(op, "ELSE") || token273(op, "ENDIF"))
            {
                if (level == gui)
                    gui = 0;
                if (token273(op, "ENDIF"))
                    level--;
            }
            if (level < 0)
                return 0;
            continue;
        }
        while (pos < end)
        {
            int n = statement273(&pos, end, t);
            if (!n)
                continue;
            int k = token273(t[0], "PRIVATE") || token273(t[0], "PUBLIC") ||
                    token273(t[0], "PROTECTED") ? 1 : 0;
            if (k >= n)
                continue;
            if (token273(t[k], "CLASS"))
            {
                insideClass = 1;
                if (k + 3 < n && token273(t[k+2], "OF") && token273(t[k+3], "FORM"))
                {
                    if (kind || !read273(t[k+1], d->form.text, sizeof d->form.text))
                        return 0;
                    kind = 1;
                    d->classStart = ln;
                    copy(d->form.path, FIELD273, "THIS");
                }
                continue;
            }
            int closing = token273(t[k], "ENDCLASS");
            if (closing)
            {
                if (kind == 1 && d->endClass == edit241.n)
                {
                    d->endClass = start;
                    for (int i = start; i < t[0].a; ++i)
                        if (edit241.data[i] > ' ') d->endClass = t[0].a;
                }
                insideClass = 0;
            }
            if (done)
                continue;
            int create = n >= 5 && token273(t[1], "=") && token273(t[2], "NEW") &&
                         token273(t[4], "(");
            if (!insideClass && create && token273(t[3], "FORM"))
            {
                if (kind || !read273(t[0], d->form.path, FIELD273))
                    return 0;
                kind = 2;
                continue;
            }
            if (!kind)
                continue;
            int stop = kind == 1 && (closing || token273(t[k], "PROCEDURE") ||
                                               token273(t[k], "FUNCTION"));
            if (kind == 2)
            {
                char method[FIELD273 + 12];
                copy(method, sizeof method, d->form.path);
                append(method, sizeof method, ".ReadModal");
                stop = token273(t[0], method);
                copy(method, sizeof method, d->form.path);
                append(method, sizeof method, ".Open");
                stop |= token273(t[0], method);
            }
            if (stop)
            {
                if (context)
                    return 0;
                d->insert = start;
                for (int i = start; i < t[0].a; i++)
                    if (edit241.data[i] > ' ')
                        d->insert = t[0].a;
                done = 1;
                continue;
            }
            if (token273(t[0], "WITH"))
            {
                char path[FIELD273];
                if (depth == 8 || n != 4 || !token273(t[1], "(") || !token273(t[3], ")") ||
                    !member274(path, t[2], context))
                    return 0;
                parents[depth++] = context;
                context = widget273(d, path);
                if (!context)
                {
                    d->error = "Unknown WITH target. Use the FORM or a declared PUSHBUTTON.";
                    return 0;
                }
            }
            else if (token273(t[0], "ENDWITH"))
            {
                if (!depth)
                    return 0;
                context = parents[--depth];
            }
            else if (create && type275(t[3]) >= 0)
            {
                if (d->count == MAX_BUTTONS273 || (n != 7 && n != 9) ||
                    !token273(t[5], d->form.path) || !token273(t[n-1], ")"))
                {
                    d->error = "Use up to 8192 components with a FORM owner.";
                    return 0;
                }
                Widget273 *w = d->buttons + d->count;
                *w = (Widget273){.bounds = {0, 0, 66, 24}, .text = "Button", .declaration = start};
                w->kind = type275(t[3]);
                if (!member274(w->path, t[0], context) || widget273(d, w->path))
                    return 0;
                if (n == 9 && token273(t[6], ",") &&
                    (edit241.data[t[7].a] == 34 || edit241.data[t[7].a] == 39))
                {
                    w->textStart = gui ? t[7].a : 0;
                    w->textEnd = t[7].b;
                    read273(t[7], w->text, sizeof w->text);
                }
                else if (nonvisual292(w->kind))
                    copy(w->text,sizeof w->text,w->path);
                d->count++;
            }
            else if (token273(t[0], "IF") || token273(t[0], "WHILE") ||
                     token273(t[0], "FOR") || token273(t[0], "TRY"))
                return 0;
            else if (n >= 3 && token273(t[1], "=") && !property273(d, context, t, n, gui))
            {
                d->error = "Use literal numbers for geometry and OnClick = class::method.";
                return 0;
            }
        }
    }
    /* Keep future additions outside the guard around a generated method. */
    if (done && kind==1 && d->insert>0)
    {
        int ln=line243(d->insert);
        if (ln>0)
        {
            Token273 guard={starts246[ln-1],end243(ln-1)};
            if (token273(guard,"#ifdef WIN32")) d->insert=guard.a;
        }
    }
    if (!done || level)
    {
        d->error = level ? "Unclosed preprocessor block." :
                   !kind ? "Expected CLASS ... OF FORM or f = NEW FORM()." :
                   kind == 1 ? "Expected ENDCLASS." : "Expected ReadModal() or Open().";
        return 0;
    }
    if (d->form.bounds.h <= 27 && !d->form.value[3] && !d->form.value[2] &&
        (!(d->form.assigned & 4) || d->form.bounds.w <= 132))
        preview_cells274(d);
    return 1;
}
static const char *name273(const Widget273 *w)
{
    const char *name = w->path;
    for (const char *p = name; *p; ++p)
        if (*p == '.')
            name = p + 1;
    return name;
}
static int referenced273(const char *name, int skip, int end)
{
    for (int i = 0; i < edit241.n;)
    {
        if (i == skip)
        {
            i = end;
            continue;
        }
        if (!is_word243(edit241.data[i]))
        {
            ++i;
            continue;
        }
        int start = i;
        while (i < edit241.n && is_word243(edit241.data[i]))
            i++;
        if (token273((Token273){start, i}, name))
            return 1;
    }
    return 0;
}
static void new_button273(Form273 *d, Widget273 *w)
{
    *w = (Widget273){.kind=d->type};
    for (int i = d->count>128 ? d->count+1 : 1;; i++)
    {
        copy(w->text, sizeof w->text, names275[w->kind]);
        digits(w->text + length(w->text), i);
        if (!referenced273(w->text, -1, -1))
            break;
    }
    if (same273(d->form.path, "THIS"))
        copy(w->path, FIELD273, "THIS.");
    append(w->path, FIELD273, w->text);
}
static void dimensions273(Rect b, int *v)
{
    v[0] = b.x;
    v[1] = b.y;
    v[2] = b.w;
    v[3] = b.h;
}
static const char *newline273(void)
{
    if (code243.crlf)
        return "\r\n";
    if (code243.lineCount > 1 && edit241.data[starts246[1] - 1] == 13)
        return "\r";
    return "\n";
}
enum { BLOCK273 = 640 };
static int block273(char *s, Form273 *d, const Widget273 *w, int create)
{
    const char *nl = newline273();
    copy(s, BLOCK273, "#ifdef WIN32");
    append(s, BLOCK273, nl);
    if (create)
    {
        append(s, BLOCK273, "  ");
        append(s, BLOCK273, w->path);
        append(s, BLOCK273, " = NEW ");
        append(s, BLOCK273, classes275[w->kind]);
        append(s, BLOCK273, "(");
        append(s, BLOCK273, d->form.path);
        if (!nonvisual292(w->kind))
        {
            append(s, BLOCK273, ", \"");
            for (const char *p=w->text; *p; ++p)
            {
                char c[] = {*p,0};
                append(s, BLOCK273, c);
                if (*p == '"') append(s, BLOCK273, c);
            }
            append(s, BLOCK273, "\"");
        }
        append(s, BLOCK273, ")");
        append(s, BLOCK273, nl);
    }
    append(s, BLOCK273, "  WITH (");
    append(s, BLOCK273, w->path);
    append(s, BLOCK273, ")");
    append(s, BLOCK273, nl);
    int v[4];
    dimensions273(w->bounds, v);
    for (int i = w == &d->form ? 2 : 0; i < 4; i++)
    {
        append(s, BLOCK273, "    ");
        append(s, BLOCK273, fields273[i]);
        append(s, BLOCK273, " = ");
        digits(s + length(s), v[i]);
        append(s, BLOCK273, nl);
    }
    if (create && nonvisual292(w->kind))
    {
        append(s, BLOCK273, "    Text = '");
        append(s, BLOCK273, name273(w));
        append(s, BLOCK273, "'");
        append(s, BLOCK273, nl);
    }
    append(s, BLOCK273, "  ENDWITH");
    append(s, BLOCK273, nl);
    append(s, BLOCK273, "#endif");
    append(s, BLOCK273, nl);
    return length(s);
}
static void leave273(void)
{
    if (edit241.dock.source.w)
    {
        Rect *frame = &children[DOC246+slot246].normal;
        edit241.dock.designer = *frame;
        *frame = edit241.dock.source;
        axis[0].pos = max(0,frame->x+min(frame->w,view.w)-view.w);
        axis[1].pos = max(0,frame->y+min(frame->h,view.h)-view.h);
        edit241.dock.source = (Rect){0};
    }
    free_form293(edit241.design);
    edit241.design = 0;
    code243.show = 1;
}
static int refresh273(int selection)
{
    Form273 *d = edit241.design;
    if (!parse_form273(d))
    {
        char line[12];
        digits(line, d->line + 1);
        status("Designer, line ");
        append(message, sizeof message, line);
        append(message, sizeof message, ": ");
        append(message, sizeof message, d->error);
        edit241.pos = code243.anchor = starts246[d->line];
        leave273();
        return 0;
    }
    d->field = -1;
    d->adding = 0;
    d->selected = selection >= 0 && selection < d->count ? selection : -1;
    if (d->selected>=0 && (selection<edit241.dock.treeTop || selection>=edit241.dock.treeTop+d->rows276[0]))
        edit241.dock.treeTop=max(0,selection-max(1,d->rows276[0])+1);
    return 1;
}
static void toggle273(void)
{
    if (edit241.cat != 0)
        return;
    if (edit241.design)
    {
        int sel = edit241.design->selected;
        copy(edit241.dock.selected,64,sel < 0 ? "" : edit241.design->buttons[sel].path);
        leave273();
        status("WFM source. F4 returns to the Form Designer.");
        return;
    }
    edit241.design = do_alloc248(sizeof(Form273));
    if (!edit241.design)
    {
        status("Not enough memory to open the Form Designer.");
        return;
    }
    *edit241.design = (Form273){0};
    if (refresh273(-1))
    {
        Form273 *d = edit241.design;
        for (int i=0; i<d->count; i++)
            if (same273(edit241.dock.selected,d->buttons[i].path))
                d->selected = i;
        /* The inspector needs more space than the text editor. Keep the
           two normal window positions independent, even when maximized. */
        Rect *r = &children[DOC246+slot246].normal;
        edit241.dock.source = *r;
        if (edit241.dock.designer.w)
            *r = edit241.dock.designer;
        else
        {
            r->w = max(r->w,min(762,view.w-8));
            r->h = max(r->h,min(488,view.h-8));
            r->x = min(r->x,max(0,view.w-r->w));
            r->y = min(r->y,max(0,view.h-r->h));
        }
        axis[0].pos=max(0,r->x+min(r->w,view.w)-view.w);
        axis[1].pos=max(0,r->y+min(r->h,view.h)-view.h);
        status(edit241.design->legacy ? "Cell layout preview. First edit adds WIN32 pixel sizes. Ctrl+Z undoes it." :
               edit241.design->blank ? "Empty WFM. Place a PUSHBUTTON to create the form. F4 Source" :
               "Choose a component in Objects Palette, then draw it on the form. F4 Source   F2 Run");
    }
}
/* Build a template only on the first actual insertion into an empty WFM.
   The same seed backs File > New > Form. No write or dirty flag on open. */
static int first_button274(Form273 *d, const Widget273 *button);
static int migrate274(Form273 *d, int selection, const Widget273 *button, int create)
{
    int at = d->insert;
    char *blocks = do_alloc248((1 + d->count + create) * BLOCK273 + 2);
    if (!blocks)
    {
        status("Not enough memory. Cell layout unchanged.");
        return 0;
    }
    int prefix = at && edit241.data[at-1] != 10 && edit241.data[at-1] != 13;
    copy(blocks, 3, prefix ? newline273() : "");
    int len = length(blocks);
    len += block273(blocks + len, d, &d->form, 0);
    for (int i = 0; i < d->count; i++)
        len += block273(blocks + len, d, i == selection ? button : d->buttons + i, 0);
    if (create)
        len += block273(blocks + len, d, button, 1);
    int ok = replace243(at, at, (const unsigned char *)blocks, len);
    do_free248(blocks);
    return ok;
}
/* Make a whole gesture one editor operation, even when four literals
   change. Copy the gaps verbatim, including comments and event bindings. */
static void commit273(Form273 *d, Rect bounds, int create)
{
    Widget273 w;
    int selection = create ? d->count : d->selected;
    if (create)
        new_button273(d, &w);
    else
        w = d->buttons[selection];
    int old[4], values[4], order[4], n = 0, insert = create;
    dimensions273(w.bounds, old);
    dimensions273(bounds, values);
    for (int j = 0; j < 4; j++)
    {
        if (old[j] == values[j])
            continue;
        if (!w.value[j])
            insert = 1;
        int pos = n++;
        while (pos && w.value[order[pos - 1]] > w.value[j])
        {
            order[pos] = order[pos - 1];
            pos--;
        }
        order[pos] = j;
    }
    if (!n)
        return;
    w.bounds = bounds;
    if (d->blank)
    {
        if (!first_button274(d, &w))
            return;
    }
    else if (d->legacy)
    {
        if (!migrate274(d, selection, &w, create))
            return;
    }
    else if (insert)
    {
        char block[BLOCK273+2];
        int at = d->insert, prefix = at && edit241.data[at-1] != 10 && edit241.data[at-1] != 13;
        copy(block, sizeof block, prefix ? newline273() : "");
        int len = length(block);
        len += block273(block + len, d, &w, create);
        if (!replace243(at, at, (const unsigned char *)block, len))
            return;
    }
    else
    {
        int start = w.value[order[0]], stop = w.value[order[n-1]];
        while (edit241.data[stop] >= '0' && edit241.data[stop] <= '9')
            stop++;
        unsigned char *patch = do_alloc248(stop - start + 32);
        if (!patch)
        {
            status("Not enough memory. Geometry unchanged.");
            return;
        }
        int len = 0, p = start;
        for (int i = 0; i < n; i++)
        {
            int index = order[i];
            while (p < w.value[index])
                patch[len++] = edit241.data[p++];
            char tmp[12];
            digits(tmp, values[index]);
            bytes242(patch + len, (const unsigned char *)tmp, length(tmp));
            len += length(tmp);
            while (edit241.data[p] >= '0' && edit241.data[p] <= '9')
                ++p;
        }
        int changed = replace243(start, stop, patch, len);
        do_free248(patch);
        if (!changed)
            return;
    }
    if (refresh273(selection) && d->selected >= 0 && history246.cursor)
        status("Form layout updated. Ctrl+S saves the WFM. Ctrl+Z undoes the last gesture.");
}
/* Delete only an intact, independent designer block. A hand-written
   declaration or external reference needs an explicit source edit. */
static void delete273(Form273 *d)
{
    if (d->selected < 0)
        return;
    Widget273 *w = d->buttons + d->selected;
    char block[BLOCK273];
    int n = block273(block, d, w, 1);
    int at = w->declaration - length("#ifdef WIN32") - length(newline273());
    int matches = at >= 0 && at + n <= edit241.n;
    for (int i = 0; matches && i < n; i++)
        matches = edit241.data[at+i] == (unsigned char)block[i];
    if (!matches || referenced273(name273(w), at, at+n))
    {
        status("Custom code or references found. Use F4 to remove this button in source.");
        return;
    }
    if (replace243(at, at+n, 0, 0))
        refresh273(-1);
}
