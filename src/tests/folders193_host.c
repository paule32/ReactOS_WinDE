/* Exercise the exact graphical PE document code with a fake heap and file
 * service. This does not execute the PE in Ring 3 or the real ATA driver. */
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define REDE_LEGACY_FILE_PICKER_TEST
#include "../userland/win32/editor159.c"
static int deny_alloc, deny_mount, readonly_mount, deny_mkdir;
static unsigned mounts, iso_calls;

void *GetProcessHeap(void)
{
    return (void *)1;
}
void *HeapAlloc(void *h, u32 flags, u32 n)
{
    (void)h;
    (void)flags;
    return deny_alloc ? 0 : malloc(n);
}
void *HeapReAlloc(void *h, u32 flags, void *p, u32 n)
{
    (void)h;
    (void)flags;
    return deny_alloc ? 0 : realloc(p, n);
}
int HeapFree(void *h, u32 flags, void *p)
{
    (void)h;
    (void)flags;
    free(p);
    return 1;
}
static char *clip;
static u32 clip_n;
u32 RedeClipboardSize(void)
{
    return clip_n;
}
int RedeClipboardSet(const void *p, u32 n)
{
    free(clip);
    clip = malloc(n);
    if (!clip)
        return 0;
    memcpy(clip, p, n);
    clip_n = n;
    return 1;
}
int RedeClipboardGet(void *p, u32 n)
{
    if (n != clip_n)
        return 0;
    memcpy(p, clip, n);
    return 1;
}
static int marker(void *c, u32 l, void *p)
{
    (void)c;
    (void)l;
    (void)p;
    return 0;
}
static u32 mount_code196 = D115_PROBE;
u32 shell_mount_error115(void) { return deny_mount ? mount_code196 : D115_OK; }
int shell_mount54(fat32 *f, u32 *c)
{
    mounts++;
    if (deny_mount) return -1;
    f->write = readonly_mount ? 0 : marker;
    f->fat = 0;
    *c = 0;
    return 0;
}
int shell_mount_drive69(fat32 *f, u32 *c, char d)
{
    if (d != 'E')
        return -1;
    mounts++;
    f->write = marker;
    f->fat = 7;
    *c = 0;
    return 0;
}
u32 RedeCdStat(rede_cd56 *r)
{
    if (!strcmp(r->path, "D:/"))
    {
        r->attr = 16;
        return 0;
    }
    if (!strcmp(r->path, "D:/README.TXT"))
    {
        r->attr = 0;
        r->size = 5;
        return 0;
    }
    return REDE54_ERR;
}
u32 RedeCdRead(rede_cd56 *r)
{
    assert(!strcmp(r->path, "D:/README.TXT") && r->length == 5);
    memcpy((void *)(uintptr_t)r->buffer, "Hello", 5);
    r->result = 5;
    return 0;
}
u32 RedeCdNext(rede_cd56 *r)
{
    iso_calls++;
    assert(!strcmp(r->path, "D:/"));
    if (!r->offset)
    {
        r->offset = 42;
        r->attr = 0;
        r->result = 1;
        strcpy(r->name, "README.TXT");
    }
    else
        r->result = 0;
    return 0;
}

