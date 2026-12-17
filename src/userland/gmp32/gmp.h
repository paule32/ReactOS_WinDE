#ifndef REDE_GMP32_286_H
#define REDE_GMP32_286_H
#include <stddef.h>
#include <stdint.h>
/* Private API subset compatible at source level, NOT GNU GMP binary ABI. */
#define GMP_LIMB_BITS 32
#define REDE_GMP32 1
typedef uint32_t mp_limb_t;
typedef unsigned long mp_bitcnt_t;
typedef long mp_exp_t;
typedef struct { uint32_t cap,n; int sign; uint32_t *d; } g32_z;
typedef g32_z mpz_t[1]; typedef g32_z *mpz_ptr; typedef const g32_z *mpz_srcptr;
typedef struct { g32_z num,den; } g32_q;
typedef g32_q mpq_t[1]; typedef g32_q *mpq_ptr; typedef const g32_q *mpq_srcptr;
typedef struct { g32_q q; mp_bitcnt_t bits; } g32_f;
typedef g32_f mpf_t[1]; typedef g32_f *mpf_ptr; typedef const g32_f *mpf_srcptr;
#ifdef _WIN32
_Static_assert(sizeof(g32_z)==16 && sizeof(g32_q)==32 && sizeof(g32_f)==36, "GMP32 requires IA-32 layout");
#endif
#define mpz_sgn(z) ((z)->sign)
#define mpq_sgn(q) ((q)->num.sign)
#define mpf_sgn(f) ((f)->q.num.sign)
#define mpq_numref(q) (&(q)->num)
#define mpq_denref(q) (&(q)->den)
void mp_set_memory_functions(void *(*a)(size_t),void *(*r)(void *,size_t,size_t),void (*f)(void *,size_t));
void mpz_init(mpz_ptr); void mpz_clear(mpz_ptr); void mpz_set(mpz_ptr,mpz_srcptr);
void mpz_set_ui(mpz_ptr,unsigned long); void mpz_set_si(mpz_ptr,long);
int mpz_set_str(mpz_ptr,const char *,int); char *mpz_get_str(char *,int,mpz_srcptr);
size_t mpz_sizeinbase(mpz_srcptr,int);
int mpz_cmp(mpz_srcptr,mpz_srcptr); int mpz_cmp_ui(mpz_srcptr,unsigned long); int mpz_cmp_si(mpz_srcptr,long);
void mpz_neg(mpz_ptr,mpz_srcptr); void mpz_add(mpz_ptr,mpz_srcptr,mpz_srcptr); void mpz_sub(mpz_ptr,mpz_srcptr,mpz_srcptr); void mpz_mul(mpz_ptr,mpz_srcptr,mpz_srcptr);
void mpz_mul_ui(mpz_ptr,mpz_srcptr,unsigned long); void mpz_add_ui(mpz_ptr,mpz_srcptr,unsigned long);
void mpz_tdiv_q(mpz_ptr,mpz_srcptr,mpz_srcptr); unsigned long mpz_tdiv_q_ui(mpz_ptr,mpz_srcptr,unsigned long);
void mpz_pow_ui(mpz_ptr,mpz_srcptr,unsigned long); void mpz_ui_pow_ui(mpz_ptr,unsigned long,unsigned long);
void mpz_sqrt(mpz_ptr,mpz_srcptr); int mpz_perfect_square_p(mpz_srcptr);
void mpz_set_f(mpz_ptr,mpf_srcptr);
void mpq_init(mpq_ptr); void mpq_clear(mpq_ptr); void mpq_set(mpq_ptr,mpq_srcptr); void mpq_set_ui(mpq_ptr,unsigned long,unsigned long); void mpq_canonicalize(mpq_ptr);
void mpq_neg(mpq_ptr,mpq_srcptr); void mpq_inv(mpq_ptr,mpq_srcptr); void mpq_add(mpq_ptr,mpq_srcptr,mpq_srcptr); void mpq_sub(mpq_ptr,mpq_srcptr,mpq_srcptr); void mpq_mul(mpq_ptr,mpq_srcptr,mpq_srcptr); void mpq_div(mpq_ptr,mpq_srcptr,mpq_srcptr); void mpq_set_f(mpq_ptr,mpf_srcptr);
void mpf_init2(mpf_ptr,mp_bitcnt_t); void mpf_clear(mpf_ptr); mp_bitcnt_t mpf_get_prec(mpf_srcptr);
void mpf_set(mpf_ptr,mpf_srcptr); void mpf_set_z(mpf_ptr,mpz_srcptr); void mpf_set_si(mpf_ptr,long); void mpf_set_q(mpf_ptr,mpq_srcptr);
int mpf_set_str(mpf_ptr,const char *,int); char *mpf_get_str(char *,mp_exp_t *,int,size_t,mpf_srcptr);
int mpf_cmp(mpf_srcptr,mpf_srcptr); int mpf_cmp_z(mpf_srcptr,mpz_srcptr); int mpf_cmp_si(mpf_srcptr,long);
void mpf_add(mpf_ptr,mpf_srcptr,mpf_srcptr); void mpf_sub(mpf_ptr,mpf_srcptr,mpf_srcptr); void mpf_mul(mpf_ptr,mpf_srcptr,mpf_srcptr); void mpf_div(mpf_ptr,mpf_srcptr,mpf_srcptr); void mpf_pow_ui(mpf_ptr,mpf_srcptr,unsigned long); void mpf_sqrt(mpf_ptr,mpf_srcptr);
#endif
