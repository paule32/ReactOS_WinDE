/* Independent GMP-shaped arithmetic subset. This readable reference is used
 * to derive the checked-in NASM implementation; the guest build assembles
 * gmp32.asm, never this C file. No GNU GMP source or binary ABI is used. */
#include "gmp.h"
#ifndef _WIN32
#include <stdlib.h>
static void *host_resize(void *p,size_t old,size_t n){(void)old;return realloc(p,n);}
static void host_free(void *p,size_t n){(void)n;free(p);}
static void *(*allocfn)(size_t)=malloc;
static void *(*resizefn)(void *,size_t,size_t)=host_resize;
static void (*freefn)(void *,size_t)=host_free;
#else
static void *(*allocfn)(size_t);
static void *(*resizefn)(void *,size_t,size_t);
static void (*freefn)(void *,size_t);
#endif
void mp_set_memory_functions(void *(*a)(size_t),void *(*r)(void *,size_t,size_t),void (*f)(void *,size_t)){allocfn=a;resizefn=r;freefn=f;}
static void fail(void){__builtin_trap();}
static void *memnew(size_t n){if(!allocfn)fail();void *p=allocfn(n?n:1);if(!p)fail();return p;}
static void memdel(void *p,size_t n){if(p)freefn(p,n);}
static uint32_t umax(uint32_t a,uint32_t b){return a>b?a:b;}
static void reserve(mpz_ptr z,uint32_t n){
    if(n<=z->cap)return;
    if(n>0x03ffffffu)fail(); /* signed bit counts / 32-bit byte sizes */
    uint32_t c=umax(n,z->cap<=0x01ffffffu?z->cap*2:z->cap);if(c<2)c=2;
    void *p=z->d?resizefn(z->d,(size_t)z->cap*4,(size_t)c*4):memnew((size_t)c*4);
    if(!p)fail();
    z->d=p;z->cap=c;
}
void mpz_init(mpz_ptr z){z->cap=z->n=0;z->sign=0;z->d=0;}
void mpz_clear(mpz_ptr z){memdel(z->d,(size_t)z->cap*4);mpz_init(z);}
static void norm(mpz_ptr z){while(z->n&&!z->d[z->n-1])z->n--;if(!z->n)z->sign=0;else if(!z->sign)z->sign=1;}
static void swapz(mpz_ptr a,mpz_ptr b){g32_z t=*a;*a=*b;*b=t;}
void mpz_set(mpz_ptr z,mpz_srcptr a){if(z==a)return;reserve(z,a->n);for(uint32_t i=0;i<a->n;i++)z->d[i]=a->d[i];z->n=a->n;z->sign=a->sign;}
void mpz_set_ui(mpz_ptr z,unsigned long a){uint64_t t=a;reserve(z,2);z->d[0]=(uint32_t)t;z->d[1]=(uint32_t)(t>>32);z->n=z->d[1]?2:(t?1:0);z->sign=!!t;}
void mpz_set_si(mpz_ptr z,long a){mpz_set_ui(z,a<0?0ul-(unsigned long)a:(unsigned long)a);if(a<0)z->sign=-1;}
static int abscmp(mpz_srcptr a,mpz_srcptr b){if(a->n!=b->n)return a->n>b->n?1:-1;for(uint32_t i=a->n;i--;){if(a->d[i]!=b->d[i])return a->d[i]>b->d[i]?1:-1;}return 0;}
int mpz_cmp(mpz_srcptr a,mpz_srcptr b){if(a->sign!=b->sign)return a->sign>b->sign?1:-1;return a->sign*abscmp(a,b);}
int mpz_cmp_ui(mpz_srcptr a,unsigned long b){mpz_t t;mpz_init(t);mpz_set_ui(t,b);int c=mpz_cmp(a,t);mpz_clear(t);return c;}
int mpz_cmp_si(mpz_srcptr a,long b){mpz_t t;mpz_init(t);mpz_set_si(t,b);int c=mpz_cmp(a,t);mpz_clear(t);return c;}
void mpz_neg(mpz_ptr z,mpz_srcptr a){mpz_set(z,a);z->sign=-z->sign;}
static void addabs(mpz_ptr z,mpz_srcptr a,mpz_srcptr b){uint32_t n=umax(a->n,b->n);reserve(z,n+1);uint64_t c=0;for(uint32_t i=0;i<n;i++){c+=(i<a->n?a->d[i]:0)+(uint64_t)(i<b->n?b->d[i]:0);z->d[i]=(uint32_t)c;c>>=32;}z->d[n]=(uint32_t)c;z->n=n+(c!=0);z->sign=z->n?1:0;}
/* a >= b, alias-safe when z==a or z==b */
static void subabs(mpz_ptr z,mpz_srcptr a,mpz_srcptr b){uint32_t n=a->n;reserve(z,n);uint64_t borrow=0;for(uint32_t i=0;i<n;i++){uint64_t av=a->d[i],bv=(i<b->n?b->d[i]:0)+borrow;z->d[i]=(uint32_t)(av-bv);borrow=av<bv;}z->n=n;z->sign=1;norm(z);}
static void signedadd(mpz_ptr z,mpz_srcptr a,mpz_srcptr b,int bs){int as=a->sign;if(!as){mpz_set(z,b);z->sign=bs;return;}if(!bs){mpz_set(z,a);return;}if(as==bs){addabs(z,a,b);z->sign=as;}else{int c=abscmp(a,b);if(c>=0){subabs(z,a,b);if(z->n)z->sign=as;}else{subabs(z,b,a);if(z->n)z->sign=bs;}}}
void mpz_add(mpz_ptr z,mpz_srcptr a,mpz_srcptr b){signedadd(z,a,b,b->sign);}
void mpz_sub(mpz_ptr z,mpz_srcptr a,mpz_srcptr b){signedadd(z,a,b,-b->sign);}
void mpz_mul(mpz_ptr z,mpz_srcptr a,mpz_srcptr b){if(!a->n||!b->n){z->n=0;z->sign=0;return;}mpz_t t;mpz_init(t);uint32_t n=a->n+b->n;reserve(t,n);for(uint32_t i=0;i<n;i++)t->d[i]=0;for(uint32_t i=0;i<a->n;i++){uint64_t c=0;for(uint32_t j=0;j<b->n;j++){c+=(uint64_t)a->d[i]*b->d[j]+t->d[i+j];t->d[i+j]=(uint32_t)c;c>>=32;}t->d[i+b->n]=(uint32_t)c;}t->n=n;t->sign=a->sign*b->sign;norm(t);swapz(t,z);mpz_clear(t);}
void mpz_mul_ui(mpz_ptr z,mpz_srcptr a,unsigned long b){mpz_t t;mpz_init(t);mpz_set_ui(t,b);mpz_mul(z,a,t);mpz_clear(t);}
void mpz_add_ui(mpz_ptr z,mpz_srcptr a,unsigned long b){mpz_t t;mpz_init(t);mpz_set_ui(t,b);mpz_add(z,a,t);mpz_clear(t);}
static uint32_t bitlen(mpz_srcptr z){if(!z->n)return 0;uint32_t x=z->d[z->n-1];return (z->n-1)*32+32-(uint32_t)__builtin_clz(x);}
static void lshift(mpz_ptr z,mpz_srcptr a,uint32_t k){if(!a->n){z->n=0;z->sign=0;return;}mpz_t t;mpz_init(t);uint32_t words=k/32,bits=k%32,n=a->n+words+1;reserve(t,n);for(uint32_t i=0;i<words;i++)t->d[i]=0;uint64_t c=0;for(uint32_t i=0;i<a->n;i++){c|=(uint64_t)a->d[i]<<bits;t->d[words+i]=(uint32_t)c;c>>=32;}t->d[n-1]=(uint32_t)c;t->n=n;t->sign=a->sign;norm(t);swapz(z,t);mpz_clear(t);}
static void shr1(mpz_ptr z){uint32_t c=0;for(uint32_t i=z->n;i--;){uint32_t a=z->d[i];z->d[i]=(a>>1)|c;c=a<<31;}norm(z);}
static void divrem(mpz_ptr q,mpz_ptr rem,mpz_srcptr a,mpz_srcptr b){if(!b->n)fail();mpz_t r,d,t;mpz_init(r);mpz_init(d);mpz_init(t);mpz_set(r,a);if(r->n)r->sign=1;int qs=a->sign*b->sign,rs=a->sign;if(abscmp(r,b)>=0){uint32_t k=bitlen(r)-bitlen(b);lshift(d,b,k);d->sign=1;reserve(t,k/32+1);t->n=k/32+1;t->sign=1;for(uint32_t i=0;i<t->n;i++)t->d[i]=0;for(;;){if(abscmp(r,d)>=0){subabs(r,r,d);t->d[k/32]|=1u<<(k%32);}if(!k)break;k--;shr1(d);}norm(t);}if(t->n)t->sign=qs;if(r->n)r->sign=rs;if(q)swapz(q,t);if(rem)swapz(rem,r);mpz_clear(r);mpz_clear(d);mpz_clear(t);}
void mpz_tdiv_q(mpz_ptr z,mpz_srcptr a,mpz_srcptr b){divrem(z,0,a,b);}
static uint32_t small_div(mpz_ptr z,mpz_srcptr a,uint32_t b){if(!b)fail();uint32_t r=0,n=a->n;int sign=a->sign;reserve(z,n);for(uint32_t i=n;i--;){uint32_t lo=a->d[i],q;
#if defined(__i386__)
    __asm__("{divl %4|div %4}":"=a"(q),"=d"(r):"0"(lo),"1"(r),"r"(b):"cc");
#else
    uint64_t v=((uint64_t)r<<32)|lo;q=(uint32_t)(v/b);r=(uint32_t)(v%b);
#endif
    z->d[i]=q;}z->n=n;z->sign=sign;norm(z);return r;}
