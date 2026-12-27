#define FIXTURE_ONLY243
#include "dbf242_host.c"

/* Project 292 adds scrollable categories and more palette entries. Locate
   the former test targets through the new viewport before exercising them. */
static void tap_visible292(int action,int arg,int cancel)
{
    Form273 *d=edit241.design;
    if(d && action==FIELD275_EDIT && !edit241.dock.tab) {
        int rows[64], n=rows292(d,rows), i=0;
        while(i<n && rows[i]!=arg) i++;
        assert(i<n);
        *first276(1)=min(i,d->bar276[1].range);
        send(MDI_WHEEL,0,0);
    }
    if(d && action==CHOOSE275) {
        int page=edit241.dock.page;
        const int *items=page?database292:standard292;
        int n=page?5:29, i=0;
        while(i<n && items[i]!=arg) i++;
        assert(i<n);
        *first276(2)=min(i/2,d->bar276[2].range);
        send(MDI_WHEEL,0,0);
    }
    tap242(action,arg,cancel);
}
#define tap242 tap_visible292
static void field275(int key,const char *s)
{
    tap242(FIELD275_EDIT,key,0);
    assert(edit241.design->field==key);
    type242(s);
    send(MDI_KEY,13,0);
    assert(edit241.design && edit241.design->field<0);
}
static void open_handler275(void)
{
    tap242(FIELD275_EDIT,CLICK275,0);
    tap242(FIELD275_EDIT,CLICK275,0);
    assert(!edit241.design);
}
static void place275(int k,int u,int v,int w,int h)
{
    tap242(CHOOSE275,k,0);
    Form273 *d=edit241.design;
    assert(d->adding && d->type==k);
    int x=u+d->client.x,y=v+d->client.y,n=d->count;
    at242(MDI_DOWN,x,y);
    at242(MDI_MOVE,x+w,y+h);
    at242(MDI_UP,x+w,y+h);
    assert(edit241.design==d && d->count==n+1 && d->buttons[n].kind==k);
}
static void drag275(int i,int to,int cancel)
{
    Rect t=find242(DOCK275,i).area;
    at242(MDI_DOWN,t.x+20,t.y+8);
    assert(motion243==DRAG_DOCK275);
    at242(MDI_MOVE,to,t.y+9);
    if (cancel) send(MDI_KEY,27,0);
    else at242(MDI_UP,to,t.y+9);
    assert(!motion243);
}
static void dump275(const char *file275)
{
    FILE *f=fopen(file275,"wb");
    assert(f && fwrite(edit241.data,1,edit241.n,f)==(unsigned)edit241.n && !fclose(f));
}
int main(void)
{
    send(0,0,0);
    send(MDI_KEY,0,0x52);
    Form273 *d=edit241.design;
    assert(d && d->panes[0].x<d->viewport.x && d->panes[2].y>d->panes[1].y);
    int left=d->workspace.x,right=left+d->workspace.w-4;
    drag275(2,right,1);
    assert(!edit241.dock.side[2]);
    drag275(2,right,0);
    assert(edit241.dock.side[2]==1 && d->panes[2].x>d->viewport.x);
    drag275(2,left+250,0);
    assert(edit241.dock.side[2]==2);
    drag275(2,left+5,0);
    assert(!edit241.dock.side[2]);
    tap242(ROLL275,1,0);
    assert(d->panes[1].h==HEAD275);
    tap242(ROLL275,1,0);
    field275(2,"84");
    field275(3,"72");
    field275(1,"31");
    assert(d->form.bounds.w==84 && d->form.bounds.h==72 && d->form.bounds.y==31);
    tap242(FIELD275_EDIT,2,0);
    type242("0");
    send(MDI_KEY,13,0);
    assert(d->field==2 && d->form.bounds.w==84);
    send(MDI_KEY,27,0);
    field275(2,"354");
    field275(3,"226");
    field275(TEXT275,"Demo");
    place275(PUSH275,12,12,106,26);
    field275(0,"18");
    field275(TEXT275,"Say \"hi\"");
    assert(d->buttons[0].bounds.x==18 && !strcmp(d->buttons[0].text,"Say \"hi\""));
    tap242(TREE275,-1,0);
    assert(d->selected==-1);
    tap242(TREE275,0,0);
    tap242(INSPECT275,1,0);
    int history=history246.count;
    open_handler275();
    assert(history246.count==history+1 && strstr((char*)edit241.data,"PROCEDURE PushButton1_onClick"));
    send(MDI_KEY,26,0);
    assert(!strstr((char*)edit241.data,"PushButton1_onClick"));
    send(MDI_KEY,25,0);
    send(MDI_KEY,0,0x3e);
    d=edit241.design;
    assert(d && d->selected==0 && !strcmp(d->buttons[0].handler,"PushButton1_onClick"));
    open_handler275();
    assert(history246.count==history+1 && !strncmp((char*)edit241.data+edit241.pos,"PROCEDURE ",10));
    send(MDI_KEY,0,0x3e);
    place275(CHECK275,12,43,117,24);
    field275(CLICK275,"Box_click");
    open_handler275();
    assert(!strncmp((char*)edit241.data+edit241.pos,"PROCEDURE Box_click",19));
    send(MDI_KEY,0,0x3e);
    tap242(INSPECT275,0,0);
    place275(RADIO275,12,76,121,24);
    place275(LIST275,12,110,128,65);
    field275(TEXT275,"Red|Green|Blue");
    field275(STATE275,"1");
    assert(edit241.design->buttons[3].state==1);
    place275(GRID275,149,10,180,90);
    field275(TEXT275,"ID|Name|City");
    tap242(PALETTE275,2,0);
    assert(edit241.dock.page==2);
    tap242(PALETTE275,1,0);
    for (int i=0;i<4;i++) place275(SESSION275+i,146+(i%2)*98,110+(i/2)*34,94,28);
    assert(edit241.design->count==9);
    tap242(INSPECT275,1,0);
    tap242(TREE275,-1,0);
    field275(CLICK275,"Form_click");
    open_handler275();
    assert(!strncmp((char*)edit241.data+edit241.pos,"PROCEDURE Form_click",20));
    send(MDI_KEY,0,0x3e);
    tap242(INSPECT275,0,0);
    tap242(PALETTE275,0,0);
    tap242(WIDGET273,1,0);
    assert(edit241.design->selected==1);
#ifdef HOST_CAPTURE275
    FILE *panel=fopen("panel.bin","wb");
    assert(panel && fwrite(&packet,1,sizeof packet,panel)==sizeof packet && !fclose(panel));
#endif
    send(MDI_KEY,19,0);
    assert(ide_picker365.mode==IDE_SAVE365);
    assert(save_dialog_file365(edit241.path));
    assert(!edit241.dirty);
    dump275("FORM1.WFM");
    send(MDI_KEY,27,0);
    send(MDI_KEY,0,0x3e);
    assert(edit241.design && edit241.design->count==9);
    assert(!strcmp(edit241.design->buttons[1].handler,"Box_click"));
    assert(!strcmp(edit241.design->form.handler,"Form_click"));
    tap242(INSPECT275,1,0);
    tap242(FIELD275_EDIT,CLICK275,0);
    send(MDI_KEY,8,0);
    send(MDI_KEY,13,0);
    assert(!edit241.design->form.handler[0] && strstr((char*)edit241.data,"PROCEDURE Form_click"));
    send(MDI_KEY,26,0);
    assert(!strcmp(edit241.design->form.handler,"Form_click"));
    tap242(INSPECT275,0,0);
    tap242(FIELD275_EDIT,1,0);
    type242("71");
    tap242(TREE275,0,0);
    assert(edit241.design->form.bounds.y==71 && edit241.design->selected==0);
    puts("Project 275: docking, palette, inspector, editing, procedure creation and reopen OK");
    return 0;
}
