/* Private session shell. Reuse the production Project Manager drawing
 * list and calculator. No access to the console's video or event queue. */
#include "latin.h"
extern uint32_t panel_entry159(panel159_wire *);
static mdi240 desk;
static byte runPending;
static pixel *screen;
static byte redraw, full, tool, hidden, leftDown, loginError, attempts;
static char code[18];
static unsigned usedCode, mods, capsLock, lastPoint;
static void cp(char *to,unsigned size,const char *s)
{while(size>1&&*s){*to++=*s++;--size;}*to=0;}
static void dec(char *s,unsigned n)
{if(n>=10){dec(s,n/10);s+=strlen(s);}s[0]=(char)('0'+n%10);s[1]=0;}
static unsigned len(const char *s){return (unsigned)strlen(s);}
#include "../win32/calculator168.h"
static void event278(unsigned op,unsigned a,unsigned b)
{
    panel159_wire *p=&desk.panel;
    p->version=PANEL159_ABI;p->kind=IDE240;p->op=op;p->a=a;p->b=b;
    if(panel_entry159(p)){stopping=1;return;}
    if(desk.run.action){
        if(desk.run.action<=RUN_STOP||desk.run.action==RUN_ABORT263||desk.run.action==RUN_LOG285||desk.run.action==RUN_PAGE293){
            runPending=(byte)desk.run.action;
            return;
        }
        desk.run.failed=1;
        p->op=MDI_REPLY;
        if(panel_entry159(p)){stopping=1;return;}
    }
    if(p->mode==1)hidden=1;
    if(p->mode!=2)redraw=1;
}
static void login278(void)
{
    event278(0,0,0);
    event278(1,800,570);
    cal_reset168();
    activity=tick;
    mods=capsLock=0;
    full=redraw=1;
}
static void fill278(unsigned x,unsigned y,unsigned w,unsigned h,pixel c)
{
    if(x>=800||y>=600||w>800-x||h>600-y)return;
    for(unsigned j=0;j<h;++j){
        pixel *line=screen+(y+j)*800+x;
        for(unsigned i=0;i<w;++i)line[i]=c;
    }
}
static void label283(unsigned,unsigned,unsigned,const char *,pixel,int);
static void label278(unsigned x,unsigned y,unsigned w,const char *s,pixel c,int bold)
{
    if(y>584||x>=800)return;
    label283(x,y,w,s,c,bold);
    for(;*s && w>=5 && x<=792;s++,x+=8,w=w>8?w-8:0){
        const byte *bits=latin278[(byte)*s];
        for(unsigned j=0;j<16;++j){
            unsigned row=bits[j];
            if(bold)row|=row>>1;
            for(unsigned i=0;i<8&&i<w;++i)
                if(row&(128>>i))screen[(y+j)*800+x+i]=c;
        }
    }
}
static void frame278(unsigned x,unsigned y,unsigned w,unsigned h,pixel c,int sunken)
{
    fill278(x,y,w,h,c);
    if(w<2||h<2)return;
    pixel a=sunken?0x4208:0xffff,b=sunken?0xffff:0x4208;
    fill278(x,y,w,1,a);fill278(x,y,1,h,a);
    fill278(x+w-1,y,1,h,b);fill278(x,y+h-1,w,1,b);
}
static const char calcKeys[]="789/456*123-0.=+";
static void paint278(void)
{
    const pixel white=65535, navy=16, face=0xc618;
    fill278(0,0,800,600,0x0410);
    if(!account){
        frame278(182,186,436,228,face,0);
        fill278(185,189,430,23,navy);
        label278(193,192,400,"ReactOS DE   |   Remote Desktop",white,1);
        label278(209,235,385,"Persoenlicher Zugangscode (18 Ziffern)",0,0);
        frame278(209,263,380,34,white,1);
        for(unsigned i=0;i<usedCode;i++)fill278(223+19*i,278,7,7,navy);
        label278(209,315,375,loginError?"Zugang verweigert":"Eingabetaste zum Anmelden",loginError?0xb800:0,0);
        label278(209,362,380,"TLS 1.2    /    ReactOS DE    /    Project 278",navy,0);
        return;
    }
    if(!hidden){
        frame278(0,0,800,570,face,0);
        fill278(3,3,794,19,navy);
        label278(10,4,700,"dBASE Project Manager",white,1);
        frame278(773,4,21,17,face,0);fill278(778,16,11,2,0);
        desk.text[MDI_TEXT-1]=0;
        for(unsigned i=0;i<desk.count&&i<MDI_COMMANDS;i++){
            draw240 d=desk.items[i];
            if(d.x+d.w>800||d.y+d.h>570)continue;
            if(d.style==1||d.style==2)frame278(d.x,d.y,d.w,d.h,d.color,d.style==2);
            else if(d.style<4)fill278(d.x,d.y,d.w,d.h,d.color);
            else{
                unsigned off=(d.style&0x3fff)-4u;
                if(off<MDI_TEXT && off<desk.used)
                    label278(d.x,d.y,d.w,desk.text+off,d.color,d.style&0x8000);
            }
        }
    }else{
        label278(28,33,420,"ReactOS DE  |  Remote Desktop",white,1);
        label278(28,61,420,"Projekt ueber die Taskleiste wiederherstellen",white,0);
    }
    if(tool){
        panel159_wire view={0};
        cal_view168(&view);
        frame278(273,125,254,291,face,0);
        fill278(276,128,248,23,navy);label278(285,131,230,"Calculator",white,1);
        label278(502,131,18,"X",white,1);
        frame278(287,161,226,32,white,1);
        label278(295,168,210,view.lines[0],0,0);
        for(unsigned i=0;i<16;i++){
            unsigned x=287+57*(i%4),y=202+40*(i/4);
            char name[]={calcKeys[i],0};
            frame278(x,y,55,38,face,0);label278(x+23,y+10,20,name,0,1);
        }
        frame278(287,363,226,40,face,0);label278(374,374,60,"Clear",0,0);
    }
    fill278(0,570,800,30,face);
    frame278(4,573,206,24,face,!hidden&&!tool);
    label278(14,576,188,"Project Manager",0,1);
    frame278(215,573,136,24,face,tool);label278(223,576,126,"Calculator",0,0);
    /* The private desktop is already authenticated. Only display its
     * connection status here. Global controls belong to the local console. */
    frame278(372,573,60,24,face,1);
    fill278(378,578,17,12,0);
    fill278(379,579,15,10,white);
    fill278(380,580,13,8,0x025f);
    fill278(385,590,3,2,0);
    fill278(382,592,9,1,0);
    label278(400,577,26,"RDP",navy,1);
    char id[]="ReactOS DE   |   User 00";
    id[22]=(char)('0'+account/10);id[23]=(char)('0'+account%10);
    label278(445,577,210,id,navy,0);
    frame278(680,573,116,24,face,0);label278(696,576,96,"Abmelden",0,0);
}
static void pointer278(unsigned flags,unsigned x,unsigned y)
{
    if(!account||x>=800||y>=600)return;
    activity=tick;
    unsigned pt=x|(y<<16),down=flags&0x8000;
    if(leftDown && !(flags&0x8000) && (flags&0x1000)){
        leftDown=0;event278(MDI_UP,pt,tick);return;
    }
    if(leftDown){if(flags&0x800)event278(MDI_MOVE,pt,tick);return;}
    if((flags&0x1000)&&down){
        if(y>=570){
            if(x<212){if(tool)hidden=0;else hidden=!hidden;tool=0;}
            else if(x<352)tool=!tool;
            else if(x>=680)stopping=1;
            redraw=1;return;
        }
        if(tool){
            if(x>=493&&y>=125&&y<=155)tool=0;
            else if(x>=287&&x<515&&y>=202&&y<362)
                cal_input168(calcKeys[(y-202)/40*4+(x-287)/57]);
            else if(x>=287&&x<514&&y>=363&&y<404)cal_reset168();
            else if(x<273||x>527||y<125||y>416)tool=0;
            redraw=1;return;
        }
        if(x>=770&&y<=22){hidden=1;redraw=1;return;}
        if(!hidden){leftDown=1;event278(MDI_DOWN,pt,tick);}
    }else if(!tool&&!hidden){
        if(flags&0x200)event278(MDI_WHEEL,(flags&0x100)?~0u:1u,pt);
        else if((flags&0x2000)&&down)event278(MDI_DOWN,pt,~0u);
        else if((flags&0x800)&&pt!=lastPoint)event278(MDI_MOVE,pt,tick);
    }
    lastPoint=pt;
}
static void verify278(void)
{
    sha25675 hash;
    byte result[32];
    sha256_init75(&hash);
    sha256_update75(&hash,salt278,sizeof salt278);
    sha256_update75(&hash,code,sizeof code);
    sha256_final75(&hash,result);
    for(unsigned i=0;i<sizeof codes278/32;++i){
        unsigned diff=0;
        for(unsigned j=0;j<32;++j)diff|=result[j]^codes278[i*32+j];
        if(!diff&&usedCode==sizeof code)claim=i+1;
    }
    memset(code,0,sizeof code);
    usedCode=0;
    if(!claim){loginError=1;if(++attempts>=3)stopping=1;}
}
static void key278(unsigned sc,int ext,int down)
{
    static const char normal[]="\0\0331234567890-\075\b\tqwertzuiop\201+\r\0asdfghjkl\224\204^\0#yxcvbnm,.-\0*\0 ";
    static const char shift[]="\0\033!\"#$%&/()=?\140\b\tQWERTZUIOP\232*\r\0ASDFGHJKL\231\216\370\0'YXCVBNM;:_\0*\0 ";
    if(sc>=128||claim)return;
    if(sc==42||sc==54||sc==29||sc==56){
        unsigned mask=sc==29?32:sc==56?16:8;
        if(down)mods|=mask;else mods&=~mask;
        return;
    }
    if(!down)return;
    if(sc==58){capsLock^=1;return;}
    unsigned ch=sc<sizeof normal-1?(byte)(mods&8?shift[sc]:normal[sc]):0;
    if(!ext&&sc>=71&&sc<=83)ch=(byte)"789-456+1230."[sc-71];
    if(!account){
        if(sc==28)verify278();
        else if(sc==14&&usedCode)code[--usedCode]=0;
        else if(ch>='0'&&ch<='9'&&usedCode<sizeof code){
            code[usedCode++]=(char)ch;loginError=0;
        }
        redraw=1;return;
    }
    activity=tick;
    if((mods&16)&&sc==15){tool=!tool;redraw=1;return;}
    if(tool){
        if(sc==1)tool=0;
        else if(ch)cal_input168(ch);
        redraw=1;return;
    }
    if(hidden)return;
    if(capsLock&&((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')))ch^=32;
    if((mods&32)&&((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')))ch&=31;
    if(sc==86)ch=(mods&8)?'>':'<';
    event278(MDI_KEY,ch,sc|((mods|(ext?2:0))<<8));
}
#include "bitmap.h"