unsigned long mpz_tdiv_q_ui(mpz_ptr z,mpz_srcptr a,unsigned long b){if(b<=UINT32_MAX)return small_div(z,a,(uint32_t)b);mpz_t d,r;mpz_init(d);mpz_init(r);mpz_set_ui(d,b);divrem(z,r,a,d);uint64_t v=r->n?r->d[0]:0;if(r->n>1)v|=(uint64_t)r->d[1]<<32;mpz_clear(d);mpz_clear(r);return (unsigned long)v;}
void mpz_pow_ui(mpz_ptr z,mpz_srcptr a,unsigned long k){mpz_t t,r;mpz_init(t);mpz_init(r);mpz_set(t,a);mpz_set_ui(r,1);while(k){if(k&1)mpz_mul(r,r,t);k>>=1;if(k)mpz_mul(t,t,t);}swapz(z,r);mpz_clear(t);mpz_clear(r);}
void mpz_ui_pow_ui(mpz_ptr z,unsigned long a,unsigned long k){mpz_t t;mpz_init(t);mpz_set_ui(t,a);mpz_pow_ui(z,t,k);mpz_clear(t);}
int mpz_set_str(mpz_ptr z,const char *s,int base){if(base!=10)return -1;mpz_t t;mpz_init(t);int neg=0;if(*s=='-'||*s=='+')neg=*s++=='-';if(!*s)return -1;for(;*s;s++){if(*s<'0'||*s>'9'){mpz_clear(t);return -1;}mpz_mul_ui(t,t,10);mpz_add_ui(t,t,(unsigned)(*s-'0'));}if(neg)t->sign=-t->sign;swapz(t,z);mpz_clear(t);return 0;}
static size_t slen(const char *s){size_t n=0;while(s[n])n++;return n;}
char *mpz_get_str(char *s,int base,mpz_srcptr z){if(base!=10)return 0;size_t cap=(size_t)bitlen(z)/3+4;if(!s)s=memnew(cap);mpz_t t;mpz_init(t);mpz_set(t,z);size_t n=0;do{s[n++]=(char)('0'+small_div(t,t,10));}while(t->n);if(z->sign<0)s[n++]='-';for(size_t i=0;i<n/2;i++){char c=s[i];s[i]=s[n-1-i];s[n-1-i]=c;}s[n]=0;mpz_clear(t);return s;}
size_t mpz_sizeinbase(mpz_srcptr z,int base){if(base==2)return bitlen(z)?bitlen(z):1;if(base!=10)return 0;mpz_t t;mpz_init(t);mpz_set(t,z);size_t n=0;do{small_div(t,t,10);n++;}while(t->n);mpz_clear(t);return n;}
void mpz_sqrt(mpz_ptr z,mpz_srcptr a){if(a->sign<0)fail();if(!a->n){mpz_set_ui(z,0);return;}mpz_t x,y;mpz_init(x);mpz_init(y);mpz_set_ui(x,1);lshift(x,x,(bitlen(a)+1)/2);for(;;){mpz_tdiv_q(y,a,x);mpz_add(y,y,x);shr1(y);if(mpz_cmp(y,x)>=0)break;swapz(x,y);}swapz(z,x);mpz_clear(x);mpz_clear(y);}
int mpz_perfect_square_p(mpz_srcptr a){if(a->sign<0)return 0;mpz_t t;mpz_init(t);mpz_sqrt(t,a);mpz_mul(t,t,t);int ok=mpz_cmp(t,a)==0;mpz_clear(t);return ok;}
void mpq_init(mpq_ptr q){mpz_init(&q->num);mpz_init(&q->den);mpz_set_ui(&q->den,1);}
void mpq_clear(mpq_ptr q){mpz_clear(&q->num);mpz_clear(&q->den);}
static void swapq(mpq_ptr a,mpq_ptr b){swapz(&a->num,&b->num);swapz(&a->den,&b->den);}
void mpq_set(mpq_ptr q,mpq_srcptr a){mpz_set(&q->num,&a->num);mpz_set(&q->den,&a->den);}
void mpq_canonicalize(mpq_ptr q){if(!q->den.n)fail();if(!q->num.n){mpz_set_ui(&q->den,1);return;}if(q->den.sign<0){q->den.sign=1;q->num.sign=-q->num.sign;}if(q->den.n==1&&q->den.d[0]==1)return;mpz_t a,b;mpz_init(a);mpz_init(b);mpz_set(a,&q->num);a->sign=1;mpz_set(b,&q->den);while(b->n){divrem(0,a,a,b);swapz(a,b);}if(!(a->n==1&&a->d[0]==1)){mpz_tdiv_q(&q->num,&q->num,a);mpz_tdiv_q(&q->den,&q->den,a);}mpz_clear(a);mpz_clear(b);}
void mpq_set_ui(mpq_ptr q,unsigned long a,unsigned long b){mpz_set_ui(&q->num,a);mpz_set_ui(&q->den,b);mpq_canonicalize(q);}
void mpq_neg(mpq_ptr q,mpq_srcptr a){mpq_set(q,a);q->num.sign=-q->num.sign;}
void mpq_inv(mpq_ptr q,mpq_srcptr a){mpq_t t;mpq_init(t);mpz_set(&t->num,&a->den);mpz_set(&t->den,&a->num);mpq_canonicalize(t);swapq(q,t);mpq_clear(t);}
static void qbinary(mpq_ptr q,mpq_srcptr a,mpq_srcptr b,unsigned op){mpq_t t;mpq_init(t);if(op<2){mpz_t u;mpz_init(u);mpz_mul(&t->num,&a->num,&b->den);mpz_mul(u,&b->num,&a->den);if(op)mpz_sub(&t->num,&t->num,u);else mpz_add(&t->num,&t->num,u);mpz_mul(&t->den,&a->den,&b->den);mpz_clear(u);}else{mpz_mul(&t->num,&a->num,op==2?&b->num:&b->den);mpz_mul(&t->den,&a->den,op==2?&b->den:&b->num);}mpq_canonicalize(t);swapq(q,t);mpq_clear(t);}
void mpq_add(mpq_ptr q,mpq_srcptr a,mpq_srcptr b){qbinary(q,a,b,0);}void mpq_sub(mpq_ptr q,mpq_srcptr a,mpq_srcptr b){qbinary(q,a,b,1);}void mpq_mul(mpq_ptr q,mpq_srcptr a,mpq_srcptr b){qbinary(q,a,b,2);}void mpq_div(mpq_ptr q,mpq_srcptr a,mpq_srcptr b){qbinary(q,a,b,3);}
static int qcmp(mpq_srcptr a,mpq_srcptr b){mpz_t x,y;mpz_init(x);mpz_init(y);mpz_mul(x,&a->num,&b->den);mpz_mul(y,&b->num,&a->den);int c=mpz_cmp(x,y);mpz_clear(x);mpz_clear(y);return c;}
/* floor(log2(abs(q))) using exact integer comparison. */
static int bexp(mpq_srcptr q){int e=(int)bitlen(&q->num)-(int)bitlen(&q->den);mpz_t t;mpz_init(t);int c;if(e>=0){lshift(t,&q->den,(uint32_t)e);c=abscmp(&q->num,t);}else{lshift(t,&q->num,(uint32_t)-e);c=abscmp(t,&q->den);}mpz_clear(t);return e-(c<0);}
static uint32_t shiftcount(int64_t n){if(n<0||n>0x7ffffff0)fail();return (uint32_t)n;}
/* Binary significant precision. Store a dyadic rational, truncating toward
 * zero at p bits after each floating operation. */