/* Small in-memory FAT service with real packed 8.3 paths. */
static struct node { char path[128]; u32 attr, size, date; u8 bytes[32]; } nodes[32];
static int lookup(const char *p) { for(int i=0;i<32;i++) if(nodes[i].path[0]&&!strcmp(nodes[i].path,p)) return i; return -1; }
static int add(const char *p,u32 a) { if(lookup(p)>=0) return -1; for(int i=0;i<32;i++) if(!nodes[i].path[0]) { memset(&nodes[i],0,sizeof nodes[i]); strcpy(nodes[i].path,p); nodes[i].attr=a; return i; } return -1; }
static int child(const char *parent,const char *p) { size_t n=strlen(parent); return n ? !strncmp(parent,p,n)&&p[n]=='/'&&!strchr(p+n+1,'/') : !strchr(p,'/'); }
u32 RedeFsCall(rede_request54 *r) {
 int i=lookup(r->path);
 if(r->op==R54_LIST) {
  rede_dirent54 *ent=(void *)(((uintptr_t)r&~(uintptr_t)0xffffffffu)|r->buffer);
  u32 seen=0; r->result=0;
  for(int j=0;j<32;j++) if(nodes[j].path[0]&&child(r->path,nodes[j].path)) {
   if(seen++<r->offset||r->result>=r->length) continue;
   rede_dirent54 *d=ent+r->result++; memset(d,0,sizeof *d); const char *q=strrchr(nodes[j].path,'/'); memcpy(d->name,q?q+1:nodes[j].path,11); d->attr=nodes[j].attr; d->size=nodes[j].size; d->date=nodes[j].date;
  } return 0;
 }
 if(r->op==R54_MKDIR) return deny_mkdir||add(r->path,16)<0?REDE54_ERR:0;
 if(i<0) return REDE54_ERR;
 if(r->op==R54_DATE193) { if(r->length) nodes[i].date=r->offset; r->result=nodes[i].date; return 0; }
 if(r->op==R54_ATTR) { nodes[i].attr=(nodes[i].attr|(r->flags&255))&~(r->flags>>8); r->attr=nodes[i].attr; return 0; }
 if(r->op==R54_RMDIR||r->op==R54_DELETE) { for(int j=0;j<32;j++) if(nodes[j].path[0]&&child(r->path,nodes[j].path)) return REDE54_ERR; nodes[i].path[0]=0; return 0; }
 return REDE54_ERR;
}
int fat_open(fat32 *fs,const char *p,fatfile *f) { int i=lookup(p); if(i<0||nodes[i].attr&16) return -1; *f=(fatfile){0}; f->fs=fs; f->first=i; f->size=nodes[i].size; return 0; }
int fat_create(fat32 *fs,const char *p,fatfile *f) { return add(p,32)<0?-1:fat_open(fs,p,f); }
int fat_read(fatfile *f,void *b,u32 n,u32 *got) { struct node *x=nodes+f->first; if(n>x->size-f->pos)n=x->size-f->pos; memcpy(b,x->bytes+f->pos,n); f->pos+=n; *got=n; return 0; }
int fat_write_extend(fatfile *f,const void *b,u32 n,u32 *got) { struct node *x=nodes+f->first; if(n>sizeof x->bytes-f->pos)return -1; memcpy(x->bytes+f->pos,b,n); f->pos+=n; x->size=f->size=f->pos; *got=n; return 0; }
int fat_truncate(fatfile *f,u32 n) { nodes[f->first].size=f->size=n; return 0; }
static int yes(void){return 6;} static int no(void){return 7;}
static unsigned alerts195;
static const char *last_error195;
static void record_error195(u32 owner,const char *text,const char *title,u32 flags) {
 assert(owner==4 && !strcmp(title,"Create Folder") && flags==(MB_OK|MB_ICONERROR));
 ++alerts195; last_error195=text;
}
static void expect_create_error195(document159 *e,fat32 *fs,const char *name,const char *expected,int shortcut) {
 unsigned before=alerts195; u32 mode=e->mode;
 strcpy(e->longname,name); e->name_cursor193=length(name);
 if(shortcut) key(e,fs,14,0); else click(e,fs,F193_NEW);
 assert(alerts195==before+1 && strstr(last_error195,expected));
 assert(e->mode==mode && !strcmp(e->longname,name));
}
static void test_create195(document159 *e,fat32 *fs) {
 e->slot193=4; folder_error195_host=record_error195;
 for(u32 mode=1;mode<=2;mode++) {
  e->mode=mode; e->drive='D'; expect_create_error195(e,fs,"FOLDER","CD-ROM is read-only",0);
  e->drive='C'; expect_create_error195(e,fs,"","Enter a folder name",1);
  expect_create_error195(e,fs,"ABC/DEF","single folder name",0);
  expect_create_error195(e,fs,"ABCDEFGHI","Invalid folder name",0);
  expect_create_error195(e,fs,"DEST","already exists",0);
  deny_mount=1; expect_create_error195(e,fs,"NEW","unavailable",0); deny_mount=0;
  readonly_mount=1; expect_create_error195(e,fs,"NEW","drive is read-only",0); readonly_mount=0;
  deny_mkdir=1; expect_create_error195(e,fs,"NEW","disk full",0); deny_mkdir=0;
  assert(lookup("NEW        ")<0);
 }
 /* Preserve the exact reason from the failed mount, in both modes. */
 static const struct { u32 code; const char *reason; } cases[] = {
  {D115_PROBE,"ATA IDENTIFY"}, {D115_READ,"boot sector read"},
  {D115_SIGNATURE,"unknown volume signature"}, {D115_OFFSET,"partition offset"},
  {D115_CAPACITY,"capacity mismatch"}, {D115_GEOMETRY,"FAT32 geometry"},
  {D115_MIRROR,"FAT mirror mismatch"}, {D115_FATIO,"FAT metadata read"},
  {D115_ROOT,"root cluster"}, {D115_PENDING,"format confirmation pending"},
  {D115_BLANK,"blank boot sector"}, {REDE54_ERR,"filesystem service failed"}
 };
 for(u32 mode=1;mode<=2;mode++) {
  e->mode=mode; e->drive='C'; deny_mount=1;
  for(u32 i=0;i<sizeof cases/sizeof *cases;i++) {
   mount_code196=cases[i].code;
   expect_create_error195(e,fs,"RECOVER",cases[i].reason,i&1);
   assert(lookup("RECOVER    ")<0);
  }
  deny_mount=0;
 }
 mount_code196=D115_PROBE;
 e->mode=1; e->drive='C'; strcpy(e->longname,"RECOVER");
 unsigned before=alerts195;
 click(e,fs,F193_NEW);
 assert(alerts195==before && lookup("RECOVER    ")>=0);
 assert(!strcmp(e->status,"Folder created"));
 assert(add("RECOVER    /SUB        ",16)>=0);
 /* Remove the additional test tree so legacy tests retain their fixtures. */
 nodes[lookup("RECOVER    /SUB        ")].path[0]=0;
 nodes[lookup("RECOVER    ")].path[0]=0;
 e->mode=1; folder_error195_host=0;
 puts("Stage 196: 24 exact mount diagnostics and recovery after failed mount OK");
 puts("Stage 195: 16 Create Folder error dialogs, both chooser modes, shortcut and menu OK");
}
int main(void) {
 document159 e={0}; fat32 fs={0}; e.mode=1; e.drive='C'; e.name_focus193=1;
 key(&e,&fs,'A',0); key(&e,&fs,'C',0); key(&e,&fs,0,0x4b); key(&e,&fs,'B',0); assert(!strcmp(e.longname,"ABC")&&e.name_cursor193==2); key(&e,&fs,0,0x53); assert(!strcmp(e.longname,"AB")); key(&e,&fs,0,0x47); key(&e,&fs,0,0x4d); assert(e.name_cursor193==1);
 strcpy(e.longname,"DEST"); folder_action193(&e,&fs,F193_NEW); assert(lookup("DEST       ")>=0); test_create195(&e,&fs);
 assert(add("SRC        ",16)>=0); assert(add("SRC        /SUB        ",16)>=0); int f=add("SRC        /SUB        /BIN     DAT",34); assert(f>=0); nodes[f].size=4; nodes[f].date=0x5c21; memcpy(nodes[f].bytes,"\0\1\xff" "A",4);
 list(&e,&fs); folder_action193(&e,&fs,F193_ALL); assert(e.lists[0][0].selected&&e.lists[0][1].selected); for(u32 j=0;j<e.counts[0];j++) e.lists[0][j].selected=!strcmp(e.lists[0][j].name,"SRC");
 folder_action193(&e,&fs,F193_COPY); assert(clip_n>4&&lookup("SRC        ")>=0);
 strcpy(e.dir,"DEST"); folder_action193(&e,&fs,F193_PASTE); int c=lookup("DEST       /SRC        /SUB        /BIN     DAT"); assert(c>=0&&nodes[c].size==4&&nodes[c].attr==34&&nodes[c].date==0x5c21&&!memcmp(nodes[f].bytes,nodes[c].bytes,4));
 folder_action193(&e,&fs,F193_PASTE); assert(strstr(e.status,"failed")&&lookup("DEST       /SRC        ")>=0);
 folder_action193(&e,&fs,F193_ALL); folder_confirm193=no; folder_action193(&e,&fs,F193_DELETE); assert(lookup("DEST       /SRC        ")>=0); folder_confirm193=yes; folder_action193(&e,&fs,F193_DELETE); assert(lookup("DEST       /SRC        ")<0&&lookup("SRC        ")>=0);
 e.dir[0]=0; list(&e,&fs); for(u32 j=0;j<e.counts[0];j++) e.lists[0][j].selected=!strcmp(e.lists[0][j].name,"SRC"); folder_action193(&e,&fs,F193_CUT); assert(lookup("SRC        ")<0&&lookup("SRC        /SUB        /BIN     DAT")<0); strcpy(e.dir,"DEST"); folder_action193(&e,&fs,F193_PASTE); assert(lookup("DEST       /SRC        /SUB        /BIN     DAT")>=0); free_lists166(&e); free(clip); puts("Stage 193 folder operations and filename navigation OK"); return 0;
}
