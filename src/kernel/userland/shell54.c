#include "shell54.h"
/* Only this supervisor component uses native FAT32 and format operations. */
#if defined(REDE_TEXTUI_MODULE) || defined(REDE_DOS_HOST)
#include "../../native/textui/format30.h"
#ifdef REDE_KMOD91
#include "../kmod/dispatch91.h"
/* Only stateless FAT operations cross the module boundary. Mutation and DOS
 * date handling remain in the existing driver until the full ABI is migrated. */
#define FAT_CALL91(name,member,args,params) static int name##91 args {const fat_service91*s=fat_dispatch91_acquire();if(!s)return member params;int rc=s->name params;fat_dispatch91_release();return rc;}
FAT_CALL91(mount,fat_mount,(fat32*f,void*c,sector_io r,sector_io w,u32 n),(f,c,r,w,n))
FAT_CALL91(open,fat_open,(fat32*f,const char*p,fatfile*out),(f,p,out))
FAT_CALL91(read,fat_read,(fatfile*f,void*b,u32 n,u32*d),(f,b,n,d))
FAT_CALL91(seek,fat_seek,(fatfile*f,u32 n),(f,n))
#undef FAT_CALL91
#define fat_mount mount91
#define fat_open open91
#define fat_read read91
#define fat_seek seek91
#endif
extern int fat_dos_attr(fat32*,const char*,u8,u8,u8*);
_Static_assert(sizeof(rede_request54)==304,"ABI size");
_Static_assert(sizeof(rede_dirent54)==20,"ABI dirent size");
_Static_assert(sizeof(rede_cd56)==544,"CD ABI size");
static int validpath(const char*p,int root){unsigned n=0;if(!*p)return root;for(;n<256&&p[n];n++){unsigned c=(ul8)p[n];if(n%12==11){if(c!='/')return 0;}else if(!(c==' '||c=='_'||c=='-'||(c>='0'&&c<='9')||(c>='A'&&c<='Z')))return 0;if(n%12==0&&c==' ')return 0;}return n<256&&n%12==11;}
static int probe(ul_shell54*s){ul32 n=0;if(!s->probe||!s->read||s->probe(s->disk,&n)||!n)return -1;s->capacity=n;return 0;}
static int mount(ul_shell54*s){ul8 b[512];s->mounted=0;s->format_pending=0;if(probe(s)||s->read(s->disk,0,b)||!fmt_equal(b+3,"REDE2026",8)||fmtget(b+67)!=0x52454445u||fmtget(b+28)||fmtget(b+32)!=s->capacity||fat_mount(&s->fs,s->disk,s->read,s->locked?0:s->write,s->capacity))return -1;s->mounted=1;return 0;}
static int format(ul_shell54*s,ul32 op){ul8 b[512];ul32 spc,spf;if(op==R54_FORMAT_CANCEL){s->format_pending=0;return 0;}if(op==R54_FORMAT_PREPARE){s->format_pending=0;if(!s->write||probe(s)||format_geometry(s->capacity,&spc,&spf)||s->read(s->disk,0,b)||!format_allowed(b))return -1;for(unsigned i=0;i<512;i++)s->format_sector[i]=b[i];s->format_capacity=s->capacity;s->format_pending=1;return 0;}
 if(!s->format_pending)return -1;
 s->format_pending=0;if(!s->write||probe(s)||s->capacity!=s->format_capacity||s->read(s->disk,0,b)||!fmt_same(b,s->format_sector))return -1;
 s->mounted=0;int rc=format_volume(s->disk,s->read,s->write,s->capacity);s->locked=rc!=0;return rc;}
