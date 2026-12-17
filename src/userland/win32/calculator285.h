/* GMP calculator: retain exact integers and rational decimal inputs. Only
 * irrational square roots and the finite display require rounding. */
#include "../../common/gmp285.h"
static mpq_t cal_value285,cal_left285,cal_memory285,cal_rhs285;
static mpz_t cal_entry285;
static unsigned cal_ready285,cal_op168,cal_repeat168,cal_new168,cal_error168,
    cal_decimal168,cal_entered168,cal_negative239;
static unsigned long cal_digits168;
static unsigned cal_keys168[30]={0,0,0,8,'E','C','M','7','8','9','/','Q','R','4','5','6','*','%','S','1','2','3','-','I','m','0','N','.','+','='};
static void cal_init285(void)
{
    if(cal_ready285)return;
    gmp285_init();
    mpq_init(cal_value285);mpq_init(cal_left285);mpq_init(cal_memory285);mpq_init(cal_rhs285);mpz_init(cal_entry285);
    cal_ready285=1;
}
static void cal_clear_memory168(void){cal_init285();mpq_set_ui(cal_memory285,0,1);}
static void cal_reset168(void)
{
    cal_init285();mpq_set_ui(cal_value285,0,1);mpq_set_ui(cal_left285,0,1);mpq_set_ui(cal_rhs285,0,1);mpz_set_ui(cal_entry285,0);
    cal_op168=cal_repeat168=cal_new168=cal_error168=cal_decimal168=cal_entered168=cal_negative239=0;cal_digits168=0;
}
static void cal_entry_value285(void)
{
    mpz_set(mpq_numref(cal_value285),cal_entry285);
    if(cal_negative239)mpz_neg(mpq_numref(cal_value285),mpq_numref(cal_value285));
    mpz_ui_pow_ui(mpq_denref(cal_value285),10,cal_digits168);mpq_canonicalize(cal_value285);
}
static void cal_start_entry285(void)
{
    if(!cal_op168)cal_repeat168=0;
    mpq_set_ui(cal_value285,0,1);mpz_set_ui(cal_entry285,0);
    cal_decimal168=cal_new168=cal_negative239=0;cal_digits168=0;
}
static void cal_apply285(mpq_srcptr a,mpq_srcptr b,unsigned op)
{
    switch(op){case '+':mpq_add(cal_value285,a,b);break;case '-':mpq_sub(cal_value285,a,b);break;
    case '*':mpq_mul(cal_value285,a,b);break;case '/':
        if(!mpq_sgn(b)){cal_error168=1;return;}mpq_div(cal_value285,a,b);break;
    default:mpq_set(cal_value285,b);break;}
}
static void cal_finish_entry285(void)
{
    cal_negative239=cal_decimal168=0;cal_digits168=0;cal_new168=cal_entered168=1;
}
static void cal_input168(unsigned ch)
{
    cal_init285();
    if(ch=='C'||ch=='c'){cal_reset168();return;}
    if(ch=='M'){cal_clear_memory168();return;}
    if(ch=='E'){mpq_set_ui(cal_value285,0,1);mpz_set_ui(cal_entry285,0);cal_error168=cal_decimal168=cal_negative239=cal_new168=0;cal_digits168=0;cal_entered168=1;return;}
    if(cal_error168)return;
    if(ch=='R'){mpq_set(cal_value285,cal_memory285);cal_finish_entry285();return;}
    if(ch=='S'){mpq_set(cal_memory285,cal_value285);return;}
    if(ch=='m'){mpq_add(cal_memory285,cal_memory285,cal_value285);return;}
    if(ch=='.'||(ch>='0'&&ch<='9')){
        if(cal_new168)cal_start_entry285();
        cal_entered168=1;
        if(ch=='.'){cal_decimal168=1;return;}
        if(cal_decimal168){if(cal_digits168==(unsigned long)-1){cal_error168=1;return;}cal_digits168++;}
        mpz_mul_ui(cal_entry285,cal_entry285,10);mpz_add_ui(cal_entry285,cal_entry285,ch-'0');cal_entry_value285();return;
    }
    if(ch==8){
        if(!cal_new168){
            if(cal_decimal168&&!cal_digits168)cal_decimal168=0;
            else {mpz_tdiv_q_ui(cal_entry285,cal_entry285,10);if(cal_digits168)cal_digits168--;}
            cal_entry_value285();
        }return;
    }
    if(ch=='N'){
        mpq_neg(cal_value285,cal_value285);cal_negative239=mpq_sgn(cal_value285)<0||(!mpq_sgn(cal_value285)&&!cal_negative239);
        cal_entered168=1;return;
    }
    if(ch=='Q'){
        if(mpq_sgn(cal_value285)<0){cal_error168=1;return;}
        if(mpz_perfect_square_p(mpq_numref(cal_value285))&&mpz_perfect_square_p(mpq_denref(cal_value285))){
            mpz_sqrt(mpq_numref(cal_value285),mpq_numref(cal_value285));mpz_sqrt(mpq_denref(cal_value285),mpq_denref(cal_value285));
        }else{
            mpf_t f;mpf_init2(f,GMP285_PREC);mpf_set_q(f,cal_value285);mpf_sqrt(f,f);mpq_set_f(cal_value285,f);mpf_clear(f);
        }
        cal_finish_entry285();return;
    }
    if(ch=='I'){
        if(!mpq_sgn(cal_value285)){cal_error168=1;return;}
        mpq_inv(cal_value285,cal_value285);cal_finish_entry285();return;
    }
    if(ch=='%'){
        mpz_mul_ui(mpq_denref(cal_value285),mpq_denref(cal_value285),100);mpq_canonicalize(cal_value285);
        if(cal_op168=='+'||cal_op168=='-')mpq_mul(cal_value285,cal_value285,cal_left285);
        cal_finish_entry285();return;
    }
    if(ch==13)ch='=';
    if(ch!='+'&&ch!='-'&&ch!='*'&&ch!='/'&&ch!='=')return;
    if(cal_op168){if(cal_entered168||ch=='='){mpq_set(cal_rhs285,cal_value285);cal_repeat168=cal_op168;cal_apply285(cal_left285,cal_value285,cal_op168);}}
    else if(ch=='='&&cal_repeat168)cal_apply285(cal_value285,cal_rhs285,cal_repeat168);
    mpq_set(cal_left285,cal_value285);cal_op168=ch=='='?0:ch;cal_new168=1;cal_decimal168=cal_entered168=cal_negative239=0;cal_digits168=0;
}
static void cal_scientific285(char *d,const char *raw,mp_exp_t exp)
{
    if(*raw=='-')*d++=*raw++;
    if(!*raw){*d++='0';*d=0;return;}
    *d++=*raw++;if(*raw){*d++='.';for(unsigned i=0;*raw&&i<23;i++)*d++=*raw++;}
    *d++='e';if(exp<=0){*d++='-';d=gmp285_unsigned(d,0ul-(unsigned long)exp+1ul);}
    else{*d++='+';d=gmp285_unsigned(d,(unsigned long)exp-1ul);}*d=0;
}
#ifdef REDE_GMP32
#define CAL_GMP_NAME286 "GMP32"
#else
#define CAL_GMP_NAME286 "GNU GMP"
#endif
static void cal_view168(panel159_wire *w)
{
    cal_init285();cp(w->status,96,CAL_GMP_NAME286 " | exact rational arithmetic");
    w->lines[1][0]=0;if(mpq_sgn(cal_memory285))cp(w->lines[1],48,"M");
    if(cal_error168){cp(w->lines[0],48,"Arithmetic error");return;}
    char *d=w->lines[0];
    if(!mpz_cmp_ui(mpq_denref(cal_value285),1)){
        char *s=mpz_get_str(0,10,mpq_numref(cal_value285));size_t n=gmp285_len(s);
        if(n<47)cp(d,48,s);
        else{cal_scientific285(d,s,(mp_exp_t)(n-(*s=='-')));cp(w->status,96,CAL_GMP_NAME286 " | abbreviated display, exact value retained");}
        gmp285_free(s);
    }else{
        mpf_t f;mpf_init2(f,GMP285_PREC);mpf_set_q(f,cal_value285);
        char *s=gmp285_float_text(f,30);
        if(s&&gmp285_len(s)<48)cp(d,48,s);
        else{mp_exp_t exp;char *raw=mpf_get_str(0,&exp,10,24,f);cal_scientific285(d,raw,exp);gmp285_free(raw);}
        gmp285_free(s);mpf_clear(f);
        cp(w->status,96,CAL_GMP_NAME286 " | rounded decimal display");
    }
    if(!mpq_sgn(cal_value285)&&cal_negative239)cp(d,48,"-0");
    if(cal_decimal168&&!cal_new168&&cal_digits168<40){
        unsigned n=(unsigned)gmp285_len(d),frac=0;int dot=0,scientific=0;
        for(unsigned i=0;i<n;i++){if(d[i]=='e')scientific=1;if(dot)frac++;if(d[i]=='.')dot=1;}
        if(!scientific&&n+(!dot)+(cal_digits168>frac?cal_digits168-frac:0)<48){
            if(!dot)d[n++]='.';
            while(frac<cal_digits168){d[n++]='0';frac++;}d[n]=0;
        }
    }
}
