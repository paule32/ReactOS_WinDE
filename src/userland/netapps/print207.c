/* Cooperative print transport: no blocking wait inside a ring-3 entry. */
#include "files.h"
#include "../printing/spool207.h"
#include "../printing/queue207.h"
#include "../printing/settings209.h"
static int sock,mode,phase,cd,raw,rich,spool_only;
static char deljob[12];
static unsigned size,off,used,sent,replyn,deadline,peer,port;
static char queue[33],path[256],line[256],reply[64],token[65];
static unsigned char block[512];
static int end(rede_app70 *r,const char *err){if(sock>0)RedeSocketRelease(sock);sock=phase=0;wipe70(token,sizeof token);wipe70(line,sizeof line);wipe70(block,sizeof block);return err?fail70(r,err):done70(r);}
static void cp(char *a,const char *b){while((*a++=*b++));}
static char *cat(char *a,const char *b){while(*b)*a++=*b++;*a=0;return a;}
static char *dec(char *a,unsigned n){char b[10];unsigned i=0;do{b[i++]=(char)('0'+n%10);n/=10;}while(n);while(i)*a++=b[--i];*a=0;return a;}
static int word(const char *s,unsigned max,unsigned min){return psword209(s,max+1,min);}
static int openfile(const char *name){unsigned n=len70(name);if(!n||n>=sizeof path)return 0;cd=up70(name[0])=='D'&&name[1]==':';
    if(cd){rede_cd56 q={0};q.version=REDE54_ABI;q.op=R56_STAT;cp(q.path,name);cp(path,name);if(RedeCdStat(&q)||(q.attr&16))return 0;size=q.size;}
    else{rede_request54 q;if(fs72(R54_MOUNT,"",0,0,0,&q))return 0;if(up70(name[0])=='C'&&name[1]==':'){if(!root72(name,path))return 0;}else if(!pack72(name,path))return 0;if(fs72(R54_OPEN,path,0,0,0,&q))return 0;size=q.size;}
    return size&&size<=PRINT207_MAX;}
static int readfile(unsigned pos,unsigned n){if(cd){rede_cd56 q={0};q.version=REDE54_ABI;q.op=R56_READ;q.offset=pos;q.length=n;q.buffer=(uint32_t)(uintptr_t)block;cp(q.path,path);return !RedeCdRead(&q)&&q.result==n;}
    rede_request54 q;return !fs72(R54_READ,path,pos,block,n,&q)&&q.result==n;}