typedef struct {rede_dirent54*data;ul32 skip,seen,count,cap;} listing54;
static void visit(void*c,const char*n,u8 a,u16 date,u32 size){listing54*l=c;if(l->seen++<l->skip||l->count>=l->cap)return;rede_dirent54*d=&l->data[l->count++];for(unsigned i=0;i<11;i++)d->name[i]=n[i];d->name[11]=0;d->attr=a;d->reserved=0;d->date=date;d->size=size;}
static int writable(ul_shell54*s,const char*p){u8 a;return s->fs.write&&!fat_dos_attr(&s->fs,p,0,0,&a)&&!(a&1);}
static int fileop(ul_shell54*s,ul_platform43*p,ul32 space,rede_request54*r){fatfile f;ul8 b[REDE54_IO],a=0;ul32 got=0;int rc=-1;
 if(r->op==R54_MOUNT)return *r->path?-1:mount(s);
 if(r->op>=R54_FORMAT_PREPARE&&r->op<=R54_FORMAT_CANCEL)return *r->path?-1:format(s,r->op);
 if(!s->mounted||s->format_pending)return -1;
 if(!validpath(r->path,r->op==R54_LIST||r->op==R54_DIR||r->op==R54_FREE))return -1;
 switch(r->op){
 case R54_OPEN:if(!fat_open(&s->fs,r->path,&f)){r->size=f.size;rc=0;}break;
 case R54_CREATE:if(s->fs.write){fat_dos_date(s->date?s->date(s->ui):0);if(!fat_create(&s->fs,r->path,&f)){r->size=f.size;rc=0;}}break;
 case R54_READ:case R54_WRITE:case R54_EXTEND:
  if(!r->length||r->length>sizeof b||!ul_user_range(p,space,r->buffer,r->length,r->op==R54_READ)||fat_open(&s->fs,r->path,&f)||fat_seek(&f,r->offset))break;
  if(r->op==R54_READ){rc=fat_read(&f,b,r->length,&got);if(!rc&&!ul_copy46(p,space,r->buffer,b,got,1))rc=-1;}
  else if(writable(s,r->path)&&ul_copy46(p,space,r->buffer,b,r->length,0)){if(r->op==R54_WRITE){if(r->length>f.size-f.pos)break;rc=fat_write(&f,b,r->length,&got);}else rc=fat_write_extend(&f,b,r->length,&got);}
  r->result=got;r->size=f.size;break;
 case R54_TRUNCATE:if(writable(s,r->path)&&!fat_open(&s->fs,r->path,&f)){rc=fat_truncate(&f,r->length);r->size=f.size;}break;
 case R54_LIST:{rede_dirent54 entries[REDE54_LIST];listing54 l={entries,r->offset,0,0,r->length};if(!r->length||r->length>REDE54_LIST||!ul_user_range(p,space,r->buffer,r->length*sizeof(*entries),1))break;rc=fat_dos_list(&s->fs,r->path,visit,&l);if(!rc&&!ul_copy46(p,space,r->buffer,entries,l.count*sizeof(*entries),1))rc=-1;r->result=l.count;break;}
 case R54_FREE:rc=fat_free_clusters(&s->fs,&r->result);break;
 case R54_DIR:rc=fat_dos_directory(&s->fs,r->path);break;
 case R54_MKDIR:if(s->fs.write){fat_dos_date(s->date?s->date(s->ui):0);rc=fat_mkdir(&s->fs,r->path);}break;
 case R54_RMDIR:if(writable(s,r->path))rc=fat_rmdir(&s->fs,r->path);break;
 case R54_DELETE:if(writable(s,r->path))rc=fat_delete(&s->fs,r->path);break;
 case R54_ATTR:if(!(r->flags&~0x2727u)){rc=fat_dos_attr(&s->fs,r->path,(u8)r->flags,(u8)(r->flags>>8),&a);r->attr=a;}break;
 default:break;
 }if(!s->fs.write&&s->write)s->locked=1;return rc;}
