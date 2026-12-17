/* One accepted socket per address space. The supervisor owns the listener,
 * admits account numbers and tears down the entire process on disconnect. */
#include <stdint.h>
#include <string.h>
#include <bearssl.h>
#include "../shell32/app.h"
#include "../shell32/heap.h"
#include "../ws2_32/ws2_32.h"
#include "../win32/mdi240.h"
#include "../../common/sha25675.h"
#include "config278.h"
typedef unsigned char byte;
typedef uint16_t pixel;
enum { HELLO, TLS_START, CONNECT, ERECT, ATTACH, JOIN, INFO, CONFIRM, CONTROL, ACTIVE };
static unsigned phase, channels, protocol, tick, started, activity, last_io, account, claim;
static byte joined[35], pending, granted, paused, stopping;
static int sock;
static unsigned rlen, target, outlen, sent;
static byte rx[32768], tx[20000];
static br_ssl_server_context tls;
static byte io[BR_SSL_BUFSIZE_BIDI];
static unsigned get16(const byte *p){return p[0]+256u*p[1];}
static unsigned be(const byte *p){return p[1]+256u*p[0];}
static void put(byte *p,unsigned v){p[0]=(byte)v; p[1]=(byte)(v>>8);}
static void big(byte *p,unsigned v){p[1]=(byte)v; p[0]=(byte)(v>>8);}
static int append(const void *p,unsigned n)
{
    if(n>sizeof tx-outlen)return 0;
    memcpy(tx+outlen,p,n);
    outlen+=n;
    return 1;
}
#define PACKET(x) append((x),sizeof(x))
#include "flow284.h"
#include "desktop.h"

static int tls_init(void)
{
    static const br_x509_certificate chain[]={{cert278,sizeof cert278}};
    static const br_rsa_private_key key={
        2048,rsa_p,128,rsa_q,128,rsa_dmp1,128,rsa_dmq1,128,rsa_iqmp,128};
    uint32_t seed[12];
#ifdef RDP278_TEST
    extern int test_entropy(void *,unsigned);
    if(!test_entropy(seed,sizeof seed))return 0;
#else
    unsigned a,b,c,d;
    __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"0"(1),"2"(0));
    if(!(c&(1u<<30)))return 0; /* Refuse service without guest entropy. */
    for(unsigned i=0;i<12;i++){
        unsigned tries=10;
        byte ok;
        do{
            __asm__ volatile("rdrand %0; setc %1":"=r"(a),"=qm"(ok)::"cc");
        }while(!ok && --tries);
        if(!ok)return 0;
        seed[i]=a;
    }
