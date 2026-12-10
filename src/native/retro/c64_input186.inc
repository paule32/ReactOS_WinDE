/* INPUT suspends program execution, GET consumes a nonblocking keyboard FIFO. */
static BTarget input_targets[8];
static int input_count,input_index,input_len;
static char input_text[256];
static void binput_start(void)
{
    if(!basic_running) { basic_error=1; return; }
    bspace();
    if(*bp=='"')
    {
        BString prompt; bstring(&prompt,0); brequire(';');
        if(basic_error) return;
        for(unsigned i=0;i<prompt.len;i++) c64_putc(prompt.data[i]);
    }
    input_count=0; input_index=0; input_len=0;
    do {
        if(input_count==8) { basic_error=6; return; }
        input_targets[input_count++]=btarget();
    } while(!basic_error && bchar(','));
    bspace(); if(*bp && *bp!=':') basic_error=1;
    if(basic_error) return;
    bposition(bresume()); basic_wait=1; c64_cursor_on=1; c64_text("? ");
}
static void binput_key(unsigned scan,unsigned ascii)
{
    if(ascii==8 || scan==14)
    {
        if(input_len) { input_len--; c64_left(); c64_putc(' '); c64_left(); }
        return;
    }
    if(ascii==13 || scan==28)
    {
        input_text[input_len]=0; c64_newline();
        const char *p=input_text; basic_error=0;
        while(input_index<input_count)
        {
            BTarget t=input_targets[input_index];
            while(*p==' ') p++;
            if(t.kind==2)
            {
                BString value={0,{0}}; int quoted=*p=='"'; if(quoted) p++;
                while(*p && (quoted?*p!='"':*p!=',')) bstr_add(&value,(u8)*p++);
                if(quoted && *p=='"') p++;
                if(!quoted) while(value.len && value.data[value.len-1]==' ') value.data[--value.len]=0;
                bassign_string(t,&value);
            }
            else
            {
                bp=p; int neg=bchar('-'); if(!neg) (void)bchar('+');
                double value=bnumber(); if(neg) value=-value; bspace(); p=bp;
                if(*p && *p!=',') basic_error=1;
                if(!basic_error) bassign_num(t,value);
            }
            if(basic_error) { basic_error=0; c64_text("?REDO FROM START"); c64_newline(); input_index=0; break; }
            input_index++;
            while(*p==' ') p++;
            if(*p!=',') break;
            p++;
        }
        input_len=0;
        if(input_index==input_count) { basic_wait=0; c64_cursor_on=0; }
        else c64_text("?? ");
        return;
    }
    if(ascii>=32 && ascii<=126 && input_len<80)
    {
        if(ascii>='a'&&ascii<='z') ascii-=32;
        input_text[input_len++]=(char)ascii; c64_putc(ascii);
    }
}
static void bget(void)
{
    if(!basic_running) { basic_error=1; return; }
    do {
        BTarget t=btarget(); if(basic_error) return;
        unsigned c=0;
        if(basic_key_count) { c=basic_keys[0]; for(int i=1;i<basic_key_count;i++) basic_keys[i-1]=basic_keys[i]; basic_key_count--; }
        if(t.kind==2) { BString v={0,{0}}; if(c) bstr_add(&v,c); bassign_string(t,&v); }
        else if(c && (c<'0'||c>'9')) basic_error=1;
        else bassign_num(t,c?c-'0':0);
    } while(!basic_error && bchar(','));
}