/* Read-only D: namespace, UTF-8 names independent of FAT short names. */
static int cd_path56(char*p){if((p[0]!='D'&&p[0]!='d')||p[1]!=':'||(p[2]!='/'&&p[2]!='\\'))return 0;for(unsigned i=2;i<256;i++){if(!p[i])return 1;if(p[i]=='\\')p[i]='/';}return 0;}
static ul32 cd_service56(ul_shell54*s,ul_platform43*p,ul32 space,ul32 a){
 rede_cd56 r;iso_node55 n;ul8 b[REDE54_IO];
 if(!s->cd||!ul_user_range(p,space,a,sizeof r,1)||!ul_copy46(p,space,a,&r,sizeof r,0)||r.version!=REDE54_ABI||!cd_path56(r.path)||!iso_lookup55(s->cd,r.path+2,&n))return REDE54_ERR;
 r.result=0;r.size=n.size;r.attr=1u|((n.flags&2)?16u:0u);r.name[0]=0;
 if(r.op==R56_READ){if((n.flags&2)||r.offset>n.size||r.length>sizeof b)return REDE54_ERR;ul32 len=n.size-r.offset;if(len>r.length)len=r.length;if(len&&(!ul_user_range(p,space,r.buffer,len,1)||!iso_read55(s->cd,&n,r.offset,b,len)||!ul_copy46(p,space,r.buffer,b,len,1)))return REDE54_ERR;r.result=len;}
 else if(r.op==R56_NEXT){iso_node55 entry;int rc=iso_next55(s->cd,&n,&r.offset,&entry,r.name);if(rc<0)return REDE54_ERR;r.result=(ul32)rc;if(rc){r.size=entry.size;r.attr=1u|((entry.flags&2)?16u:0u);}}
 else if(r.op!=R56_STAT)return REDE54_ERR;
 return ul_copy46(p,space,a,&r,sizeof r,1)?0:REDE54_ERR;
}
/* Dispatch removable requests independently of the internal ATA volume. */
static int usb_request69(ul_shell54*s,ul_platform43*p,ul32 space,rede_request54*r){
 char drive=r->path[0];if(drive>='e'&&drive<='z')drive-=32;
 r->capacity=r->spc=r->writable=0;
 if(drive<'E'||drive>'Z'||!s->usb_fs||!r->op||r->op>R54_USB_EJECT69||
    (r->op>=R54_FORMAT_PREPARE&&r->op<=R54_FORMAT_CANCEL))return -1;
 rede_request54 inner=*r;unsigned i;
 for(i=0;i<254;i++){inner.path[i]=r->path[i+2];if(!inner.path[i])break;}
 if(i==254||((r->op==R54_MOUNT||r->op==R54_USB_EJECT69)&&inner.path[0]))return -1;
 inner.flags&=0xffffu;
 if(r->op!=R54_ATTR&&inner.flags)return -1;
 ul32 generation=0;fat32*f=s->usb_fs(s->usb_ctx,drive,r->op==R54_MOUNT,&generation);
 if(!f||!generation||generation>65535u)return -1;
 if(r->op!=R54_MOUNT&&(r->flags>>REDE69_GENERATION_SHIFT)!=generation)return -1;
 if(r->op==R54_USB_EJECT69)return s->usb_eject?s->usb_eject(s->usb_ctx,drive,generation):-1;
 ul_shell54 v={0};v.fs=*f;v.mounted=1;v.capacity=f->total;v.date=s->date;v.ui=s->ui;
 int rc=r->op==R54_MOUNT?0:fileop(&v,p,space,&inner);
 f->write=v.fs.write;
 r->result=inner.result;r->size=inner.size;r->attr=inner.attr;
 r->flags=(generation<<REDE69_GENERATION_SHIFT)|inner.flags;
 r->capacity=v.capacity;r->spc=f->spc;r->writable=f->write!=0;
 return rc;
}
ul32 ul_shell_service54(void*ctx,ul_platform43*p,ul32 space,ul32 fn,ul32 a,ul32 b){ul_shell54*s=ctx;if(!s||!p)return REDE54_ERR;
 if(fn==REDE56_CD)return cd_service56(s,p,space,a);
 if(fn==REDE_APP70){rede_app70 r;if(!s->app_call70||space!=s->shell_space70||!ul_user_range(p,space,a,sizeof r,1)||!ul_copy46(p,space,a,&r,sizeof r,0)||r.version!=REDE_APP70_ABI||r.op<APP70_START||r.op>APP70_STOP)return REDE54_ERR;r.program[sizeof r.program-1]=0;r.input[sizeof r.input-1]=0;r.length=0;r.status=APP70_FAILED;r.prompt[0]=0;if(s->app_call70(s->app_ctx70,&r)||r.length>sizeof r.output||r.status<APP70_RUNNING||r.status>APP70_FAILED)return REDE54_ERR;r.prompt[sizeof r.prompt-1]=0;return ul_copy46(p,space,a,&r,sizeof r,1)?0:REDE54_ERR;}
 if(fn==REDE_NET70){rede_net70 r;if(!ul_user_range(p,space,a,sizeof r,1)||!ul_copy46(p,space,a,&r,sizeof r,0)||r.version!=REDE_NET70_ABI||r.op==N70_RESET||r.length>REDE_NET70_DATA)return REDE54_ERR;r.result=N70_ERROR;r.reserved[0]=r.reserved[1]=0;if(r.op==N70_DEVICE78){r.state=(s->mounted?1u:0u)|(s->mounted&&s->fs.write?2u:0u)|(s->cd?4u:0u)|(s->usb_fs?8u:0u);r.ip=s->capacity;r.peer=r.handle=r.length=0;if(s->usb_fs){ul32 generation=0;fat32*f=s->usb_fs(s->usb_ctx,'E',0,&generation);if(f){r.state|=16u|(f->write?32u:0u);r.peer=f->total;r.handle=generation;}}r.result=0;r.reserved[0]=N92_ACK0;r.reserved[1]=N92_ACK1;}else if(!s->net_call70||s->net_call70(&r))return REDE54_ERR;return ul_copy46(p,space,a,&r,sizeof r,1)?0:REDE54_ERR;}
 if(fn==REDE54_FS){rede_request54 r;if(!ul_user_range(p,space,a,sizeof r,1)||!ul_copy46(p,space,a,&r,sizeof r,0)||r.version!=REDE54_ABI)return REDE54_ERR;r.result=r.size=r.attr=0;int rc;if(r.path[0]&&r.path[1]==':')rc=usb_request69(s,p,space,&r);else{rc=fileop(s,p,space,&r);r.capacity=s->capacity;r.spc=s->mounted?s->fs.spc:0;r.writable=s->mounted&&s->fs.write!=0;}if(!ul_copy46(p,space,a,&r,sizeof r,1))return REDE54_ERR;return rc?REDE54_ERR:0;}
 if(fn==REDE54_PRESENT){ul16 frame[2000];if(!s->present||(b!=0xffffffffu&&b>=2000)||!ul_copy46(p,space,a,frame,sizeof frame,0))return REDE54_ERR;s->present(s->ui,frame,(int)b);return 0;}
 if(fn==REDE54_DATE)return s->date?s->date(s->ui):0;
 if(fn==REDE54_BEEP){if(s->beep)s->beep(s->ui);return 0;}
 return REDE54_ERR;}
