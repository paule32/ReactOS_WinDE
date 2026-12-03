#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/userland/netapps/ftpsrv122.c"
#include "share122_fatmock.h"
static share122_config draft,loaded;
static char buf[SHARE122_CAP],old_ini[SHARE122_CAP],filebuf[128];
static unsigned pending_clients[2],nextsock[2],reject_count;
static int data_state=WS_ESTABLISHED;
static char sent[4096];static unsigned sent_len;
uint32_t RedeGetDate(void){return 0x5d83;}
uint32_t RedeNetCall(rede_net70*r){r->result=0;r->reserved[0]=N92_ACK0;r->reserved[1]=N92_ACK1;r->now=100;
 if(r->op==N70_INFO){r->mac[0]=0x52;return 0;}
 if(r->op==N105_ADAPTERS){rede_adapter105 a[2]={{0}};for(unsigned i=0;i<2;i++){a[i].index=i;a[i].status=N92_NIC_READY;a[i].state=3;a[i].ip=0x0a00020f+(i<<8);}memcpy(r->data,a,sizeof a);r->length=sizeof a;r->state=0;}
 else if(r->op==N70_TCP_LISTEN)r->handle|=0x101+(r->port%1024);else assert(0);return 0;}
int RedeSocketRelease(int h){(void)h;return 0;}
int RedeSocketAccept(int h,uint32_t*p,uint16_t*q){(void)q;unsigned a=((unsigned)h>>16)-1;assert(a<2);if(h==listeners[a].handle&&pending_clients[a]){pending_clients[a]--;*p=0x0a000202+(a<<8);return FTP117_TAG(a)|++nextsock[a];}return N70_AGAIN;}
int RedeSocketSend(int h,const void*p,uint32_t n){if(n>=3&&!memcmp(p,"421",3))reject_count++;if(h==0x100f0){assert(sent_len+n<sizeof sent);memcpy(sent+sent_len,p,n);sent_len+=n;sent[sent_len]=0;}return n;}
int RedeSocketRecv(int h,void*p,uint32_t n){(void)h;(void)p;(void)n;return N70_AGAIN;}
int RedeSocketStatus(int h){return h==0x100f0?data_state:WS_ESTABLISHED;}
int RedeSocketShutdown(int h){(void)h;data_state=WS_CLOSED;return 0;}
static void command(ftp117_session*s,const char*c,const char*expect){strcpy(s->line,c);command117(s);if(s->queued<strlen(expect)||memcmp(s->tx,expect,strlen(expect))){fprintf(stderr,"%s expected %s got %.*s\n",c,expect,(int)s->queued,s->tx);abort();}s->queued=0;}
static void record(share122_config*c,const char*name,const char*pass,int blocked){share122_user*u=&c->users[c->count++];memset(u,0,sizeof *u);u->id=c->next++;strcpy(u->user,name);strcpy(u->pass,pass);u->blocked=(unsigned)blocked;}
static void config_test(void){
 mock_init122();assert(load122(&draft,buf)==0&&draft.port==2121&&draft.next==2&&!strcmp(draft.root,"C:\\SHARE\\"));
 assert(!username122("has space")&&!username122("special_1")&&!username122("x/y")&&!username122(""));assert(username122("M\xfc" "ller"));
 char longname[34];memset(longname,'A',33);longname[33]=0;assert(!username122(longname));longname[32]=0;assert(username122(longname));
 uint8_t salt[16],hash[32],expected[32];for(unsigned i=0;i<16;i++)salt[i]=(uint8_t)i;derive122("password",salt,hash);assert(unhex122(expected,32,"8aa525562c683884f95cf311087c693c03164191c5e7e482cc004297bf813e10")&&!memcmp(hash,expected,32));
 record(&draft,"Alice"," alice pass ",0);strcpy(draft.users[0].first,"Alice");strcpy(draft.users[0].last,"Test Name");record(&draft,"M\xfc" "ller","geheim\xfc",0);record(&draft,"Blocked","blockedpass",1);
 assert(valid122(&draft));strcpy(draft.users[2].user,"ALICE");assert(!valid122(&draft));strcpy(draft.users[2].user,"Blocked");draft.users[2].pass[0]=0;assert(!valid122(&draft));strcpy(draft.users[2].pass,"blockedpass");
 assert(save122(&draft,buf));assert(mock_attr122(SHARE122_INI)&2);assert(mock_dir122("SHARE      /000001     ")&&mock_dir122("SHARE      /000002     ")&&mock_dir122("SHARE      /000003     ")&&mock_dir122("SHARE      /000004     "));
 assert(mock_read122(SHARE122_INI,old_ini,sizeof old_ini)>0);assert(strstr(old_ini,"[Public]\r\nID=000001\r\nReadOnly=1\r\nPath=C:\\SHARE\\000001\\")&&strstr(old_ini,"[User000002]")&&strstr(old_ini,"Path=C:\\SHARE\\000002\\")&&strstr(old_ini,"Blocked=1"));assert(!strstr(old_ini," alice pass ")&&!strstr(old_ini,"blockedpass")&&!strstr(old_ini,"Password="));
 assert(load122(&loaded,buf)==1&&loaded.count==3&&loaded.next==5&&loaded.users[0].sealed&&!loaded.users[0].pass[0]&&checkpass122(&loaded.users[0]," alice pass ")&&!checkpass122(&loaded.users[0],"alice pass"));assert(find122(&loaded,"M\xdc" "LLER")==1&&loaded.users[2].blocked);
 /* A failed open of an existing INI is not treated as a first boot. */
 mock_fail_next122(R54_OPEN);assert(load122(&loaded,buf)==-1);assert(load122(&loaded,buf)==1);
 /* Failed staged write leaves the old config intact and removes temp. */
 loaded.port=21;mock_fail_next122(R54_EXTEND);assert(!save122(&loaded,buf));assert(mock_read122(SHARE122_INI,buf,sizeof buf)>0&&!strcmp(buf,old_ini));assert(mock_attr122(SHARE122_TMP)<0);
 loaded.port=2121;strcpy(loaded.users[0].first,"Updated");assert(save122(&loaded,buf));assert(mock_attr122(SHARE122_INI)&2);assert(load122(&loaded,buf)==1&&!strcmp(loaded.users[0].first,"Updated"));
 /* Parser rejects tampered paths, duplicate keys and embedded controls. */
 strcpy(buf,old_ini);char*p=strstr(buf,"000002\\");assert(p);p[5]='3';assert(!decode122(&loaded,buf));
 strcpy(buf,old_ini);p=strstr(buf,"ReadOnly=1");p[9]='0';assert(!decode122(&loaded,buf));
 strcpy(buf,old_ini);p=strstr(buf,"NextID=5");assert(p);p[7]='2';assert(!decode122(&loaded,buf));
 puts("Stage122: INI, PBKDF2 vector, hidden attribute, default settings, malformed and unreadable config, staged save failure: OK");
}
static void login(ftp117_session*s,const char*user,const char*pass){char cmd[128];snprintf(cmd,sizeof cmd,"USER %s",user);command(s,cmd,"331");snprintf(cmd,sizeof cmd,"PASS %s",pass);command(s,cmd,"230");assert(s->auth);}
static void server_test(void){
 assert(mock_file122("SHARE      /000001     /PUB     TXT","public"));assert(mock_mkdir122("SHARE      /000001     /SUB        "));assert(mock_file122("SHARE      /000002     /OWN     TXT","alice"));assert(mock_mkdir122("SHARE      /000002     /SUB        "));assert(mock_file122("SHARE      /000003     /SECRET  TXT","muller"));
 rede_app70 req={0};req.op=APP70_START;strcpy(req.input,"/config");app_entry(&req);assert(req.status==APP70_BACKGROUND&&listeners[0].handle&&listeners[1].handle);assert(passive_base122()==2122);
 pending_clients[0]=pending_clients[1]=16;for(int i=0;i<16;i++)server_tick117();assert(active117()==32);for(unsigned i=0;i<32;i++)assert(clients[i].passport==2122+i);pending_clients[0]=1;server_tick117();assert(active117()==32&&reject_count==1);
 ftp117_session*a=&clients[0],*b=&clients[1],*c=&clients[2];command(a,"PWD","530");command(a,"OPTS UTF8 ON","200");login(a,"Alice"," alice pass ");login(b,"M\xc3\xbc" "ller","geheim\xc3\xbc");command(c,"USER Blocked","331");command(c,"PASS blockedpass","530");assert(!c->auth);command(c,"USER Unknown","331");command(c,"PASS password","530");assert(!c->auth);
 assert(!strcmp(a->home,"SHARE      /000002     ")&&!strcmp(b->home,"SHARE      /000003     "));command(a,"PWD","257 \"/\"");command(a,"CWD SUB","250");command(a,"PWD","257 \"/SUB\"");command(a,"CWD ../../..","250");assert(!strcmp(a->cwd,a->home));command(a,"CWD ../000003","550");command(a,"SIZE /../000003/SECRET.TXT","550");command(a,"SIZE C:\\SHARE\\000003\\SECRET.TXT","550");command(a,"RNFR /000003/SECRET.TXT","550");command(a,"DELE /../000003/SECRET.TXT","550");command(b,"SIZE /SECRET.TXT","213 6");
 command(a,"CWD /000001","250");command(a,"PWD","257 \"/000001\"");command(a,"SIZE PUB.TXT","213 6");command(a,"DELE PUB.TXT","550");command(a,"MKD NEW","550");command(a,"RMD SUB","550");command(a,"RNFR PUB.TXT","550");command(a,"TYPE I","200");a->data=0x100f0;command(a,"STOR PUB.TXT","550");command(a,"STOR /PUBLIC/NEW.TXT","550");command(a,"RETR PUB.TXT","150");sent_len=0;data_state=WS_ESTABLISHED;download117(a);download117(a);download117(a);assert(!strcmp(sent,"public")&&!a->transfer);a->queued=0;
 command(a,"CDUP","250");assert(!strcmp(a->cwd,a->home));command(a,"RNFR OWN.TXT","350");command(a,"RNTO /000001/MOVE.TXT","550");assert(mock_read122("SHARE      /000002     /OWN     TXT",filebuf,sizeof filebuf)==5&&!strcmp(filebuf,"alice"));command(a,"RNFR OWN.TXT","350");command(a,"RNTO RENAMED.TXT","250");assert(mock_read122("SHARE      /000002     /RENAMED TXT",filebuf,sizeof filebuf)==5);
 a->data=0x100f0;command(a,"NLST","150");sent_len=0;data_state=WS_ESTABLISHED;for(int i=0;i<10&&a->transfer;i++)download117(a);assert(strstr(sent,"000001\r\n")&&strstr(sent,"RENAMED.TXT\r\n")&&!strstr(sent,"000003")&&!strstr(sent,"SECRET"));a->queued=0;
 assert(mock_read122("SHARE      /000001     /PUB     TXT",filebuf,sizeof filebuf)==6&&!strcmp(filebuf,"public"));assert(mock_read122("SHARE      /000003     /SECRET  TXT",filebuf,sizeof filebuf)==6&&!strcmp(filebuf,"muller"));
 req.op=APP70_STATUS;app_entry(&req);assert(req.status==APP70_BACKGROUND);req.op=APP70_STOP;app_entry(&req);assert(req.status==APP70_DONE&&!active117());port=21;assert(passive_base122()==49152);port=65535;assert(passive_base122()==49152);
 puts("Stage122: actual FTP commands, 32 clients, 33rd rejected, per-user roots, UTF8 credentials, blocked account, public read-only, rename and stop: OK");
}
int main(void){config_test();server_test();return 0;}
