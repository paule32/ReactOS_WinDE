#define FIXTURE_ONLY243
#include "dbf242_host.c"

static void gesture276(int action,int i,int dy,int cancel)
{
    Rect r=find242(action,i).area;
    int x=r.x+r.w/2,y=r.y+r.h/2;
    at242(MDI_MOVE,x,y);
    if (action==DOCK_SIZE276) assert(packet.panel.help>>4==WDM153_BOTTOM);
    at242(MDI_DOWN,x,y);
    assert(packet.panel.focus && motion243==(action==DOCK_SIZE276?SIZE_DOCK276:SLIDE_DOCK276));
    at242(MDI_MOVE,x,y+dy);
    if (cancel) send(MDI_KEY,27,0);
    else at242(MDI_UP,x,y+dy);
    assert(!motion243 && !packet.panel.focus);
}
static void wheel276(int i,int delta)
{
    Rect r=edit241.design->panes[i];
    send(MDI_WHEEL,(unsigned)delta,(r.x+15)|((r.y+26)<<16));
}
static void move276(int i,int x,int y)
{
    Rect r=find242(DOCK275,i).area;
    at242(MDI_DOWN,r.x+20,r.y+7);
    assert(motion243==DRAG_DOCK275);
    at242(MDI_MOVE,x,y);
    at242(MDI_UP,x,y);
    assert(!motion243);
}
int main(void)
{
    static unsigned char source[16384];
    FILE *f=fopen("FORM1.WFM","rb");
    assert(f);
    unsigned n=fread(source,1,sizeof source-1,f);
    assert(n && feof(f) && !fclose(f));
    send(0,0,0);
    assert(publish241(fatnames[0],source,n,0,-1));
    selected=0;
    catalog[0].index=position241(0,fatnames[0]);
    assert(catalog[0].index>=0);
    send(MDI_KEY,0,0x3e);
    Form273 *d=edit241.design;
    assert(d && d->count==9);
    int history=history246.count;
    assert(d->bar276[1].range>40 && d->bar276[2].range>10);
    wheel276(2,-1);
    assert(*first276(2)==1);
    wheel276(2,1);
    int start=d->panes[0].h;
    gesture276(DOCK_SIZE276,0,40,1);
    assert(d->panes[0].h==start && !edit241.dock.height[0]);
    gesture276(DOCK_SIZE276,0,30,0);
    assert(d->panes[0].h==start+30 && d->panes[1].h==119);
    gesture276(DOCK_SIZE276,1,30,0);
    assert(d->panes[1].h==149 && d->panes[2].h==84);
    gesture276(DOCK_SIZE276,2,-50,0);
    assert(d->panes[2].h==MIN_DOCK276);
    gesture276(DOCK_SIZE276,2,12,0);
    gesture276(DOCK_SIZE276,0,38,0);
    assert(d->panes[1].h==111 && d->panes[2].h==84);
    for (int i=0;i<3;i++)
    {
        Bar242 *s=&d->bar276[i];
        assert(s->range>=2 && !*first276(i));
        tap242(DOCK_ARROW276,2*i+1,1);
        assert(!*first276(i));
        tap242(DOCK_ARROW276,2*i+1,0);
        assert(*first276(i)==1);
        tap242(DOCK_ARROW276,2*i,0);
        wheel276(i,-1);
        assert(*first276(i)==1);
        wheel276(i,10);
        assert(!*first276(i));
        int x=d->panes[i].x+DOCK_W275-8, y=s->thumb+s->size+1;
        assert(target242(x,y)->action==DOCK_PAGE276);
        at242(MDI_DOWN,x,y);
        at242(MDI_UP,x,y);
        assert(*first276(i)==min(s->range,d->rows276[i]));
        gesture276(DOCK_THUMB276,i,-140,0);
        assert(!*first276(i));
        gesture276(DOCK_THUMB276,i,100,1);
        assert(!*first276(i));
        gesture276(DOCK_THUMB276,i,100,0);
        assert(*first276(i)==s->range);
    }
    int first=*first276(0), lastProp=*first276(1), lastPalette=*first276(2);
    tap242(INSPECT275,1,0);
    assert(!*first276(1));
    tap242(INSPECT275,0,0);
    assert(*first276(1)==lastProp);
    tap242(PALETTE275,1,0);
    assert(!*first276(2));
    wheel276(2,-1);
    assert(*first276(2)==1);
    tap242(PALETTE275,0,0);
    assert(*first276(2)==lastPalette && *first276(0)==first);
    *first276(2)=3;
    send(MDI_WHEEL,0,0);
    tap242(CHOOSE275,GRID275,0);
    assert(d->adding && d->type==GRID275);
    send(MDI_KEY,27,0);
    int fields[64], rows=rows292(d,fields), j=0;
    while(j<rows && fields[j]!=3) j++;
    assert(j<rows);
    *first276(1)=j;
    send(MDI_WHEEL,0,0);
    tap242(FIELD275_EDIT,3,0);
    send(MDI_KEY,9,0); assert(d->field==0);
    send(MDI_KEY,9,0); assert(d->field==1);
    send(MDI_KEY,9,0); assert(d->field==2);
    send(MDI_KEY,9,0); assert(d->field==39);
    int revealed=*first276(1);
    find242(FIELD275_EDIT,39);
    wheel276(1,10);
    assert(*first276(1)<revealed);
    send(MDI_KEY,'x',0);
    assert(*first276(1)==revealed && d->field==39);
    send(MDI_KEY,27,0);
    tap242(ROLL275,1,0);
    assert(d->panes[1].h==HEAD275);
    tap242(ROLL275,1,0);
    assert(d->panes[1].h==111 && *first276(1)==revealed);
    send(MDI_KEY,0,0x3e);
    assert(!edit241.design);
    send(MDI_KEY,0,0x3e);
    d=edit241.design;
    assert(d && d->panes[1].h==111 && *first276(2)==3 && *first276(0)==first);
    Rect a=d->workspace;
    move276(2,a.x+260,a.y+35);
    assert(edit241.dock.side[2]==2);
    gesture276(DOCK_SIZE276,2,16,0);
    assert(d->panes[2].h==100 && d->panes[1].h==111);
    wheel276(2,10);
    assert(!*first276(2));
    /* Cover the tree with the floating palette, leaving 40px to its left. */
    move276(2,a.x+60,a.y+7);
    assert(edit241.dock.side[2]==2);
    first=*first276(0);
    wheel276(2,-1);
    assert(*first276(2)==1 && *first276(0)==first);
    move276(2,a.x+a.w-4,a.y+40);
    assert(edit241.dock.side[2]==1);
    gesture276(DOCK_SIZE276,2,40,0);
    assert(d->panes[2].h==140 && d->bar276[2].range>0);
    Rect normal=children[active].normal;
    children[active].normal.h=184;
    send(MDI_WHEEL,0,0);
    assert(d->overflow[0] && d->panes[0].h==MIN_DOCK276);
    tap242(DOCKSTEP275,1,0);
    assert(edit241.dock.top[0]>0);
    children[active].normal=normal;
    send(MDI_WHEEL,0,0);
    assert(!d->overflow[0] && !edit241.dock.top[0] && d->panes[1].h==111);
    assert(history==history246.count && !edit241.dirty && (unsigned)edit241.n==n);
    assert(!memcmp(edit241.data,source,n));
    puts("Project 276: all three docks, mouse capture, scrolling, tabs, F4 and clean WFM OK");
    return 0;
}
