#define main old69_main
#include "usb69_host.c"
#undef main
#include "../native/textui/format.h"
#include "../userland/shell32/nc296.h"
static unsigned char carrier[131072][512];
static int cr(void *c,u32 l,void *b){(void)c;if(l>=131072)return -1;memcpy(b,carrier[l],512);return 0;}
static int cw(void *c,u32 l,void *b){(void)c;if(l>=131072)return -1;memcpy(carrier[l],b,512);return 0;}
static int cp(void *c,ul32 *n){(void)c;*n=131072;return 0;}
uint32_t RedeFsCall(rede_request54 *r){
 rede_request54 q=*r;unsigned n=0,output=0;
 if(q.op==R54_LIST){n=q.length*sizeof(rede_dirent54);output=1;}
 if(q.op==R54_READ){n=q.length;output=1;}
 if(q.op==R54_EXTEND||q.op==R54_WRITE||q.op==R54_RENAME117||q.op==R54_RENAME_DIR130)n=q.length;
 void *host=(void *)(uintptr_t)q.buffer;
 if(n){assert(n<=REDE298_IO);q.buffer=buf;if(!output)assert(ul_copy46(&platform,space,buf,host,n,1));}
 unsigned rc=call(&q);if(!rc&&n&&output){unsigned bytes=q.op==R54_LIST?q.result*sizeof(rede_dirent54):q.result;assert(bytes<=n&&ul_copy46(&platform,space,buf,host,bytes,0));}
 *r=q;return rc;
}
uint32_t RedeCdStat(rede_cd56 *r){(void)r;return 1;}
uint32_t RedeCdNext(rede_cd56 *r){r->result=0;return 0;}
uint32_t RedeCdRead(rede_cd56 *r){(void)r;return 1;}
static nc_state296 s;
static void key(unsigned scan,unsigned ch){nc_key296(&s,scan,ch,80,25);for(unsigned i=0;nc_job298.active;i++){assert(i<10000);nc_tick298(&s);}}
static void select_file(const char *n){nc_pane296 *p=&s.p[s.side];for(unsigned i=0;i<p->count;i++)if(!strcmp(p->item[i].name,n)){p->sel=i;return;}assert(0);}
static void putc297(void *c,unsigned x,unsigned y,char ch,unsigned a){(void)c;(void)x;(void)y;(void)ch;(void)a;}
int main(void){
 assert(nc_command296("NC32",2));setup(0);setup(1);media=0;usb_media69 manager;usb_host69 host={0,start,online,stop};usb_media_init69(&manager,&host);
 service.usb_ctx=&manager;service.usb_fs=usb_media_lookup69;service.usb_eject=usb_media_eject69;service.probe=cp;service.read=cr;service.write=cw;
 assert(!format_volume(0,cr,cw,131072));assert(ul_platform_backend(&platform,&backend)&&backend.create(backend.ctx,&space));
 static ul8 zero[49152];assert(backend.map(backend.ctx,space,req,zero,sizeof zero,0xc0000000));
 nc_start296(&s,"","D:/",'C');fatfile f;assert(!fat_create(&service.fs,"TEST    BIN",&f));static unsigned char data[6000],out[6000];for(unsigned i=0;i<sizeof data;i++)data[i]=i%251;u32 got;
 assert(!fat_write_extend(&f,data,sizeof data,&got)&&got==sizeof data);key(0x3c,0);key(0,9);key(0,'E');assert(s.p[1].generation==1&&s.p[1].writable);key(0,9);select_file("TEST    BIN");key(0x3f,0);key(0,13);assert(!strcmp(s.notice,"Operation completed"));
 key(0x3f,0);key(0,13);assert(strstr(s.notice,"Failed"));key(0,9);select_file("TEST    BIN");key(0x3e,0);for(const char *t="NEW.BIN";*t;t++)key(0,*t);key(0,13);assert(!strcmp(s.notice,"Operation completed"));
 select_file("NEW     BIN");key(0x3d,0);nc_draw296(&s,80,25,putc297,0);assert(s.view_valid);key(0x3d,0);
 key(0x40,0);key(0,13);assert(!strcmp(s.notice,"Operation completed"));assert(!fat_open(&service.fs,"NEW     BIN",&f)&&f.size==sizeof data&&!fat_read(&f,out,sizeof out,&got)&&got==sizeof out&&!memcmp(data,out,sizeof data));
 key(0,9);select_file("NEW     BIN");key(0x42,0);key(1,27);assert(!fat_open(&service.fs,"NEW     BIN",&f));key(0x42,0);key(0,13);assert(fat_open(&service.fs,"NEW     BIN",&f));
 /* Recursive transfers and interruption on actual FAT/USB services. */
 nc_pane296 *c=&s.p[0],*u=&s.p[1];assert(c->drive=='C'&&u->drive=='E');
 assert(tm_op298(c,R54_MKDIR,"TREE       ")&&tm_op298(c,R54_MKDIR,"TREE       /NEST       ")&&tm_op298(c,R54_MKDIR,"TREE       /EMPTY      "));
 assert(!fat_create(&service.fs,"TREE       /NEST       /LARGE   BIN",&f));
 static unsigned char large[70000],result[70000];for(unsigned i=0;i<sizeof large;i++)large[i]=i%251;
 assert(!fat_write_extend(&f,large,sizeof large,&got)&&got==sizeof large);
 assert(tm_start298(&nc_job298,c,u,"TREE       ","TREE       ",0,1,0));
 for(unsigned i=0;nc_job298.active;i++){assert(i<1000);tm_step298(&nc_job298);}assert(nc_job298.result==TM298_OK&&nc_job298.progress.bytes==sizeof large&&nc_job298.progress.dirs==3);
 for(unsigned i=0;i<sizeof large;i+=TM298_CHUNK){unsigned n=sizeof large-i;if(n>TM298_CHUNK)n=TM298_CHUNK;assert(nc_readfile297(u,"TREE       /NEST       /LARGE   BIN",i,result+i,n));}assert(!memcmp(large,result,sizeof large));
 assert(tm_start298(&nc_job298,c,u,"TREE       ","CANCEL     ",0,1,0));
 for(unsigned i=0;!nc_job298.progress.bytes;i++){assert(nc_job298.active&&i<100);tm_step298(&nc_job298);}
 char temp[256];strcpy(temp,nc_job298.temp);tm_cancel298(&nc_job298);for(unsigned i=0;nc_job298.active;i++){assert(i<100);tm_step298(&nc_job298);}
 assert(nc_job298.result==TM298_CANCELLED&&!tm_exists298(u,temp)&&!tm_exists298(u,"CANCEL     "));
 assert(!tm_start298(&nc_job298,c,c,"TREE       ","TREE       /SUB        ",0,1,0));
 assert(tm_delete_start298(&nc_job298,u,"TREE       "));for(unsigned i=0;nc_job298.active;i++){assert(i<100);tm_step298(&nc_job298);}assert(nc_job298.result==TM298_OK&&!tm_exists298(u,"TREE       "));
 puts("NC298 recursive tree, 32 KiB verified transfer, cancel cleanup, self-copy guard and recursive delete OK");
 media=-1;usb_media_poll69(&manager);media=1;key(0,9);key(0x3c,0);assert(s.p[1].error&&s.p[1].generation==1);key(0,'E');assert(!s.p[1].writable&&s.p[1].generation==2);assert(!writes[1]);
 puts("NC297 actual FAT32/USB service copy, no-overwrite, rename, viewer, move, cancel/delete, stale generation and read-only OK");return 0;
}