static void quant(mpf_ptr f){mpq_ptr q=&f->q;if(!q->num.n)return;int64_t k=(int64_t)f->bits-1-bexp(q);mpz_t t;mpz_init(t);if(k>=0){lshift(t,&q->num,shiftcount(k));mpz_tdiv_q(&q->num,t,&q->den);mpz_set_ui(&q->den,1);lshift(&q->den,&q->den,shiftcount(k));}else{lshift(t,&q->den,shiftcount(-k));mpz_tdiv_q(&q->num,&q->num,t);lshift(&q->num,&q->num,shiftcount(-k));mpz_set_ui(&q->den,1);}mpq_canonicalize(q);mpz_clear(t);}
void mpf_init2(mpf_ptr f,mp_bitcnt_t bits){if(bits>0x7fffffe0ul)fail();f->bits=(bits<2?32:((bits+31)/32)*32);mpq_init(&f->q);}
void mpf_clear(mpf_ptr f){mpq_clear(&f->q);f->bits=0;}
mp_bitcnt_t mpf_get_prec(mpf_srcptr f){return f->bits;}
void mpf_set_q(mpf_ptr f,mpq_srcptr q){mpq_set(&f->q,q);quant(f);}
void mpf_set(mpf_ptr f,mpf_srcptr a){mpf_set_q(f,&a->q);}
void mpf_set_z(mpf_ptr f,mpz_srcptr z){mpz_set(&f->q.num,z);mpz_set_ui(&f->q.den,1);quant(f);}
void mpf_set_si(mpf_ptr f,long a){mpz_set_si(&f->q.num,a);mpz_set_ui(&f->q.den,1);quant(f);}
void mpz_set_f(mpz_ptr z,mpf_srcptr f){mpz_tdiv_q(z,&f->q.num,&f->q.den);}
void mpq_set_f(mpq_ptr q,mpf_srcptr f){mpq_set(q,&f->q);}
int mpf_cmp(mpf_srcptr a,mpf_srcptr b){return qcmp(&a->q,&b->q);}
int mpf_cmp_z(mpf_srcptr a,mpz_srcptr z){mpz_t t;mpz_init(t);mpz_mul(t,z,&a->q.den);int c=mpz_cmp(&a->q.num,t);mpz_clear(t);return c;}
int mpf_cmp_si(mpf_srcptr a,long b){mpz_t z;mpz_init(z);mpz_set_si(z,b);int c=mpf_cmp_z(a,z);mpz_clear(z);return c;}
void mpf_add(mpf_ptr f,mpf_srcptr a,mpf_srcptr b){mpq_add(&f->q,&a->q,&b->q);quant(f);}void mpf_sub(mpf_ptr f,mpf_srcptr a,mpf_srcptr b){mpq_sub(&f->q,&a->q,&b->q);quant(f);}void mpf_mul(mpf_ptr f,mpf_srcptr a,mpf_srcptr b){mpq_mul(&f->q,&a->q,&b->q);quant(f);}void mpf_div(mpf_ptr f,mpf_srcptr a,mpf_srcptr b){mpq_div(&f->q,&a->q,&b->q);quant(f);}
void mpf_pow_ui(mpf_ptr f,mpf_srcptr a,unsigned long k){mpf_t t,r;mpf_init2(t,f->bits);mpf_init2(r,f->bits);mpf_set(t,a);mpf_set_si(r,1);while(k){if(k&1)mpf_mul(r,r,t);k>>=1;if(k)mpf_mul(t,t,t);}mpf_set(f,r);mpf_clear(t);mpf_clear(r);}
void mpf_sqrt(mpf_ptr f,mpf_srcptr a){if(a->q.num.sign<0)fail();if(!a->q.num.n){mpf_set_si(f,0);return;}int e=bexp(&a->q);int64_t k=(int64_t)f->bits-1-(e>=0?e/2:(e-1)/2);mpz_t n,d;mpz_init(n);mpz_init(d);mpz_set(n,&a->q.num);mpz_set(d,&a->q.den);if(k>=0)lshift(n,n,shiftcount(k*2));else lshift(d,d,shiftcount(-k*2));mpz_tdiv_q(n,n,d);mpz_sqrt(n,n);mpz_set_ui(d,1);if(k>=0)lshift(d,d,shiftcount(k));else lshift(n,n,shiftcount(-k));swapz(&f->q.num,n);swapz(&f->q.den,d);mpq_canonicalize(&f->q);mpz_clear(n);mpz_clear(d);}
int mpf_set_str(mpf_ptr f,const char *s,int base){if(base!=10)return -1;mpq_t q;mpq_init(q);int neg=0,dot=0,any=0,bad=0;uint32_t frac=0;if(*s=='-'||*s=='+')neg=*s++=='-';while(*s&&*s!='e'&&*s!='E'&&*s!='@'){if(*s=='.'&&!dot){dot=1;s++;continue;}if(*s<'0'||*s>'9'){bad=1;break;}any=1;if(dot){if(frac==0x7fffffffu){bad=1;break;}frac++;}mpz_mul_ui(&q->num,&q->num,10);mpz_add_ui(&q->num,&q->num,(unsigned)(*s++-'0'));}int eneg=0;uint32_t exp=0;if(!bad&&*s){s++;if(*s=='-'||*s=='+')eneg=*s++=='-';if(!*s)bad=1;while(*s&&!bad){if(*s<'0'||*s>'9'||exp>214748364u){bad=1;break;}exp=exp*10+(unsigned)(*s++-'0');if(exp>0x7fffffffu)bad=1;}}if(!bad&&any){if(neg)q->num.sign=-q->num.sign;int64_t scale=(eneg?-(int64_t)exp:exp)-(int64_t)frac;if(scale>=0){mpz_t t;mpz_init(t);mpz_ui_pow_ui(t,10,shiftcount(scale));mpz_mul(&q->num,&q->num,t);mpz_clear(t);}else mpz_ui_pow_ui(&q->den,10,shiftcount(-scale));mpq_canonicalize(q);mpf_set_q(f,q);}mpq_clear(q);return bad||!any?-1:0;}
/* Decimal mantissa + exponent. Compute rounded significant digits from the
 * exact dyadic value, trim trailing zeros, return an allocator-owned string. */