#endif
/* SH54 header, count=3; entries are 12-byte packed name + offset,size,hash.
 * Validate exact order, exact coverage and content before any image mapping. */
static const char names54[3][12]={"SHELL32 EXE","KERNEL32DLL","TVISION DLL"};
static int equal54(const char*a,const char*b,ul32 n){for(ul32 i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static int name_equal54(const char*a,const char*b){while(*a&&*b&&*a==*b){a++;b++;}return *a==*b;}
static ul32 hash54(const ul8*p,ul32 n){ul32 h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
int ul_shell_bundle54(const ul8*b,ul32 cap){if(!b||cap<84||cap>UL_SHELL_BUNDLE_MAX||!equal54((const char*)b,"SH54",4)||ul_get32(b+8)!=3)return 0;ul32 total=ul_get32(b+4),end=84;if(total<84||total>cap)return 0;for(ul32 i=0;i<3;i++){const ul8*e=b+12+i*24;ul32 off=ul_get32(e+12),n=ul_get32(e+16);if(!equal54((const char*)e,names54[i],12)||off!=end||!n||off>total||n>total-off||hash54(b+off,n)!=ul_get32(e+20))return 0;end+=n;}return end==total;}
int ul_shell_image54(void*ctx,const char*path,const ul_backend*ops,ul8**out,ul32*n){const ul8*b=ctx;if(!out||!n)return 0;*out=0;*n=0;if(!path||!ops||!ops->alloc||!ul_shell_bundle54(b,UL_SHELL_BUNDLE_MAX))return 0;const char*prefix="DBASE      /";for(unsigned i=0;i<12;i++)if(!path[i]||path[i]!=prefix[i])return 0;path+=12;for(unsigned i=0;i<3;i++)if(name_equal54(path,names54[i])){const ul8*e=b+12+i*24;ul32 off=ul_get32(e+12),size=ul_get32(e+16);ul8*m=ops->alloc(ops->ctx,size);if(!m)return 0;for(ul32 j=0;j<size;j++)m[j]=b[off+j];*out=m;*n=size;return 1;}return 0;}
