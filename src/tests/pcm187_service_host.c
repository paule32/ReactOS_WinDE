/* Production syscall dispatcher with a mapped ring-3 address space. */
#define main old_main176
#include "amiga176_fat_host.c"
#undef main
static unsigned calls, fallback;
static int submit(rede_pcm187 *r,const int16_t *data)
{
    calls++;
    r->backend=PCM187_AC97;
    if(r->op==PCM187_WRITE)
    {
        assert(data);
        if(r->frames==2) { assert(data[0]==123&&data[1]==-123&&data[2]==456&&data[3]==-456); }
        else assert(r->frames==PCM187_FRAMES);
        r->accepted=r->frames;
    }
    return 0;
}
static void beep_fallback(void *p) { (void)p; fallback++; }
static unsigned request(rede_pcm187 *r)
{
    assert(ul_copy46(&p,space,REQ,r,sizeof *r,1));
    unsigned rc=ul_shell_service54(&service,&p,space,REDE_PCM187,REQ,0);
    assert(ul_copy46(&p,space,REQ,r,sizeof *r,0)); return rc;
}
int main(void)
{
    ul_backend backend;
    assert(ul_platform_backend(&p,&backend)&&backend.create(backend.ctx,&space));
    assert(backend.map(backend.ctx,space,REQ,0,8192,0xc0000000u));
    service.pcm_call187=submit; service.beep=beep_fallback;
    rede_pcm187 r={PCM187_ABI,PCM187_QUERY,0,0,0,0,0,0};
    assert(!request(&r)&&r.backend==1&&calls==1);
    int16_t data[4]={123,-123,456,-456};
    assert(ul_copy46(&p,space,BUF,data,sizeof data,1));
    r.op=PCM187_WRITE;r.buffer=BUF;r.frames=2;
    assert(!request(&r)&&r.accepted==2&&calls==2);
    r.buffer=0x100000;assert(request(&r)==REDE54_ERR&&calls==2);
    r.buffer=BUF+4094;assert(request(&r)==REDE54_ERR&&calls==2);
    r.buffer=BUF;r.frames=481;assert(request(&r)==REDE54_ERR&&calls==2);
    r.frames=2;r.version=99;assert(request(&r)==REDE54_ERR&&calls==2);
    assert(ul_shell_service54(&service,&p,space,REDE_PCM187,0x100000,0)==REDE54_ERR&&calls==2);
    assert(!ul_shell_service54(&service,&p,space,REDE54_BEEP,0,0)&&calls==7&&!fallback);
    service.pcm_call187=0;assert(!ul_shell_service54(&service,&p,space,REDE54_BEEP,0,0)&&fallback==1);
    backend.destroy(backend.ctx,space);return 0;
}
