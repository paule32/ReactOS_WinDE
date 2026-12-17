/* Executes the real relocated GMP32 PE image in a Linux IA-32 test process.
 * No libc/CRT, same PE parser and export resolver as the guest kernel. */
#include "../userland/gmp32/gmp.h"
#include "../kernel/userland/dll.h"
extern const unsigned char gmp286_blob[], gmp286_end[];
static unsigned live;
static void terminate(unsigned code){__asm__ volatile("int $0x80"::"a"(1),"b"(code):"memory");for(;;){}}
#define CHECK(x) do{if(!(x))terminate(__LINE__%250+1);}while(0)
void *memcpy(void *d,const void *s,size_t n){unsigned char *a=d;const unsigned char *b=s;while(n--)*a++=*b++;return d;}
void *memset(void *d,int c,size_t n){unsigned char *a=d;while(n--)*a++=(unsigned char)c;return d;}
static void *map(unsigned n){unsigned args[6]={0,n,7,0x22,~0u,0};unsigned result;__asm__ volatile("int $0x80":"=a"(result):"0"(90),"b"(args):"memory");CHECK(result<0xfffff001u);return (void *)result;}
static void *allocate(size_t n){CHECK(n<0xfffffff0u);unsigned *p=map(n+4);*p=n+4;live++;return p+1;}
static void release(void *p,size_t n){(void)n;if(p){unsigned *a=(unsigned *)p-1;unsigned result;__asm__ volatile("int $0x80":"=a"(result):"0"(91),"b"(a),"c"(*a):"memory");CHECK(!result&&live);live--;}}
static void *resize(void *p,size_t old,size_t n){void *a=allocate(n);memcpy(a,p,old<n?old:n);release(p,old);return a;}
static ul_module module;
static ul32 resolve(const char *name){ul32 addr;CHECK(ul_module_export(&module,name,0,&addr));return addr;}
#define FN(name) ((__typeof__(&name))(uintptr_t)resolve(#name))
static int equal(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void checkz(mpz_srcptr z,const char *expected){char *s=FN(mpz_get_str)(0,10,z);CHECK(equal(s,expected));release(s,0);}
static void checkf(mpf_srcptr f,unsigned digits,const char *expected,long exponent){long e=0;char *s=FN(mpf_get_str)(0,&e,10,digits,f);CHECK(equal(s,expected)&&e==exponent);release(s,0);}
void _start(void){
    unsigned n=(unsigned)(gmp286_end-gmp286_blob);
    CHECK(ul_pe_parse(gmp286_blob,n,&module.pe));CHECK(module.pe.flags&UL_DLL);CHECK(!module.pe.entry&&!module.pe.dir[1][0]&&module.pe.dir[5][0]);
    module.image=map(module.pe.size);module.base=(unsigned)module.image;module.refs=1;CHECK(module.base!=module.pe.base);
    CHECK(ul_pe_map(gmp286_blob,n,&module.pe,module.image,module.pe.size,module.base));
    FN(mp_set_memory_functions)(allocate,resize,release);
    mpz_t a,b,c;FN(mpz_init)(a);FN(mpz_init)(b);FN(mpz_init)(c);
    CHECK(!FN(mpz_set_str)(a,"4294967295",10));FN(mpz_add_ui)(a,a,1);checkz(a,"4294967296");
    FN(mpz_mul)(a,a,a);checkz(a,"18446744073709551616");FN(mpz_set_si)(b,-3);FN(mpz_tdiv_q)(c,a,b);checkz(c,"-6148914691236517205");
    FN(mpz_neg)(a,a);FN(mpz_add)(c,a,b);checkz(c,"-18446744073709551619");FN(mpz_sub)(c,c,a);checkz(c,"-3");
    FN(mpz_set_si)(a,(-2147483647-1));checkz(a,"-2147483648");CHECK(FN(mpz_cmp_si)(a,-2147483647)<0);
    FN(mpz_ui_pow_ui)(a,2,1000);CHECK(FN(mpz_sizeinbase)(a,2)==1001);CHECK(FN(mpz_sizeinbase)(a,10)==302);
    checkz(a,"10715086071862673209484250490600018105614048117055336074437503883703510511249361224931983788156958581275946729175531468251871452856923140435984577574698574803934567774824230985421074605062371141877954182153046474983581941267398767559165543946077062914571196477686542167660429831652624386837205668069376");
    FN(mpz_sqrt)(a,a);CHECK(FN(mpz_sizeinbase)(a,2)==501);CHECK(FN(mpz_perfect_square_p)(a));
    mpq_t q,r;FN(mpq_init)(q);FN(mpq_init)(r);FN(mpq_set_ui)(q,1,3);FN(mpq_set_ui)(r,3,1);FN(mpq_mul)(q,q,r);checkz(mpq_numref(q),"1");checkz(mpq_denref(q),"1");
    mpf_t x,y;FN(mpf_init2)(x,512);FN(mpf_init2)(y,512);CHECK(FN(mpf_get_prec)(x)==512);
    CHECK(!FN(mpf_set_str)(x,"1",10));FN(mpf_set_si)(y,3);FN(mpf_div)(x,x,y);checkf(x,30,"333333333333333333333333333333",0);
    FN(mpf_set_si)(x,2);FN(mpf_sqrt)(x,x);checkf(x,25,"1414213562373095048801689",1);
    CHECK(!FN(mpf_set_str)(x,"-12.5e-2",10));checkf(x,20,"-125",0);FN(mpz_set_f)(a,x);checkz(a,"0");
    CHECK(FN(mpf_set_str)(x,"1.2.3",10)==-1);CHECK(FN(mpz_set_str)(a,"12x",10)==-1);
    FN(mpf_clear)(x);FN(mpf_clear)(y);FN(mpq_clear)(q);FN(mpq_clear)(r);FN(mpz_clear)(a);FN(mpz_clear)(b);FN(mpz_clear)(c);CHECK(!live);
    terminate(0);
}