#endif
    br_ssl_server_init_mine2g(&tls,chain,1,&key);
    br_ssl_engine_set_buffer(&tls.eng,io,sizeof io,1);
    br_ssl_engine_set_all_flags(&tls.eng,BR_OPT_NO_RENEGOTIATION);
    br_ssl_engine_inject_entropy(&tls.eng,seed,sizeof seed);
    memset(seed,0,sizeof seed);
    return br_ssl_server_reset(&tls);
}
/* Decode a bounded PER OCTET STRING at the end of a PDU. */
static int per(const byte *p,unsigned n)
{
    if(!n)return 0;
    if(p[0]<128)return p[0]+1u==n?1:0;
    return n>=2 && (be(p)&32767)+2==n ? 2:0;
}
static int connect_initial(const byte *p,unsigned n)
{
    if(n<50||be(p)!=0x7f65)return 0;
    unsigned i=0;
    for(;i+6<n && i<256;i++)if(!memcmp(p+i,"Duca",4))break;
    if(i==256||i+6>=n)return 0;
    i+=4;
    int k=per(p+i,n-i);
    if(!k)return 0;
    i+=k;
    int core=0,net=0;
    while(i<n){
        if(n-i<4)return 0;
        unsigned tag=get16(p+i),len=get16(p+i+2);
        if(len<4||len>n-i)return 0;
        if(tag==0xc001){
            if(core++||len<132)return 0;
            if(len>=216 && (get16(p+i+212)!=1||get16(p+i+214)))return 0;
        }
        if(tag==0xc003){
            if(net++||len<8||get16(p+i+6))return 0;
            channels=get16(p+i+4);
            if(channels>31||len!=8+12*channels)return 0;
        }
        i+=len;
    }
    if(!core)return 0;
    if(!append(responses278+offsets278[channels],offsets278[channels+1]-offsets278[channels]))return 0;
    for(i=0;i+4<=outlen;i++)
        if(get16(tx+i)==0xabcd && get16(tx+i+2)==0x1234){
            put(tx+i,protocol); put(tx+i+2,protocol>>16); return 1;
        }
    return 0;
}
static int fast(const byte *p,unsigned n)
{
    if(phase!=ACTIVE || n<3 || (p[0]&0xc3))return 0;
    unsigned count=(p[0]>>2)&15, i=p[1]&128?3:2;
    if(!count){if(i>=n)return 0;count=p[i++];}
    if(count>128)return 0;
    while(count--){
        if(i>=n)return 0;
        unsigned h=p[i++],kind=h>>5;
        if(!kind){
            if(i>=n)return 0;
            if(!(h&4))key278(p[i],h&2,!(h&1));
            ++i;
        }else if(kind==1||kind==2){
            if(n-i<6)return 0;
            if(kind==1)pointer278(get16(p+i),get16(p+i+2),get16(p+i+4));
            i+=6;
        }else if(kind==4){
            if(n-i<2)return 0;
            i+=2;
        }else if(kind!=3)return 0;
    }
    return i==n;
}
static int share_data(const byte *p,unsigned n)
{
    while(n){
        if(n<18)return 0;
        unsigned len=get16(p),type=p[14];
        if(len<18||len>n||(p[2]&15)!=7||(p[15]&32))return 0;
        if(type==20 && len>=26 && get16(p+18)==1){
            if(!PACKET(control278))return 0;
            granted=1;
        }else if(type==39 && len>=26 && (p[22]&2)){
            if(!granted || !PACKET(fonts278))return 0;
            phase=ACTIVE; redraw=full=1;
        }else if(phase==ACTIVE){
            if(type==28){
                if(len<22||get16(p+18)>128||len!=22+12*get16(p+18))return 0;
                for(unsigned i=22;i<len;i+=12){
                    unsigned what=get16(p+i+4),f=get16(p+i+6);
                    if(what==4 && !(f&512))key278(get16(p+i+8),f&256,!(f&32768));
                    if(what==0x8001)pointer278(f,get16(p+i+8),get16(p+i+10));
                }
            }else if(type==33)redraw=full=1;
            else if(type==35 && len>=22){paused=!p[18];if(!paused)redraw=full=1;}
            else if(type==36)return 0;
        }
        p+=len;n-=len;
    }
    return 1;
}
static int packet278(const byte *p,unsigned n)
{
    if(p[0]!=3)return fast(p,n);
    if(n<7 || p[1])return 0;
    if(phase==HELLO){
        if(n<19||p[4]!=n-5||p[5]!=0xe0)return 0;
        unsigned i=11;
        if(p[i]!=1){
            while(i+2<=n && be(p+i)!=0x0d0a)++i;
            i+=2;
        }
        if(i+8>n||p[i]!=1||get16(p+i+2)!=8||!(p[i+4]&1))return 0;
        protocol=get16(p+i+4)|(get16(p+i+6)<<16);
        byte confirm[]={3,0,0,19,14,208,p[8],p[9],18,52,0,2,0,8,0,1,0,0,0};
        phase=TLS_START;
        return PACKET(confirm);
    }
    if(n<8||p[4]!=2||p[5]!=240||p[6]!=128)return 0;
    p+=7;n-=7;
    switch(phase){
    case CONNECT: phase=ERECT;return connect_initial(p,n);
    case ERECT: phase=ATTACH;return p[0]==4;
    case ATTACH:{
        static const byte ack[]={3,0,0,11,2,240,128,46,0,0,0};
        pending=(byte)(2+channels);
        phase=JOIN;
        return n==1&&p[0]==40&&PACKET(ack);
    }
    case JOIN:{
        if(n!=5||p[0]!=56||be(p+1))return 0;
        unsigned id=be(p+3);
        if(id<1001||id==1002||id>1003+channels||joined[id-1001])return 0;
        joined[id-1001]=1;
        byte ack[]={3,0,0,15,2,240,128,62,0,0,0,p[3],p[4],p[3],p[4]};
        if(!--pending)phase=INFO;
        return PACKET(ack);
    }
    default:break;
    }
    if(n<7||p[0]!=100||be(p+1))return 0;
    unsigned channel=be(p+3);
    int h=per(p+6,n-6);
    if(!h)return 0;
    p+=6+h;n-=6+h;
    if(channel!=1003)return channel>1003&&channel<=1003+channels;
    if(phase==INFO){
        phase=CONFIRM;
        return n>=4 && (p[0]&64) && PACKET(license278) && PACKET(demand278);
    }
    if(phase==CONFIRM){
        if(n<16||(p[2]&15)!=3||get16(p)!=n||get16(p+6)!=1002||get16(p+8)!=1)return 0;
        if(!negotiate283(p,n))return 0;
        phase=CONTROL;
        return PACKET(sync278);
    }
    return share_data(p,n);
}
/* Never overread X.224 into the first TLS record. The socket ABI allows
 * short reads and writes of up to 512 bytes per call. */
