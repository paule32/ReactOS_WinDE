/* Stage 211: movable dBASE Print Manager; settings are edited transactionally. */
#include "../shell32/gui.h"
#include "settings_ui209.h"
#include "queue207.h"
#define PW 70
#define PH 17
#define PAGE 8u
#define JOB_LIMIT 4096u
static print_ui209 ui;
static unsigned id,opened,selected,page,count,jobs_mode,focus;
static rede_dirent54 jobs[JOB_LIMIT];
static const char *status;
static int wx,wy,drag,dragx,dragy,armed,armed_inside,help_request,rows=25,cols=80;
static int limit(int n,int lo,int hi){return n<lo?lo:n>hi?hi:n;}
static int namecmp(const char *a,const char *b){for(unsigned i=0;i<11;i++)if(a[i]!=b[i])return (unsigned char)a[i]-(unsigned char)b[i];return 0;}
static void refresh(void){
    rede_request54 q;count=0;status="Local spool jobs (descending job ID)";
    if(fs72(R54_MOUNT,"",0,0,0,&q)){status="C: unavailable";page=selected=0;return;}
    for(unsigned offset=0;offset<8192;){
        rede_dirent54 list[32];unsigned n;
        if(queue_list207(offset,list,32,&n)||n>32){status="No spool directory or read error";count=0;break;}
        for(unsigned i=0;i<n;i++)if(!(list[i].attr&16)&&queue_job207(list[i].name)){
            if(count==JOB_LIMIT){status="Job list limit reached";break;}
            /* Fixed-width decimal IDs: lexical order is numeric order. */
            unsigned j=count++;
            while(j&&namecmp(jobs[j-1].name,list[i].name)<0){jobs[j]=jobs[j-1];j--;}
            jobs[j]=list[i];
        }
        if(n<32||count==JOB_LIMIT)break;
        offset+=n;
    }
    if(!count){page=selected=0;if(status[0]=='L')status="No stored print jobs";}
    else{if(page>(count-1)/PAGE)page=(count-1)/PAGE;if(selected>=count)selected=count-1;}
}
static void cell(rede_gui *r,int x,int y,unsigned ch,unsigned attr){x+=wx;y+=wy;if(x>=0&&x<cols&&y>=1&&y<rows-1)r->cells[y*cols+x]=(uint16_t)((attr<<8)|ch);}
static void text(rede_gui *r,int x,int y,const char *s,unsigned attr){while(*s&&x<PW-1)cell(r,x++,y,(unsigned char)*s++,attr);}
static const char *const labels[]={" Save "," Cancel "," Jobs "," Help "};
static const int bx[]={5,20,35,50};
static void button(rede_gui *r,unsigned b,const char *label){int x=bx[b],y=12;unsigned down=armed==(int)b&&armed_inside;unsigned a=down?0x17:focus==4+b?0x2f:0x70;
    if(down)x++;else{cell(r,x+12,y,0xdc,0x70);for(int i=1;i<=12;i++)cell(r,x+i,y+1,0xdf,0x70);}
    for(int i=0;i<12;i++)cell(r,x+i,y,' ',a);
    int n=0;while(label[n])n++;text(r,x+(12-n)/2,y,label,a);
}
static void draw(rede_gui *r){
    for(unsigned i=0;i<GUI_CELLS;i++)r->cells[i]=0;
    for(int y=0;y<PH;y++)for(int x=0;x<PW;x++)cell(r,x,y,' ',0x70);
    for(int x=0;x<PW;x++){cell(r,x,0,196,0x70);cell(r,x,PH-1,196,0x70);}
    for(int y=1;y<PH-1;y++){cell(r,0,y,179,0x70);cell(r,PW-1,y,179,0x70);}
    cell(r,0,0,218,0x70);cell(r,PW-1,0,191,0x70);cell(r,0,PH-1,192,0x70);cell(r,PW-1,PH-1,217,0x70);
    text(r,22,0,jobs_mode?" Print Manager - Jobs ":" Print Manager ",0x70);text(r,2,0,"[X]",0x70);
    if(!jobs_mode){
        char line[70];for(unsigned i=0;i<4;i++){puline209(&ui,i,line,65);unsigned a=focus==i?0x1f:0x70;for(int x=3;x<67;x++)cell(r,x,3+(int)i,' ',a);text(r,3,3+(int)i,line,a);}
        text(r,3,9,"Tab: next field/button; F1 Help; F10 Save",0x70);text(r,3,15,ui.status,0x70);
        for(unsigned b=0;b<4;b++)button(r,b,labels[b]);
    }else{
        for(unsigned i=0;i<PAGE&&page*PAGE+i<count;i++){unsigned k=page*PAGE+i;char name[16];unpack72(jobs[k].name,name);unsigned a=k==selected?0x1f:0x70;for(int x=3;x<67;x++)cell(r,x,2+(int)i,' ',a);text(r,3,2+(int)i,name,a);}
        text(r,3,10,"PgUp / PgDn: pages; Up / Down: select",0x70);text(r,3,15,status?status:"",0x70);
        button(r,0," Back ");button(r,1," Refresh ");button(r,3," Help ");
    }
    r->caret=-1;r->capture=drag||armed>=0;r->help=help_request;r->status=GUI_LIVE;
}
static void close_window(void){puclose209(&ui);opened=0;drag=0;armed=-1;}
static void activate(unsigned b){
    if(b==3){help_request=6;return;}
    if(jobs_mode){if(b==0){jobs_mode=0;focus=6;}else if(b==1){page=selected=0;refresh();}return;}
    if(b==0){(void)pusave209(&ui);}
    else if(b==1)close_window();
    else if(b==2){jobs_mode=1;focus=4;page=selected=0;refresh();}
}
static int hitbutton(int x,int y){if(y!=12)return -1;for(int i=0;i<4;i++)if((!jobs_mode||i!=2)&&x>=bx[i]&&x<bx[i]+12)return i;return -1;}
static void choose(unsigned f){focus=f;if(f<4)puselect209(&ui,f);}
int gui_entry(rede_gui *r){
    if(!r||r->version!=GUI_ABI||r->kind!=GUI_PRINTSET209)return -1;
    help_request=0;
    int newrows=(r->rows==43||r->rows==50||r->rows==60)?(int)r->rows:25;
    int newcols=r->cols==132?132:80;
    if(rows!=newrows||cols!=newcols){rows=newrows;cols=newcols;wx=limit(wx,0,cols-2);wy=limit(wy,1,rows-1-PH);drag=0;armed=-1;}
    if(r->op==GUI_OPEN){if(opened)return -1;id=r->id;opened=1;page=selected=count=jobs_mode=focus=0;status=0;wx=5;wy=4;drag=0;armed=-1;puopen209(&ui);}
    else if(!opened||r->id!=id)return -1;
    if(r->op==GUI_CLOSE)close_window();
    if(opened&&r->op==GUI_KEY){
        if(r->scan==0x3b)help_request=6;
        else if(r->ch==27||r->scan==1){if(jobs_mode){jobs_mode=0;focus=6;}else close_window();}
        else if(jobs_mode){
            if(r->scan==0x3c){jobs_mode=0;focus=6;}
            else if(r->ch=='r'||r->ch=='R'){page=selected=0;refresh();}
            else if(r->scan==0x49&&page){page--;selected=page*PAGE;}
            else if(r->scan==0x51&&(page+1)*PAGE<count){page++;selected=page*PAGE;}
            else if(r->scan==0x48&&selected){selected--;page=selected/PAGE;}
            else if(r->scan==0x50&&selected+1<count){selected++;page=selected/PAGE;}
        }else if(r->scan==0x44)activate(0);
        else if(r->scan==0x3c)activate(2);
        else if(r->ch==9)choose((focus+1)%8);
        else if(r->ch==13){activate(focus<4?0:focus-4);}
        else if(focus>=4){if(r->scan==0x4b)choose(4+(focus-4+3)%4);else if(r->scan==0x4d)choose(4+(focus-4+1)%4);else if(r->ch==' ')activate(focus-4);}
        else{pukey209(&ui,r->ch,r->scan);focus=ui.field;}
    }
    if(opened&&r->op==GUI_MOUSE){
        int x=r->x-wx,y=r->y-wy;
        if(drag){if(r->held){wx=limit(r->x-dragx,0,cols-2);wy=limit(r->y-dragy,1,rows-1-PH);}else drag=0;}
        else if(armed>=0){if(!r->held){int b=armed;armed=-1;if(armed_inside&&hitbutton(x,y)==b)activate((unsigned)b);}else if(hitbutton(x,y)!=armed)armed_inside=0;}
        else if(r->pressed&&x>=0&&x<PW&&y>=0&&y<PH){
            if(y==0){if(x>=2&&x<=4)close_window();else{drag=1;dragx=x;dragy=y;}}
            else{int b=hitbutton(x,y);if(b>=0){armed=b;armed_inside=1;focus=4+(unsigned)b;}else if(!jobs_mode&&y>=3&&y<=6&&x>=3&&x<67)choose((unsigned)(y-3));else if(jobs_mode&&y>=2&&y<10&&page*PAGE+(unsigned)(y-2)<count)selected=page*PAGE+(unsigned)(y-2);}
        }
        if(jobs_mode&&r->wheel){if(r->wheel>0&&selected)selected--;else if(r->wheel<0&&selected+1<count)selected++;page=selected/PAGE;}
    }
    if(!opened){r->status=GUI_CLOSED;r->caret=-1;r->capture=0;r->help=0;return 0;}
    draw(r);return 0;
}
