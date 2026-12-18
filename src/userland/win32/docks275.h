/* Each WFM keeps its own docking layout while the editor is open.
   Positions of floating tools are relative to the document client. */
#define layout275 (edit241.dock)
enum { DOCK_W275=222, HEAD275=21 };
#include "dockscroll276.h"
static const int standard292[]={RECTANGLE292,BROWSE292,PUSH275,CHECK275,COMBOBOX292,DATETIMEPICKER292,ENTRYFIELD292,GRID275,IMAGE292,TEXTLABEL292,LINE292,LIST275,LISTVIEW292,EDITOR292,NOTEBOOK292,PAINTBOX292,CONTAINER292,PROGRESS292,RADIO275,REPORTVIEWER292,RICHEDIT292,VSCROLLBAR292,HSCROLLBAR292,SHAPE292,TEXT292,SLIDER292,SPINBOX292,TABBOX292,TREEVIEW292};
static const int database292[]={QUERY275,TABLE275,SOURCE275,DATABASE292,SESSION275};
static const char *const categories292[]={"Display","Window","Help","Menu","Position","Font","Misc","Access"};
static const int formRows292[]={
    -1, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17,
    -2, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30,
    -3, 31, 32, 33, 34, 35,
    -4, 36, 37, 38,
    -5, 3, 0, 1, 2,
    -6, 39, 40, 41,
    -7, 42, 4,
    -8, 43, 44
};
static int rows292(Form273 *d,int *rows)
{
    int n=0;
    if(d->selected>=0) {
        for(int i=0;i<5;i++) rows[n++]=i;
        if(has_state275(current275(d))) rows[n++]=STATE275;
        return n;
    }
    int hide=0;
    for(unsigned i=0;i<sizeof formRows292/sizeof *formRows292;i++) {
        int k=formRows292[i];
        if(k<0) { hide=(layout275.collapsed292 & (1u<<(-k-1)))!=0; rows[n++]=k; }
        else if(!hide) rows[n++]=k;
    }
    return n;
}
static int next_property292(Form273 *d,int field,int reverse)
{
    int rows[64], n=rows292(d,rows), at=0;
    for(int i=0;i<n;i++) if(rows[i]==field) at=i;
    for(int i=0;i<n;i++) { at=(at+(reverse?n-1:1))%n; if(rows[at]>=0) return rows[at]; }
    return -1;
}
static void open_property_dialog292(Form273 *d,int field);
static const char *const titles275[]={"Object Inspector","Properties / Events","Object Palette"};
static struct { int id, pane, side, x, y, startX, startY, moved; } grip275;
static void select275(Form273 *d,int index)
{
    d->adding=0;
    if((d->selected<0)!=(index<0)) layout275.propTop[0]=0;
    d->selected=index;
    if (index<0) return;
    d->collapsed=0;
    Rect b=d->buttons[index].bounds, a=d->viewport;
    int x=d->client.x+b.x-a.x, y=d->client.y+b.y-a.y;
    if (x<0 || x+b.w>a.w) scroll273(d,1,x-(a.w-b.w)/2);
    if (y<0 || y+b.h>a.h) scroll273(d,0,y-(a.h-b.h)/2);
    if (index<layout275.treeTop || index>=layout275.treeTop+d->rows276[0])
        layout275.treeTop=max(0,index-d->rows276[0]+1);
}
static void dock_move275(int op,int x,int y)
{
    if (!document246(active) || active!=grip275.id || !edit241.design)
    {
        motion243=0;
        return;
    }
    Form273 *d=edit241.design;
    Rect a=d->workspace;
    int i=grip275.pane, dx=x-grip275.startX, dy=y-grip275.startY;
    if (x==-32768 && y==-32768)
    {
        layout275.side[i]=grip275.side;
        layout275.x[i]=grip275.x;
        layout275.y[i]=grip275.y;
        motion243=0;
        return;
    }
    if (dx>3 || dx< -3 || dy>3 || dy< -3) grip275.moved=1;
    if (grip275.moved)
    {
        layout275.side[i]=2;
        layout275.x[i]=grip275.x+dx;
        layout275.y[i]=grip275.y+dy;
        last=-1;
        if (op==MDI_UP && (x<a.x+36 || x>=a.x+a.w-36))
            layout275.side[i]=x>=a.x+a.w-36;
    }
    if (op==MDI_UP) motion243=0;
}
static void dock_action275(int action,int arg,int x,int y,int dbl,int tag,unsigned tick)
{
    Form273 *d=edit241.design;
    if (!d) return;
    switch (action)
    {
    case DOCK_SIZE276:
        start_dock276(d,arg,y,SIZE_DOCK276);
        break;
    case DOCK_THUMB276:
        start_dock276(d,arg,y,SLIDE_DOCK276);
        break;
    case DOCK_ARROW276:
        scroll_dock276(d,arg/2,(arg&1)?1:-1);
        break;
    case DOCK_PAGE276:
        scroll_dock276(d,arg,(y<d->bar276[arg].thumb?-1:1)*d->rows276[arg]);
        break;
    case DOCK275:
        if (dbl)
        {
            layout275.side[arg]=layout275.side[arg]==2 ? 0 : 2;
            layout275.x[arg]=(d->workspace.w-DOCK_W275)/2;
            layout275.y[arg]=max(0,d->panes[arg].y-d->workspace.y);
            layout275.front=arg;
            return;
        }
        last=tag;
        last_tick=tick;
        grip275.id=active;
        grip275.pane=layout275.front=arg;
        grip275.side=layout275.side[arg];
        grip275.x=d->panes[arg].x-d->workspace.x;
        grip275.y=d->panes[arg].y-d->workspace.y;
        grip275.startX=x;
        grip275.startY=y;
        grip275.moved=0;
        motion243=DRAG_DOCK275;
        status("Drag to float. Drop at a left or right edge to dock. Double-click to toggle.");
        break;
    case ROLL275: layout275.roll[arg]^=1; break;
    case TREE275: select275(d,arg); break;
    case EXPAND275: d->collapsed^=1; break;
    case INSPECT275: layout275.tab=arg; break;
    case PALETTE275: layout275.page=arg; d->adding=0; break;
    case CHOOSE275:
        tool273(d,1);
        if (d->adding)
        {
            d->type=arg;
            status(names275[arg]);
            append(message,sizeof message,nonvisual292(arg) ?
                   "  |  Click on the form to place a nonvisual object." :
                   "  |  Click or draw on the form. Esc cancels placement.");
        }
        break;
    case CATEGORY292:
        layout275.collapsed292^=1u<<arg; break;
    case FIELD_DIALOG292:
        open_property_dialog292(d,arg); break;
    case FIELD275_EDIT:
        dbl=dbl && d->field==arg;
        if (!dbl) { last=tag; last_tick=tick; }
        edit_field275(d,arg,dbl);
        break;
    case DOCKSTEP275: layout275.top[arg/2]+=(arg%2 ? 45 : -45); break;
    }
}
static void tool_tab275(int x,int y,int w,const char *name,int action,int i,int chosen)
{
    int on=i==chosen;
    box(x,y+(on?0:2),w,on?21:19,on?WHITE:FACE,1);
    label(x+5,y+3,w-7,name,on?NAVY:INK);
    if (on) fill(x+2,y,w-4,2,BLUE);
    hit(x,y,w,21,action,i);
}
static void tree275(Form273 *d,Rect a)
{
    int x=a.x+3, y=a.y+HEAD275, w=a.w-6;
    int body=a.h-HEAD275-GRIP276;
    box(x,y,w,body,WHITE,2);
    int rows=max(1,(body-3)/17-1);
    dock_bar276(d,0,d->collapsed?0:d->count,rows);
    y+=2;
    if (d->selected<0) fill(x+17,y,w-20,17,NAVY);
    box(x+4,y+3,11,11,WHITE,2);
    fill(x+6,y+8,7,1,INK);
    if (d->collapsed) fill(x+9,y+5,1,7,INK);
    hit(x+2,y,15,17,EXPAND275,0);
    char root[90];
    copy(root,sizeof root,"FORM  ");
    append(root,sizeof root,d->form.text);
    label(x+21,y,w-25,root,d->selected<0?WHITE:INK);
    hit(x+17,y,w-20,17,TREE275,-1);
    if (d->collapsed) return;
    for (int j=0; j<rows && layout275.treeTop+j<d->count; j++)
    {
        int i=j+layout275.treeTop;
        y+=17;
        Widget273 *b=d->buttons+i;
        fill(x+9,y-3,1,12,SHADOW);
        fill(x+9,y+8,12,1,SHADOW);
        if (i+1<d->count) fill(x+9,y+8,1,6,SHADOW);
        if (d->selected==i) fill(x+22,y,w-25,17,NAVY);
        box(x+25,y+3,12,11,nonvisual292(b->kind)?GOLD:FACE,1);
        label(x+41,y,w-45,name273(b),d->selected==i?WHITE:INK);
        hit(x+18,y,w-20,17,TREE275,i);
    }
}
static void inspector275(Form273 *d,Rect a)
{
    int x=a.x+3,y=a.y+HEAD275,w=a.w-6;
    tool_tab275(x,y,102,"Properties",INSPECT275,0,layout275.tab);
    tool_tab275(x+102,y,w-102,"Events",INSPECT275,1,layout275.tab);
    y+=21;
    int event=layout275.tab;
    Widget273 *b=current275(d);
    int body=a.h-HEAD275-GRIP276-21;
    int fields[64];
    int rows=event ? (nonvisual292(b->kind) ? 1 : 3) : rows292(d,fields);
    int step=event?20:17, visible=max(1,body/step);
    if (d->revealField276)
    {
        int row=event && d->field>=0?0:-1;
        if(!event && d->field>=0) for(int k=0;k<rows;k++) if(fields[k]==d->field) row=k;
        int *top=first276(1);
        if (row>=0) *top=limit(*top,max(0,row-visible+1),row);
        d->revealField276=0;
    }
    dock_bar276(d,1,rows,visible);
    int first=*first276(1);
    for (int j=first;j<min(rows,first+visible);++j,y+=step)
    {
        if (event && (j || nonvisual292(b->kind)))
        {
            label(x+5,y+2,w-9,!j?"No visual events":j==1?"Double-click the value":"to edit the procedure.",j?NAVY:SHADOW);
            continue;
        }
        int i=event?CLICK275:fields[j];
        if(i<0) {
            int k=-i-1, closed=(layout275.collapsed292>>k)&1;
            box(x,y,w,step,FACE,0);
            for(int p=0;p<4;p++)
                if(closed) fill(x+5+p,y+5+p,1,7-2*p,INK);
                else fill(x+5+p,y+5+p,9-2*p,1,INK);
            unsigned before=out->count;
            label(x+20,y,w-23,categories292[k],INK);
            if(out->count>before) out->items[before].style|=0xc000;
            hit(x,y,w,step,CATEGORY292,k);
            continue;
        }
        int split=d->selected<0?120:82, right=w-split-18;
        box(x,y,split,step,PAPER,0);
        const char *name=key275(b,i);
        if(!event && d->selected<0 && i<5) {
            static const char *const exact[]={"left","top","width","height","text"};
            name=exact[i];
        }
        label(x+5,y+(step-16)/2,split-6,name,INK);
        fill(x,y+step-1,split,1,SHADOW);
        int start=x+split;
        box(start,y,right,step,WHITE,2);
        char value[64];
        int focus=d->field==i;
        if (focus) copy(value,sizeof value,d->input);
        else value292(d,i,value);
        int offset=focus ? max(0,d->caret-max(1,(right-12)/8)) : 0;
        int all=focus && d->all && *value;
        if (all) fill(start+2,y+1,right-4,step-2,NAVY);
        label(start+5,y+(step-16)/2,right-9,value+offset,all?WHITE:INK);
        if (focus && !all) fill(start+5+(d->caret-offset)*8,y+3,1,14,INK);
        hit(start,y,right,step,FIELD275_EDIT,i);
        button(start+right,y,18,step,"+",FIELD_DIALOG292,i);
    }

}
static void palette275(Form273 *d,Rect a)
{
    int x=a.x+3,y=a.y+HEAD275,w=a.w-6;
    int page=layout275.page;
    tool_tab275(x,y,72,"Standard",PALETTE275,0,page);
    tool_tab275(x+72,y,72,"Database",PALETTE275,1,page);
    tool_tab275(x+144,y,w-144,"Custom",PALETTE275,2,page);
    y+=22;
    int visible=max(1,(a.h-HEAD275-GRIP276-22)/22);
    int count=page==0?(int)(sizeof standard292/sizeof *standard292):page==1?(int)(sizeof database292/sizeof *database292):0;
    dock_bar276(d,2,(count+1)/2,visible);
    if (page==2)
    {
        label(x+6,y+2,w-12,"No custom components",SHADOW);
        return;
    }
    const int *items=page?database292:standard292;
    int first=*first276(2);
    for (int k=2*first;k<min(count,2*(first+visible));++k)
    {
        int i=items[k];
        int col=k%2, t=y+(k/2-first)*22, l=x+col*(w/2);
        int on=d->adding && d->type==i;
        box(l,t,w/2-1,21,on ? WHITE : FACE,on?2:1);
        if (on) fill(l+2,t+2,3,17,BLUE);
        label(l+6,t+2,w/2-7,names275[i],on?BLUE:INK);
        control_hit(l,t,w/2-1,21,CHOOSE275,i,1);
    }
}
/* Reserve space before computing the scrollbars, then draw floating panes
   last so both the paint list and hit list respect the same z-order. */
