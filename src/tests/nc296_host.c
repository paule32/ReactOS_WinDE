#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../userland/shell32/nc296.h"
static nc_state296 s;
static unsigned reads;
static char screen[25][81];
static void put(void *ctx,unsigned x,unsigned y,char c,unsigned attr){(void)ctx;assert(x<80&&y<25&&attr);screen[y][x]=c;}
uint32_t RedeFsCall(rede_request54 *r){
    if(r->op==R54_MOUNT){assert(r->flags==REDE290_MOUNT_REUSE);return 0;}
    if(r->op==R54_LIST){
        rede_dirent54 *e=(void *)(uintptr_t)r->buffer;r->result=0;
        if(!r->path[0])for(unsigned i=r->offset;i<65&&r->result<r->length;i++){
            rede_dirent54 *v=e+r->result++;memset(v,0,sizeof *v);
            snprintf(v->name,12,"F%07uBIN",i);v->size=1500;v->attr=32;
        }
        return 0;
    }
    assert(r->op==R54_READ&&!strcmp(r->path,"F0000000BIN"));
    unsigned char *p=(void *)(uintptr_t)r->buffer;for(unsigned i=0;i<r->length;i++)p[i]=(unsigned char)(i+r->offset);
    r->result=r->length;reads++;return 0;
}
uint32_t RedeCdStat(rede_cd56 *r){(void)r;return 1;}
uint32_t RedeCdNext(rede_cd56 *r){
    r->result=0;
    if(!strcmp(r->path,"D:/")&&r->offset<2){strcpy(r->name,r->offset?"DATA":"README.TXT");r->attr=r->offset?16:0;r->size=r->offset?0:4;r->offset++;r->result=1;}
    return 0;
}
uint32_t RedeCdRead(rede_cd56 *r){assert(!strcmp(r->path,"D:/README.TXT"));assert(r->length==4);memcpy((void *)(uintptr_t)r->buffer,"A\0B\xff",4);r->result=4;reads++;return 0;}
int main(void){
    assert(nc_command296("nc32",2)&&nc_command296("D:\\DBASE\\APPS\\NC32.EXE",3));
    assert(!nc_command296("D:/DBASE/APPS/NC32.EXE",2));
    nc_start296(&s,"","D:/",'C');assert(s.active&&s.p[0].count==64&&s.p[1].count==2);
    nc_draw296(&s,80,25,put,0);assert(strstr(screen[2],"F0000000.BIN"));
    nc_key296(&s,0x3d,0,80,25);assert(s.viewer);nc_draw296(&s,80,25,put,0);assert(strstr(screen[1],"00 01 02 03")&&reads==1);
    nc_draw296(&s,80,25,put,0);assert(reads==1);nc_key296(&s,0x51,0,80,25);nc_draw296(&s,80,25,put,0);assert(reads==2&&s.offset==352);
    nc_key296(&s,0x3d,0,80,25);assert(!s.viewer&&s.active);
    nc_key296(&s,0x51,0,80,25);assert(s.p[0].base==64&&s.p[0].count==1);
    nc_key296(&s,0x49,0,80,25);assert(!s.p[0].base&&s.p[0].sel==63);
    nc_key296(&s,0,9,80,25);assert(s.side==1);nc_key296(&s,0x3d,0,80,25);nc_draw296(&s,80,25,put,0);assert(strstr(screen[1],"41 00 42 FF"));
    nc_key296(&s,1,27,80,25);assert(s.active&&!s.viewer);nc_key296(&s,0x50,0,80,25);nc_key296(&s,0,13,80,25);assert(!strcmp(s.p[1].path,"D:/DATA"));
    nc_key296(&s,0,8,80,25);assert(!strcmp(s.p[1].path,"D:/"));nc_key296(&s,0x44,0,80,25);assert(!s.active);
    puts("NC296: panes, paging, C/D, binary viewer, bounded cached reads and return OK");return 0;
}