char *mpf_get_str(char *s,mp_exp_t *ep,int base,size_t digits,mpf_srcptr f){if(base!=10)return 0;if(!f->q.num.n){if(!s)s=memnew(1);*s=0;*ep=0;return s;}if(!digits)digits=(size_t)(f->bits/100000u)*30103u+(size_t)(f->bits%100000u)*30103u/100000u+1;if(digits>0x7ffffff0u)fail();mpz_t n,d,t,r;mpz_init(n);mpz_init(d);mpz_init(t);mpz_init(r);mpz_set(n,&f->q.num);n->sign=1;mpz_set(d,&f->q.den);int e=(int)mpz_sizeinbase(n,10)-(int)mpz_sizeinbase(d,10);if(e>=0){mpz_ui_pow_ui(t,10,(unsigned)e);mpz_mul(t,t,d);if(mpz_cmp(n,t)<0)e--;}else{mpz_ui_pow_ui(t,10,(unsigned)-e);mpz_mul(t,t,n);if(mpz_cmp(t,d)<0)e--;}
    int64_t k=(int64_t)digits-1-e;mpz_ui_pow_ui(t,10,shiftcount(k>=0?k:-k));if(k>=0)mpz_mul(n,n,t);else mpz_mul(d,d,t);divrem(t,r,n,d);mpz_mul_ui(r,r,2);if(mpz_cmp(r,d)>=0)mpz_add_ui(t,t,1);char *raw=mpz_get_str(0,10,t);size_t len=slen(raw);if(len>digits){e++;len=digits;}while(len>1&&raw[len-1]=='0')len--;if(!s)s=memnew(len+2);size_t j=0;if(f->q.num.sign<0)s[j++]='-';for(size_t i=0;i<len;i++)s[j++]=raw[i];s[j]=0;*ep=(mp_exp_t)e+1;/* the project's allocator ignores the size; retain exact allocation size */memdel(raw,(size_t)bitlen(t)/3+4);mpz_clear(n);mpz_clear(d);mpz_clear(t);mpz_clear(r);return s;
}
