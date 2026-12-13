/* Ring 3 queue view, kernel paints a validated panel snapshot. */
#include "panel159.h"
#include "../printing/queue207.h"
#include "../printing/settings_ui209.h"
#include "../user32/messagebox.h"
static unsigned page,selected,count,failed;
static rede_dirent54 jobs[12];
static char status[96];
static print_ui209 setup209;
static void str207(char *d,const char *s){while((*d++=*s++));}
static char *append207(char *d,const char *s){while(*s)*d++=*s++;*d=0;return d;}
static void number207(char *d,unsigned n){char b[10];unsigned i=0;do{b[i++]=(char)('0'+n%10);n/=10;}while(n);while(i)*d++=b[--i];*d=0;}
static void refresh(void){
    failed=0;count=0;unsigned offset=0,skip=page*11;
    /* Limit each refresh to the maximum supported spool plus orphan files. */
    while(offset<8192 && count<11){rede_dirent54 e[64];unsigned n;
        if(queue_list207(offset,e,64,&n)){failed=1;break;}
        if(n>64){failed=1;break;}
        for(unsigned i=0;i<n&&count<11;i++)if(!(e[i].attr&16)&&queue_job207(e[i].name)){if(skip)skip--;else jobs[count++]=e[i];}
        offset+=n;if(n<64)break;
    }
    if(selected>=count)selected=count?count-1:0;
}
uint32_t panel_entry159(panel159_wire *w){
    if(!w||w->version!=PANEL159_ABI||w->kind!=16||w->op>3)return 1;
    unsigned op=w->op;
    if(op==0){puclose209(&setup209);rede_request54 q;page=selected=0;status[0]=0;if(!fs72(R54_MOUNT,"",0,0,0,&q))(void)fs72(R54_MKDIR,"SPOOL      ",0,0,0,&q);refresh();}
    if(!setup209.active&&((op==3&&w->b==0x3c)||(op==2&&w->a==21))){puopen209(&setup209);op=1;}
    if(setup209.active){
        if(op==2&&w->a>=10&&w->a<14)puselect209(&setup209,w->a-10);
        if((op==2&&w->a==14)||(op==3&&(w->b==0x44||w->a==13))){if(pusave209(&setup209)){str207(status,setup209.status);puclose209(&setup209);refresh();}}
        else if((op==2&&w->a==15)||(op==3&&(w->a==27||w->b==1))){puclose209(&setup209);refresh();}
        else if(op==3)pukey209(&setup209,w->a,w->b);
        if(setup209.active){w->mode=w->adapter=w->available=w->automatic=w->focus=w->help=0;w->selected=setup209.field;
            for(unsigned i=0;i<12;i++)w->lines[i][0]=0;
            for(unsigned i=0;i<4;i++)puline209(&setup209,i,w->lines[i],48);
            str207(w->lines[4],"[ Save settings / F10 / Enter ]");str207(w->lines[5],"[ Cancel / Esc ]");
            str207(w->lines[7],"Tab / Up / Down: select field");str207(w->lines[8],"Left / Right: move insertion position");
            str207(w->status,setup209.status);return 0;}
        op=1;
    }
    if(op==2&&w->a>=10&&w->a<10+count)selected=w->a-10;
    if(op==3){unsigned a=w->a,b=w->b;
        if(!a&&b==0x48&&selected)selected--;
        if(!a&&b==0x50&&selected+1<count)selected++;
        if(!a&&b==0x49&&page){page--;selected=0;refresh();}
        if(!a&&b==0x51&&count==11){page++;selected=0;refresh();if(!count){page--;refresh();}}
        if(a=='r'||a=='R'){page=selected=0;status[0]=0;refresh();}
        if(((!a&&b==0x53)||a==127)&&selected<count){
            char name[16],msg[80];unpack72(jobs[selected].name,name);append207(append207(msg,"Delete local queued file "),name);
            if(MessageBoxA(0,msg,"Print Manager",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES){
                str207(status,queue_delete207(jobs[selected].name)?"Local file deleted":"Delete failed");refresh();
            }
        }
    }
    w->mode=w->adapter=w->available=w->automatic=w->focus=w->help=0;w->selected=selected;
    for(unsigned i=0;i<12;i++){w->lines[i][0]=0;if(i<count){char name[16];unpack72(jobs[i].name,name);number207(append207(append207(w->lines[i],name),"  bytes: "),jobs[i].size);}}
    str207(w->lines[11],"[ Print Server Settings / F2 ]");
    str207(w->status,status[0]?status:failed?"C:/SPOOL unavailable - F2: settings":"Local jobs | PgUp/PgDn | Del: delete | F2: settings");return 0;
}