static Rect arrange_docks275(Form273 *d,Rect a)
{
    d->workspace=a;
    int used[2]={0,0}, h[3]={max(80,a.h-265),149,114};
    for (int i=0;i<3;i++)
    {
        int side=layout275.side[i];
        if (layout275.height[i]) h[i]=layout275.height[i];
        h[i]=layout275.roll[i]?HEAD275:limit(h[i],MIN_DOCK276,a.h);
        if (side!=2) used[side]+=h[i]+GAP276;
    }
    Rect canvas=a;
    for (int side=0;side<2;side++)
    {
        /* A smaller MDI child may temporarily need to compress a stack.
           Reuse the stored heights when the child grows again. */
        for (int i=0;i<3 && used[side]>a.h+GAP276;i++)
        {
            if (layout275.side[i]!=side || layout275.roll[i]) continue;
            int cut=min(h[i]-MIN_DOCK276,used[side]-a.h-GAP276);
            h[i]-=cut;
            used[side]-=cut;
        }
        d->overflow[side]=used[side]>a.h+GAP276 ? used[side]-GAP276+18-a.h : 0;
        layout275.top[side]=limit(layout275.top[side],0,d->overflow[side]);
        int y=a.y-layout275.top[side];
        if (d->overflow[side]) y+=18;
        for (int i=0;i<3;i++)
            if (layout275.side[i]==side)
            {
                d->panes[i]=(Rect){side?a.x+a.w-DOCK_W275:a.x,y,DOCK_W275,h[i]};
                y+=h[i]+GAP276;
            }
        if (used[side] && canvas.w>DOCK_W275+38)
        {
            canvas.w-=DOCK_W275+5;
            if (!side) canvas.x+=DOCK_W275+5;
        }
    }
    for (int i=0;i<3;i++)
        if (layout275.side[i]==2)
            d->panes[i]=(Rect){a.x+limit(layout275.x[i],0,max(0,a.w-DOCK_W275)),
                     a.y+limit(layout275.y[i],0,max(0,a.h-h[i])),DOCK_W275,h[i]};
    return canvas;
}
static void pane275(Form273 *d,int i)
{
    Rect a=d->panes[i], save=clip;
    clip=intersect(save,intersect(d->workspace,a));
    if (clip.w>0 && clip.h>0)
    {
        int floating=layout275.side[i]==2;
        box(a.x,a.y,a.w,a.h,FACE,1);
        fill(a.x+2,a.y+2,a.w-4,18,floating?TEAL:NAVY);
        label(a.x+7,a.y+3,a.w-34,titles275[i],WHITE);
        hit(a.x,a.y,a.w,a.h,PANEL275,i);
        hit(a.x+2,a.y+2,a.w-23,18,DOCK275,i);
        button(a.x+a.w-20,a.y+2,18,18,layout275.roll[i]?"+":"-",ROLL275,i);
        if (!layout275.roll[i])
        {
            Rect content=a;
            content.w-=BAR_W276;
            if (!i) tree275(d,content);
            else if (i==1) inspector275(d,content);
            else palette275(d,content);
            dock_grip276(a,i);
        }
    }
    clip=save;
}
static void draw_docks275(Form273 *d)
{
    for (int i=0;i<3;i++) if (layout275.side[i]!=2) pane275(d,i);
    Rect a=d->workspace;
    for (int side=0;side<2;side++)
        if (d->overflow[side])
        {
            int x=side?a.x+a.w-DOCK_W275:a.x;
            button(x,a.y,DOCK_W275/2,18,"Up",DOCKSTEP275,side*2);
            button(x+DOCK_W275/2,a.y,DOCK_W275/2,18,"Down",DOCKSTEP275,side*2+1);
        }
    for (int i=0;i<3;i++)
        if (layout275.side[i]==2 && layout275.front!=i) pane275(d,i);
    if (layout275.side[layout275.front]==2) pane275(d,layout275.front);
    if (motion243==DRAG_DOCK275 && grip275.id==owner && grip275.moved)
    {
        fill(a.x,a.y,3,a.h,BLUE);
        fill(a.x+a.w-3,a.y,3,a.h,BLUE);
    }
}
#undef layout275
