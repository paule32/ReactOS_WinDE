/* Replace only the guest socket and allocator. One child process per peer,
 * matching the guest's private PE globals. Use the actual MDI entry point. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <signal.h>
#include "../userland/shell32/app.h"
#include "../userland/shell32/heap.h"
extern uint32_t app_entry(rede_app70 *);
int test_entropy(void *p,unsigned n){return getrandom(p,n,0)==n;}
void *VirtualAlloc(void *a,uint32_t n,uint32_t t,uint32_t f)
{(void)a;(void)t;(void)f;return calloc(1,n);}
int RedeSocketRecv(int h,void *buf,unsigned size)
{
    int n=recv(h,buf,size,MSG_DONTWAIT);
    return n<0&&errno==EAGAIN?-2:n;
}
int RedeSocketSend(int h,const void *buf,unsigned size)
{
    int n=send(h,buf,size,MSG_DONTWAIT|MSG_NOSIGNAL);
    return n<0&&errno==EAGAIN?-2:n;
}
static void serve(int h)
{
    rede_app70 req={.version=1,.op=APP70_START};
    for(;;){
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC,&now);
        uint32_t ticks=(uint32_t)(now.tv_sec*100+now.tv_nsec/10000000);
        memcpy(req.input,&h,4);
        memcpy(req.input+4,&ticks,4);
        if(app_entry(&req)||req.status!=APP70_RUNNING)return;
        req.op=APP70_STEP;
        if(req.output[0])req.input[8]=(char)req.output[0];
        usleep(1000);
    }
}
int main(void)
{
    int fd=socket(AF_INET,SOCK_STREAM,0);
    struct sockaddr_in addr={.sin_family=AF_INET,.sin_addr.s_addr=htonl(INADDR_LOOPBACK)};
    socklen_t len=sizeof addr;
    if(fd<0||bind(fd,(void*)&addr,len)||getsockname(fd,(void*)&addr,&len)||listen(fd,16))return 1;
    printf("%u\n",ntohs(addr.sin_port));fflush(stdout);
    signal(SIGCHLD,SIG_IGN);
    for(;;){
        int h=accept(fd,0,0);
        if(h<0)return 1;
        if(!fork()){close(fd);serve(h);close(h);_exit(0);}
        close(h);
    }
}
