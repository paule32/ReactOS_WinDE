/* A dock's height belongs to the document, never to the WFM source.
   Keep the title, tabs and tree root fixed. Only complete rows scroll. */
enum { GRIP276=5, MIN_DOCK276=72, GAP276=1, BAR_W276=16,
       SIZE_DOCK276=276, SLIDE_DOCK276=277 };

static int *first276(int pane)
{
    if (!pane) return &layout275.treeTop;
    if (pane==1) return &layout275.propTop[layout275.tab];
    return &layout275.paletteTop[layout275.page];
}
static void scroll_dock276(Form273 *d,int pane,int delta)
{
    int *first=first276(pane);
    *first=limit(*first+delta,0,d->bar276[pane].range);
}
static struct
{
    int id, pane, start, first, saved[3], height[3], offsets[3], sideTop[2];
} capture276;

static void start_dock276(Form273 *d,int pane,int y,int mode)
{
    capture276.id=active;
    capture276.pane=layout275.front=pane;
    capture276.start=y;
    capture276.first=*first276(pane);
    for (int i=0;i<3;i++)
    {
        capture276.saved[i]=layout275.height[i];
        capture276.height[i]=d->panes[i].h;
        capture276.offsets[i]=*first276(i);
    }
    for (int i=0;i<2;i++) capture276.sideTop[i]=layout275.top[i];
    motion243=mode;
    last=-1;
}
/* Use the original rectangles throughout the gesture. Consume free space
   first, then take height from the adjacent open panes on the same side. */
static void resize_dock276(Form273 *d,int pane,int delta)
{
    int side=layout275.side[pane], *before=capture276.height;
    int *h=layout275.height, available=d->workspace.h;
    for (int i=0;i<3;i++) h[i]=capture276.saved[i];
    if (!delta) return;
    if (side==2)
    {
        h[pane]=limit(before[pane]+delta,MIN_DOCK276,available);
        return;
    }
    available+=GAP276;
    int next=-1;
    for (int i=0;i<3;i++)
    {
        if (layout275.side[i]!=side) continue;
        available-=before[i]+GAP276;
        if (layout275.roll[i]) continue;
        h[i]=before[i];
        if (i>pane && next<0) next=i;
    }
    if (delta<0)
    {
        int freed=min(-delta,before[pane]-MIN_DOCK276);
        h[pane]-=freed;
        if (next>=0) h[next]+=freed;
        return;
    }
    int take=min(max(0,available),delta);
    h[pane]+=take;
    delta-=take;
    /* When the last pane is flush with the bottom, it can also grow
       upward at the expense of its predecessors. */
    for (int step=1;step<3 && delta;step++)
    {
        int i=next>=0 ? pane+step : pane-step;
        if (i<0 || i>=3 || layout275.side[i]!=side || layout275.roll[i]) continue;
        take=min(delta,h[i]-MIN_DOCK276);
        h[i]-=take;
        h[pane]+=take;
        delta-=take;
    }
}
static void motion_dock276(int op,int x,int y)
{
    if (active!=capture276.id || !document246(active) || !edit241.design)
    {
        motion243=0;
        return;
    }
    Form273 *d=edit241.design;
    int i=capture276.pane, dy=y-capture276.start;
    if (x==-32768 && y==-32768)
    {
        for (int j=0;j<3;j++)
        {
            layout275.height[j]=capture276.saved[j];
            *first276(j)=capture276.offsets[j];
        }
        for (int j=0;j<2;j++) layout275.top[j]=capture276.sideTop[j];
        motion243=0;
        return;
    }
    if (motion243==SIZE_DOCK276)
        resize_dock276(d,i,dy);
    else
    {
        Bar242 *s=&d->bar276[i];
        if (s->travel>0 && s->range)
        {
            int p=(capture276.first*s->travel+s->range/2)/s->range;
            p=limit(p+dy,0,s->travel);
            *first276(i)=!dy ? capture276.first : (p*s->range+s->travel/2)/s->travel;
        }
    }
    if (op==MDI_UP) motion243=0;
}
static void dock_arrow276(int x,int y,int arg,int enabled)
{
    int up=!(arg&1);
    int down=enabled && pressed(DOCK_ARROW276,arg);
    box(x,y,BAR_W276,14,FACE,down?2:1);
    for (int k=0;k<4;k++)
        fill(x+7-k+down,y+(up?5+k:8-k)+down,2*k+1,1,enabled?INK:SHADOW);
    if (enabled) control_hit(x,y,BAR_W276,14,DOCK_ARROW276,arg,1);
}
static void dock_bar276(Form273 *d,int i,int count,int visible)
{
    Rect a=d->panes[i];
    int x=a.x+a.w-2-BAR_W276, y=a.y+HEAD275, h=a.h-HEAD275-GRIP276;
    Bar242 *b=&d->bar276[i];
    d->rows276[i]=visible;
    b->range=max(0,count-visible);
    scroll_dock276(d,i,0);
    int top=*first276(i), track=h-28;
    b->y=y+14;
    b->size=b->range ? max(9,track*visible/count) : track;
    b->travel=track-b->size;
    b->thumb=b->y+(b->range ? (top*b->travel+b->range/2)/b->range : 0);
    box(x,y,BAR_W276,h,PAPER,2);
    dock_arrow276(x,y,2*i,top>0);
    dock_arrow276(x,y+h-14,2*i+1,top<b->range);
    if (!b->range) return;
    hit(x,b->y,BAR_W276,track,DOCK_PAGE276,i);
    int sliding=motion243==SLIDE_DOCK276 && capture276.id==owner && capture276.pane==i;
    box(x+1,b->thumb,BAR_W276-2,b->size,FACE,sliding?2:1);
    hit(x,b->thumb,BAR_W276,b->size,DOCK_THUMB276,i);
}
static void dock_grip276(Rect a,int i)
{
    int y=a.y+a.h-GRIP276, mid=a.x+a.w/2;
    int held=motion243==SIZE_DOCK276 && capture276.id==owner && capture276.pane==i;
    fill(a.x+1,y,a.w-2,GRIP276-1,held?BLUE:FACE);
    fill(mid-18,y+1,36,1,held?NAVY:SHADOW);
    fill(mid-18,y+2,36,1,WHITE);
    hit(a.x,y,a.w,GRIP276,DOCK_SIZE276,i);
}
/* panel.b contains signed client coordinates on DBIDE wheel messages.
   Check the topmost hit first so covered tools cannot intercept the wheel. */
static Hit *target242(int,int);
static int wheel_dock276(Form273 *d,unsigned pos,int delta)
{
    int x=(int16_t)pos,y=(int16_t)(pos>>16);
    Hit *h=target242(x,y);
    if (!h || h->owner!=active || !contains(d->workspace,x,y)) return 0;
    for (int j=nhits-1;j>=0;--j)
    {
        Hit *pane=hits+j;
        if (pane->owner==active && pane->action==PANEL275 && contains(pane->area,x,y))
        {
            int i=pane->arg;
            if (!layout275.roll[i]) scroll_dock276(d,i,-delta);
            return 1;
        }
    }
    return 0;
}
