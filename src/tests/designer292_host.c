#define FIXTURE_ONLY243
#include "dbf242_host.c"

static void show_prop292(int field)
{
    Form273 *d=edit241.design;
    int rows[64], n=rows292(d,rows), i=0;
    while(i<n && rows[i]!=field) ++i;
    assert(i<n);
    *first276(1)=min(i,d->bar276[1].range);
    send(MDI_WHEEL,0,0);
}
static void show_palette292(int index)
{
    *first276(2)=min(index/2,edit241.design->bar276[2].range);
    send(MDI_WHEEL,0,0);
}
static void place292(int index,int kind)
{
    show_palette292(index);
    tap242(CHOOSE275,kind,0);
    Form273 *d=edit241.design;
    assert(d->adding && d->type==kind);
    int n=d->count,x=d->client.x+8,y=d->client.y+8;
    at242(MDI_DOWN,x,y);
    at242(MDI_MOVE,x+85,y+30);
    at242(MDI_UP,x+85,y+30);
    assert(d->count==n+1 && d->buttons[n].kind==kind);
}
int main(void)
{
    send(0,0,0);
    send(MDI_KEY,0,0x52);
    Form273 *d=edit241.design;
    assert(d && d->selected==-1);
    int fields[64];
    assert(rows292(d,fields)==51 && fields[0]==-1 && fields[1]==7);
    assert(sizeof standard292/sizeof *standard292==29 && sizeof database292/sizeof *database292==5);
    assert(d->bar276[1].range>40 && d->bar276[2].range>10);
    int prior=history246.count;
    tap242(CATEGORY292,0,0);
    assert(rows292(d,fields)==40 && fields[0]==-1 && fields[1]==-2);
    tap242(CATEGORY292,0,0);
    assert(rows292(d,fields)==51 && history246.count==prior);
    /* Open the real modal dialog; Cancel must not edit the source. */
    show_prop292(7);
    tap242(FIELD_DIALOG292,7,0);
    assert(dialog241==PROPERTY_EDIT292 && d->field==7);
    type242("123");
    tap242(DLG_CANCEL,0,0);
    assert(!dialog241 && !d->prop292[0][0] && history246.count==prior);
    show_prop292(7);
    tap242(FIELD_DIALOG292,7,0);
    type242("123");
    tap242(DLG_OK,0,0);
    assert(!dialog241 && !strcmp(d->prop292[0],"123"));
    assert(history246.count==prior+1 && strstr((char*)edit241.data,".background = 123"));
    show_prop292(10);
    tap242(FIELD_DIALOG292,10,0);
    type242("invalid");
    send(MDI_KEY,13,0);
    assert(dialog241==PROPERTY_EDIT292);
    send(MDI_KEY,1,0); type242(".T."); send(MDI_KEY,13,0);
    assert(!dialog241 && !strcmp(d->prop292[3],".T."));
    show_prop292(40);
    tap242(FIELD_DIALOG292,40,0);
    type242("\"Arial\""); send(MDI_KEY,13,0);
    assert(!dialog241 && !strcmp(d->prop292[33],"\"Arial\""));
    send(MDI_KEY,26,0);
    assert(!d->prop292[33][0]);
    send(MDI_KEY,25,0);
    assert(!strcmp(d->prop292[33],"\"Arial\""));
    /* Every palette component is reachable through the real scroll layout. */
    for(int i=0;i<29;i++) {
        show_palette292(i);
        find242(CHOOSE275,standard292[i]);
        place292(i,standard292[i]);
        send(MDI_KEY,26,0); assert(d->count==0);
    }
    place292(0,RECTANGLE292);
    place292(4,COMBOBOX292);
    place292(28,TREEVIEW292);
    tap242(PALETTE275,1,0);
    for(int i=0;i<5;i++) {
        show_palette292(i);
        find242(CHOOSE275,database292[i]);
        place292(i,database292[i]);
        send(MDI_KEY,26,0); assert(d->count==3);
    }
    place292(3,DATABASE292);
    assert(d->count==4);
    tap242(TREE275,-1,0);
    assert(d->selected==-1);
    assert(strstr((char*)edit241.data,"NEW RECTANGLE") && strstr((char*)edit241.data,"NEW COMBOBOX") && strstr((char*)edit241.data,"NEW TREEVIEW") && strstr((char*)edit241.data,"NEW DATABASE"));
    send(MDI_KEY,0,0x3e); assert(!edit241.design);
    send(MDI_KEY,0,0x3e); d=edit241.design;
    assert(d && d->count==4 && !strcmp(d->prop292[0],"123") && !strcmp(d->prop292[3],".T.") && !strcmp(d->prop292[33],"\"Arial\""));
    FILE *f=fopen("DESIGN292.WFM","wb");
    assert(f && fwrite(edit241.data,1,edit241.n,f)==(unsigned)edit241.n && !fclose(f));
    puts("Project 292: 34 palette entries, 43 properties, modal edit/cancel/validation/undo/reopen OK");
    return 0;
}