static int frame_size(void)
{
    if(rlen<2){target=2;return 1;}
    unsigned head=rx[0]==3?4:(rx[1]&128)?3:2;
    if(rlen<head){target=head;return 1;}
    target=head==4?be(rx+2):head==3?(be(rx+1)&32767):rx[1];
    return target>head && target<=sizeof rx && target>=rlen;
}
static int advance(unsigned take)
{
    rlen+=take;
    if(!frame_size())return 0;
    if(rlen<target)return 1;
    int ok=packet278(rx,rlen);
    memset(rx,0,rlen);
    rlen=0;target=2;
    return ok;
}
static unsigned smaller(unsigned a,unsigned b){return a<b?a:b;}
static int pump(void)
{
    br_ssl_engine_context *eng=&tls.eng;
    for(unsigned round=0;round<32 && !stopping && !runPending;round++){
        size_t size;
        byte *buf;
        int n;
        if(phase==HELLO){
            n=RedeSocketRecv(sock,rx+rlen,smaller(512,target-rlen));
            if(n==N70_AGAIN)return 1;
            if(n<=0||!advance((unsigned)n))return 0;
            continue;
        }
        if(phase==TLS_START){
            n=RedeSocketSend(sock,tx+sent,outlen-sent);
            if(n==N70_AGAIN)return 1;
            if(n<=0)return 0;
            sent+=n;
            if(sent==outlen){
                sent=outlen=0;
                if(!tls_init())return 0;
                phase=CONNECT;
            }
            continue;
        }
        unsigned state=br_ssl_engine_current_state(eng);
        if(state&BR_SSL_CLOSED)return 0;
        /* Only count the frame once BearSSL has drained its last record. */
        if(!outlen && !(state&BR_SSL_SENDREC))complete284(tick);
        if(state&BR_SSL_SENDREC){
            buf=br_ssl_engine_sendrec_buf(eng,&size);
            n=RedeSocketSend(sock,buf,smaller(512,(unsigned)size));
            if(n>0){
                progress284(tick,(unsigned)n);
                br_ssl_engine_sendrec_ack(eng,(size_t)n);last_io=tick;continue;
            }
            if(n==N70_AGAIN)blocked284(tick);
            if(n!=N70_AGAIN)return 0;
        }
        if(outlen && (state&BR_SSL_SENDAPP)){
            buf=br_ssl_engine_sendapp_buf(eng,&size);
            unsigned take=smaller((unsigned)size,outlen-sent);
            memcpy(buf,tx+sent,take);
            br_ssl_engine_sendapp_ack(eng,take);
            sent+=take;
            if(sent==outlen){
                sent=outlen=0;
                br_ssl_engine_flush(eng,0);
            }
            continue;
        }
        if(!outlen && (state&BR_SSL_RECVAPP)){
            buf=br_ssl_engine_recvapp_buf(eng,&size);
            unsigned take=smaller((unsigned)size,target-rlen);
            memcpy(rx+rlen,buf,take);
            br_ssl_engine_recvapp_ack(eng,take);
            last_io=tick;
            if(!advance(take))return 0;
            continue;
        }
        if(state&BR_SSL_RECVREC){
            buf=br_ssl_engine_recvrec_buf(eng,&size);
            n=RedeSocketRecv(sock,buf,smaller(512,(unsigned)size));
            if(n>0){br_ssl_engine_recvrec_ack(eng,n);last_io=tick;continue;}
            if(n!=N70_AGAIN)return 0;
        }
        if(phase==ACTIVE&&!paused&&!outlen&&!(state&BR_SSL_SENDREC)&&
           (state&BR_SSL_SENDAPP)&&draw278())continue;
        break;
    }
    return !stopping;
}
uint32_t app_entry(rede_app70 *r)
{
    if(!r||r->version!=REDE_APP70_ABI)return 1;
    tick=get16((byte*)r->input+4)|(get16((byte*)r->input+6)<<16);
    if(r->op==APP70_START){
        sock=(int)(get16((byte*)r->input)|(get16((byte*)r->input+2)<<16));
        started=activity=last_io=tick;
        target=2;
    }
    if(claim && r->input[8]){
        if((byte)r->input[8]!=claim)return 1;
        account=claim;claim=0;
        start284(tick);
        login278();
    }
    if(runPending){
        unsigned prior=runPending;
        runPending=0;
        if(prior==RUN_STOP){desk.run.action=0;redraw=1;}
        else event278(MDI_REPLY,0,0);
    }
    if(!runPending && account && (desk.panel.help&2))event278(MDI_WHEEL,0,0x53415645u);
    r->status=APP70_RUNNING;
    if(r->op==APP70_STOP || (!account&&tick-started>18000u) ||
       (account&&tick-activity>360000u) || ((outlen||phase<ACTIVE)&&tick-last_io>6000u) || !pump())
        r->status=APP70_DONE;
    r->length=1;r->output[0]=(byte)claim;
    if(account){
        sample284(tick);
        r->length=4+sizeof flow.report;
        memcpy(r->output+4,&flow.report,sizeof flow.report);
    }
    if(runPending){
        r->length=5;
        for(unsigned j=0;j<4;j++)r->output[j+1]=(byte)((uintptr_t)&desk.run>>(8*j));
    }
    return 0;
}
