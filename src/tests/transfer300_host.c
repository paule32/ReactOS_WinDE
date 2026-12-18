#define main old69_main
#include "usb69_host.c"
#undef main
#include "../native/textui/format.h"
#include "../userland/shell32/transfer300.h"
static unsigned char carrier[131072][512];
static int cr(void *c,u32 l,void *b){(void)c;if(l>=131072)return -1;memcpy(b,carrier[l],512);return 0;}
static int cw(void *c,u32 l,void *b){(void)c;if(l>=131072)return -1;memcpy(carrier[l],b,512);return 0;}
static int cp(void *c,ul32 *n){(void)c;*n=131072;return 0;}
static int request(rede_transfer300 *w){rede_request54 r;op(&r,R54_TRANSFER300,"",0);r.buffer=buf;r.length=sizeof *w;assert(ul_copy46(&platform,space,buf,w,sizeof *w,1));int rc=call(&r);if(!rc)assert(ul_copy46(&platform,space,buf,w,sizeof *w,0));return !rc;}
static unsigned add(unsigned kind,const char *from,const char *to,unsigned size,int dir){rede_transfer300 w={.version=TM300_ABI,.command=TM300_SUBMIT,.operation=kind,.source_drive='C',.target_drive='E',.target_generation=1,.size=size,.directory=dir};strcpy(w.from,from);strcpy(w.to,to);return request(&w)?w.id:0;}
static rede_transfer300 ctrl(unsigned id,unsigned cmd){rede_transfer300 w={.version=TM300_ABI,.command=cmd,.id=id};assert(request(&w));return w;}
static void tick(void){ul_transfer_tick300(&service,&platform);}
static void drain(void){for(unsigned i=0;ul_transfer_busy300(&service);i++){assert(i<1000);tick();}}
static void newspace(void){static ul8 zero[49152];assert(backend.create(backend.ctx,&space));assert(backend.map(backend.ctx,space,req,zero,sizeof zero,0xc0000000));}
static unsigned amiga_steps;
static int amiga(void *ctx,unsigned op,const char *arg,rede_transfer300 *w){(void)ctx;if(op==1){assert(arg&&!strcmp(arg,"test"));amiga_steps=1;return 0;}if(op==3)return 1;assert(op==2);w->bytes_lo=123;return ++amiga_steps>=3;}
int main(void){
 setup(0);setup(1);media=0;usb_media69 manager;usb_host69 host={0,start,online,stop};usb_media_init69(&manager,&host);
 service.usb_ctx=&manager;service.usb_fs=usb_media_lookup69;service.usb_eject=usb_media_eject69;service.probe=cp;service.read=cr;service.write=cw;
 assert(!format_volume(0,cr,cw,131072));assert(ul_platform_backend(&platform,&backend));newspace();
 rede_request54 r;op(&r,R54_MOUNT,"",0);assert(!call(&r));op(&r,R54_MOUNT,"E:",0);assert(!call(&r));
 static unsigned char large[70000],result[70000];for(unsigned i=0;i<sizeof large;i++)large[i]=i%251;
 fatfile f;u32 got;assert(!fat_create(&service.fs,"LARGE   BIN",&f));assert(!fat_write_extend(&f,large,sizeof large,&got)&&got==sizeof large);
 unsigned a=add(TM300_COPY,"LARGE   BIN","ONE     BIN",sizeof large,0),b=add(TM300_COPY,"LARGE   BIN","TWO     BIN",sizeof large,0);assert(a&&b>a);
 assert(ctrl(a,TM300_QUERY).state==TM300_QUEUED);assert(ctrl(b,TM300_QUERY).state==TM300_QUEUED);
 backend.destroy(backend.ctx,space);newspace();tick();tick();rede_transfer300 w=ctrl(a,TM300_QUERY);assert(w.state==TM300_RUNNING&&w.bytes_lo>0);
 op(&r,R54_DELETE,"LARGE   BIN",0);assert(call(&r));assert(ctrl(a,TM300_PAUSE).state==TM300_PAUSED);for(unsigned i=0;i<5;i++)tick();assert(ctrl(a,TM300_QUERY).bytes_lo==w.bytes_lo&&ctrl(b,TM300_QUERY).state==TM300_QUEUED);
 assert(ctrl(a,TM300_RESUME).state==TM300_RUNNING);drain();assert(ctrl(a,TM300_QUERY).state==TM300_DONE&&ctrl(b,TM300_QUERY).state==TM300_DONE);
 ul32 gen=0;fat32 *u=usb_media_lookup69(&manager,'E',0,&gen);assert(u&&gen==1);assert(!fat_open(u,"ONE     BIN",&f)&&!fat_read(&f,result,sizeof result,&got)&&got==sizeof result&&!memcmp(result,large,sizeof large));
 unsigned c=add(TM300_COPY,"LARGE   BIN","CANCEL  BIN",sizeof large,0);assert(c);tick();tick();assert(ctrl(c,TM300_CANCEL).state==TM300_CLEANING);drain();assert(ctrl(c,TM300_QUERY).state==TM300_CANCELLED&&fat_open(u,"CANCEL  BIN",&f));
 unsigned d=add(TM300_COPY,"LARGE   BIN","ONE     BIN",sizeof large,0);assert(d);drain();assert(ctrl(d,TM300_QUERY).state==TM300_ERROR);
 service.transfer_amiga300=amiga;unsigned e=ul_transfer_amiga_enqueue300(&service,&platform,"test");assert(e);tick();assert(ctrl(e,TM300_PAUSE).state==TM300_PAUSED);tick();assert(amiga_steps==1);ctrl(e,TM300_RESUME);drain();assert(ctrl(e,TM300_QUERY).state==TM300_DONE&&ctrl(e,TM300_QUERY).bytes_lo==123);
 assert(!fat_mkdir(&service.fs,"TREE       ")&&!fat_mkdir(&service.fs,"TREE       /EMPTY      "));
 assert(!fat_create(&service.fs,"TREE       /DATA    BIN",&f));assert(!fat_write_extend(&f,large,sizeof large,&got)&&got==sizeof large);
 unsigned m=add(TM300_MOVE,"TREE       ","TREE       ",0,1);assert(m);drain();assert(ctrl(m,TM300_QUERY).state==TM300_DONE&&fat_dos_directory(&service.fs,"TREE       ")&&!fat_dos_directory(u,"TREE       /EMPTY      "));
 assert(!fat_open(u,"TREE       /DATA    BIN",&f)&&!fat_read(&f,result,sizeof result,&got)&&got==sizeof result&&!memcmp(result,large,sizeof large));
 rede_transfer300 del={.version=TM300_ABI,.command=TM300_SUBMIT,.operation=TM300_DELETE,.source_drive='E',.source_generation=1,.directory=1};strcpy(del.from,"TREE       ");assert(request(&del));drain();assert(ctrl(del.id,TM300_QUERY).state==TM300_DONE&&fat_dos_directory(u,"TREE       "));
 unsigned ids[TM300_SLOTS];for(unsigned i=0;i<TM300_SLOTS;i++){ids[i]=add(TM300_COPY,"LARGE   BIN","STALE   BIN",sizeof large,0);assert(ids[i]);}assert(!add(TM300_COPY,"LARGE   BIN","STALE   BIN",sizeof large,0));
 for(unsigned i=1;i<TM300_SLOTS;i++)assert(ctrl(ids[i],TM300_CANCEL).state==TM300_CANCELLED);
 media=-1;usb_media_poll69(&manager);media=1;usb_media_poll69(&manager);drain();assert(ctrl(ids[0],TM300_QUERY).state==TM300_ERROR&&!writes[1]);
 ul_transfer_drop300(&service,&platform);backend.destroy(backend.ctx,space);puts("TRANSFER300 FIFO, process lifetime, pause/resume, cancel cleanup, source guard, byte verification, queue limit, stale USB, Amiga scheduling OK");return 0;
}