static void data(const void *p,unsigned n){for(unsigned i=0;i<n;i++)block[i]=((const unsigned char*)p)[i];used=n;sent=0;}
static void text(const char *p){data(p,len70(p));}
static int connectprint(rede_app70 *r){sock=RedeSocketConnect(peer,(uint16_t)port,mode==2?721:0);if(sock<=0)return end(r,"Print connection failed");phase=1;deadline=now70()+3000;return 0;}
/* LPR control file (RFC 1179). Fixed safe filenames per connection. */
static const char control[]="Hreactos\nPreactos\nJReactOS-DE\nldfA001reactos\nUdfA001reactos\nNdocument\n";
static int step(rede_app70 *r){int n;unsigned now=now70();if(due70(now,deadline))return end(r,"Print timeout; outcome may be unknown, do not blindly retry");
    if(phase==1){int st=RedeSocketStatus(sock);if(st==WS_CONNECTING)return 0;if(st!=WS_ESTABLISHED)return end(r,"Print handshake failed");
        if(mode==0){char *p=cat(line,"RP1 ");p=cat(p,token);p=cat(p," ");p=cat(p,queue);p=cat(p,raw?" RAW ":rich?" RICH ":" TEXT ");p=dec(p,size);cat(p,"\n");text(line);wipe70(token,sizeof token);wipe70(line,sizeof line);phase=2;}
        else if(mode==2){line[0]=2;cat(cat(line+1,queue),"\n");text(line);phase=10;}else phase=3;
    }
    if(sent<used){n=RedeSocketSend(sock,block+sent,used-sent);if(n==N70_AGAIN)return 0;if(n<=0||(unsigned)n>used-sent)return end(r,"Print send failed; outcome may be unknown");sent+=(unsigned)n;deadline=now+3000;if(sent<used)return 0;used=sent=0;return 0;}
    if(phase==2)phase=3;
    if(phase==3||phase==16){if(off<size){unsigned z=size-off;if(z>sizeof block)z=sizeof block;if(!readfile(off,z))return end(r,"Print source read failed");used=z;sent=0;off+=z;return 0;}
        if(phase==16){block[0]=0;used=1;phase=17;return 0;}
        if(mode==0){phase=4;replyn=0;}else{n=RedeSocketShutdown(sock);if(n==N70_AGAIN)return 0;if(n<0)return end(r,"RAW shutdown failed; outcome unknown");phase=5;}}
    if(phase==4){n=RedeSocketRecv(sock,reply+replyn,1);if(n==N70_AGAIN)return 0;if(n<=0)return end(r,"No print-server acknowledgement; outcome unknown");if(reply[replyn++]=='\n'){reply[replyn]=0;if(replyn>4&&reply[0]=='O'&&reply[1]=='K'&&reply[2]==' '){out70(r,"Durably queued on Windows host: ");out70(r,reply);return end(r,0);}return end(r,"Print server rejected job");}if(replyn>=sizeof reply-1)return end(r,"Invalid print acknowledgement");return 0;}
    if(phase==5){int st=RedeSocketStatus(sock);if(st==WS_ERROR||st<0)return end(r,"RAW completion unknown");if(st==WS_FIN_WAIT2||st==WS_TIME_WAIT||st==WS_CLOSED){out70(r,"RAW stream sent; physical print not confirmed.\n");return end(r,0);}return 0;}
    if(phase==10||phase==11||phase==13||phase==15||phase==17){unsigned char ack;n=RedeSocketRecv(sock,&ack,1);if(n==N70_AGAIN)return 0;if(n!=1||ack)return end(r,"LPR server rejected job; outcome may be unknown");deadline=now+3000;
        if(phase==10){line[0]=2;char *p=dec(line+1,sizeof control-1);cat(p," cfA001reactos\n");text(line);phase=11;}
        else if(phase==11){data(control,sizeof control);phase=13;}
        else if(phase==13){line[0]=3;char *p=dec(line+1,size);cat(p," dfA001reactos\n");text(line);phase=15;}
        else if(phase==15)phase=16;
        else {out70(r,"LPR job acknowledged; physical print not confirmed.\n");return end(r,0);}return 0;}
    return 0;
}
int app_entry(rede_app70 *r){r->length=0;r->status=APP70_RUNNING;
    if(r->op==APP70_STOP){out70(r,"Cancelled; a submitted job may already be queued.\n");return end(r,0);}
    if(r->op==APP70_START){end(r,0);r->status=APP70_RUNNING;off=used=sent=0;spool_only=eq70(r->program,"SPOOLSV.EXE");
        if(eq70(r->program,"PRINTMGR.EXE")){
            char *tail,*cmd=token70(r->input,&tail);rede_request54 q;
            if(fs72(R54_MOUNT,"",0,0,0,&q))return end(r,"C: unavailable");
            (void)fs72(R54_MKDIR,"SPOOL      ",0,0,0,&q);
            if(eq70(cmd,"DELETE")){if(!pack72(tail,deljob)||!queue_job207(deljob))return end(r,"Specify a Pnnnnnnn.TXT or .PRN or .RPT job");phase=21;prompt70(r,"Delete job? YES/NO:",0);return 0;}
            if(*cmd&&!eq70(cmd,"LIST"))return end(r,"PRINTMGR [LIST|DELETE filename]");off=0;phase=20;out70(r,"Local completed spool files:\n");return 0;
        }
        char *a,*b,*c,*d,*e; a=token70(r->input,&b);b=token70(b,&c);
        if(!*a||eq70(a,"/?")){out70(r,"PRINT AUTO file\nPRINT RICH file\nPRINT BRIDGERICH ip queue file\nPRINT BRIDGE ip queue file\nPRINT BRIDGERAW ip queue file\nPRINT RAW ip file\nPRINT LPR ip queue file\nConfigure bridge in Print Manager; no token prompt.\n");return done70(r);}
        int automatic=eq70(a,"AUTO")||eq70(a,"RICH");rich=eq70(a,"RICH")||eq70(a,"BRIDGERICH");
        mode=eq70(a,"RAW")?1:eq70(a,"LPR")?2:0;raw=eq70(a,"BRIDGERAW");if(mode==0&&!raw&&!rich&&!automatic&&!eq70(a,"BRIDGE"))return end(r,"Unknown print protocol");
        print_settings209 cfg;
        if(automatic){d=b;e=c;unsigned z=len70(d);raw=!rich&&z>=4&&eq70(d+z-4,".PRN");if(z>=4&&eq70(d+z-4,".RPT"))rich=1;}
        else{
            if(!parse_ip70(b,&peer))return end(r,"Numeric IPv4 required");port=mode==1?9100:mode==2?515:9200;
            if(mode==1){d=token70(c,&e);queue[0]=0;}else{c=token70(c,&d);if(!word(c,32,1))return end(r,"Invalid queue alias");cp(queue,c);d=token70(d,&e);}
        }
        if(!mode){uint32_t configured;
            if(!psregistry209(&cfg,0)||!psvalid209(&cfg)||!parse_ip70(cfg.server,&configured))return end(r,"Print settings unavailable; configure Print Manager first");
            if(!automatic&&(peer!=configured||!eq70(queue,cfg.queue))){wipe70(&cfg,sizeof cfg);return end(r,"Bridge destination differs from saved Print Manager settings");}
            peer=configured;port=psport209(cfg.port);cp(queue,cfg.queue);cp(token,cfg.token);wipe70(&cfg,sizeof cfg);
        }
        if(*e||!*d)return end(r,"Invalid file argument");if(spool_only&&(len70(d)<10||!(up70(d[0])=='C'&&d[1]==':'&&d[2]=='\\'&&up70(d[3])=='S'&&up70(d[4])=='P'&&up70(d[5])=='O'&&up70(d[6])=='O'&&up70(d[7])=='L'&&d[8]=='\\')))return end(r,"Use C:\\SPOOL\\filename");
        if(spool_only){char packed[12];if(!pack72(d+9,packed)||!queue_job207(packed))return end(r,"Only complete SPOOL jobs may be sent");if(mode==0&&(raw!=(packed[8]=='P')||rich!=(packed[8]=='R')))return end(r,"Use BRIDGE for TXT, BRIDGERAW for PRN, RICH for RPT");if(mode&&packed[8]!='P')return end(r,"RAW/LPR require a printer-ready PRN job");}
        if(!openfile(d))return end(r,"Cannot read print file (1 MiB max)");return connectprint(r);
    }
    if(phase==21){if(r->op!=APP70_INPUT){prompt70(r,"Delete job? YES/NO:",0);return 0;}if(!eq70(r->input,"YES"))return end(r,0);if(!queue_delete207(deljob))return end(r,"Delete failed");out70(r,"Deleted local job.\n");return end(r,0);}
    if(phase==20){rede_dirent54 e[8];unsigned n;if(queue_list207(off,e,8,&n)||n>8)return end(r,"Spool list failed");for(unsigned i=0;i<n;i++)if(!(e[i].attr&16)&&queue_job207(e[i].name)){char name[16];unpack72(e[i].name,name);out70(r,name);out70(r,"  ");num70(r,e[i].size);out70(r," bytes\n");}off+=n;if(n<8)return end(r,0);return 0;}
    if(!phase)return done70(r);return step(r);
}
