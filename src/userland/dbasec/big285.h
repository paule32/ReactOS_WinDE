/* Immutable VM-owned GMP values: aliases, parameters and object fields share
 * values without mutating them. Collect unreachable values between top-level
 * statements; nested evaluation retains its temporaries until return. */
#include "../../common/gmp285.h"
typedef struct db_big285 {
    struct db_big285 *next;
    int kind, mark;
    union { mpz_t z; mpf_t f; } u;
} db_big285;
static int big_kind285(int kind){return kind==VAL_BIGINT285||kind==VAL_BIGFLOAT285;}
static int big_numeric285(const db_value *v){return v->kind==VAL_INT||big_kind285(v->kind);}
static db_big285 *big_new285(db_program *p,int kind,mp_bitcnt_t precision)
{
    gmp285_init();
    db_big285 *b=gmp285_alloc(sizeof *b);
    if(!b)return 0;
    b->kind=kind;b->mark=0;b->next=p->big285;p->big285=b;
    if(kind==VAL_BIGINT285)mpz_init(b->u.z);else mpf_init2(b->u.f,precision);
    return b;
}
static void big_free285(db_big285 *b)
{
    if(b->kind==VAL_BIGINT285)mpz_clear(b->u.z);else mpf_clear(b->u.f);
    gmp285_free(b);
}
static void big_clear285(db_program *p)
{
    while(p->big285){db_big285 *b=p->big285;p->big285=b->next;big_free285(b);}
}
static void big_mark285(int kind,db_big285 *b){if(big_kind285(kind)&&b)b->mark=1;}
static void big_collect285(db_program *p)
{
    if(!p->big285||p->exec.call_depth||p->exec.eval_base||p->do_depth)return;
    for(unsigned i=0;i<p->exec.var_count;i++)big_mark285(p->exec.vars[i].kind,p->exec.vars[i].big);
    for(unsigned i=0;i<p->exec.local_count;i++)big_mark285(p->exec.locals[i].kind,p->exec.locals[i].big);
    for(unsigned i=0;i<p->member_count;i++)big_mark285(p->members[i].kind,p->members[i].big);
    big_mark285(p->exec.result.kind,p->exec.result.big);
    db_big285 **link=&p->big285;
    while(*link){db_big285 *b=*link;if(!b->mark){*link=b->next;big_free285(b);}else{b->mark=0;link=&b->next;}}
}
static mp_bitcnt_t big_precision285(const db_value *v)
{return v->kind==VAL_BIGFLOAT285?mpf_get_prec(v->big->u.f):0;}
static void big_to_z285(mpz_ptr z,const db_value *v)
{
    if(v->kind==VAL_BIGINT285)mpz_set(z,v->big->u.z);
    else if(v->kind==VAL_BIGFLOAT285)mpz_set_f(z,v->big->u.f);
    else mpz_set_si(z,v->number);
}
static void big_to_f285(mpf_ptr f,const db_value *v)
{
    if(v->kind==VAL_BIGFLOAT285)mpf_set(f,v->big->u.f);
    else if(v->kind==VAL_BIGINT285)mpf_set_z(f,v->big->u.z);
    else mpf_set_si(f,v->number);
}
static int big_truth285(const db_value *v)
{
    return v->kind==VAL_BIGINT285?mpz_sgn(v->big->u.z)!=0:
        v->kind==VAL_BIGFLOAT285?mpf_sgn(v->big->u.f)!=0:v->number!=0;
}
static int big_compare285(const db_value *a,const db_value *b)
{
    int c=0;
    if(a->kind==VAL_BIGFLOAT285){
        if(b->kind==VAL_BIGFLOAT285)c=mpf_cmp(a->big->u.f,b->big->u.f);
        else if(b->kind==VAL_BIGINT285)c=mpf_cmp_z(a->big->u.f,b->big->u.z);
        else c=mpf_cmp_si(a->big->u.f,b->number);
    }else if(b->kind==VAL_BIGFLOAT285)return -big_compare285(b,a);
    else if(a->kind==VAL_BIGINT285){
        c=b->kind==VAL_BIGINT285?mpz_cmp(a->big->u.z,b->big->u.z):mpz_cmp_si(a->big->u.z,b->number);
    }else if(b->kind==VAL_BIGINT285)return -big_compare285(b,a);
    else c=(a->number>b->number)-(a->number<b->number);
    return (c>0)-(c<0);
}
static int big_result285(db_value *v,db_big285 *b,db_exception *e,unsigned line)
{
    if(!b)return raise_at(e,line,"Not enough memory for GMP value");
    *v=(db_value){.kind=b->kind,.big=b};return 1;
}
static int big_binary285(db_program *p,db_value *a,const db_value *b,unsigned op,db_exception *e,unsigned line)
{
    if(!big_numeric285(a)||!big_numeric285(b))return raise_type(e,line,DB_TYPE_ERROR,"Numeric operands required");
    if(op==OP_DIV&&!big_truth285(b))return raise_type(e,line,DB_DIV_ZERO,"Division by zero");
    mp_bitcnt_t prec=big_precision285(a),other=big_precision285(b);if(other>prec)prec=other;
    db_big285 *result=big_new285(p,prec?VAL_BIGFLOAT285:VAL_BIGINT285,prec);
    if(!result)return raise_at(e,line,"Not enough memory for GMP value");
    if(prec){
        mpf_t rhs;mpf_init2(rhs,prec);big_to_f285(rhs,b);big_to_f285(result->u.f,a);
        switch(op){case OP_ADD:mpf_add(result->u.f,result->u.f,rhs);break;
        case OP_SUB:mpf_sub(result->u.f,result->u.f,rhs);break;
        case OP_MUL:mpf_mul(result->u.f,result->u.f,rhs);break;
        default:mpf_div(result->u.f,result->u.f,rhs);break;}mpf_clear(rhs);
    }else{
        mpz_t rhs;mpz_init(rhs);big_to_z285(rhs,b);big_to_z285(result->u.z,a);
        switch(op){case OP_ADD:mpz_add(result->u.z,result->u.z,rhs);break;
        case OP_SUB:mpz_sub(result->u.z,result->u.z,rhs);break;
        case OP_MUL:mpz_mul(result->u.z,result->u.z,rhs);break;
        default:mpz_tdiv_q(result->u.z,result->u.z,rhs);break;}mpz_clear(rhs);
    }
    return big_result285(a,result,e,line);
}
static char *big_text285(const db_value *v)
{
    if(v->kind==VAL_BIGINT285)return mpz_get_str(0,10,v->big->u.z);
    return gmp285_float_text(v->big->u.f,0);
}
/* Preserve exact integer output: split long strings into existing VM log
 * rows. A too-small log raises an error before writing a partial value. */
static int big_log285(db_program *p,const db_value *v,int more,db_exception *e,unsigned line)
{
    char *s=big_text285(v);if(!s)return raise_at(e,line,"Not enough memory to format GMP value");
    size_t n=gmp285_len(s),at=0,room=0;
    if(more&&p->output_count)room=DB_TEXT_CAP-1-length(p->output[p->output_count-1]);
    if(n>room+(size_t)(DB_LOG_LIMIT-p->output_count)*(DB_TEXT_CAP-1)){
        gmp285_free(s);return raise_at(e,line,"Output line limit reached");
    }
    if(room){char *d=p->output[p->output_count-1]+length(p->output[p->output_count-1]);
        while(at<n&&room--)*d++=s[at++];
        *d=0;}
    while(at<n){char *d=p->output[p->output_count++];unsigned j=0;
        while(at<n&&j<DB_TEXT_CAP-1)d[j++]=s[at++];
        d[j]=0;}
    gmp285_free(s);return 1;
}
static int big_builtin285(db_program *p,const char *path,int want,unsigned argc,const db_value *args,db_value *out,db_exception *e,unsigned line)
{
    if(!want)return raise_at(e,line,"GMP function requires a result");
    if(equal(path,"BIGPOW")){
        if(argc!=2||!big_numeric285(args)||args[1].kind!=VAL_INT||args[1].number<0)
            return raise_at(e,line,"BigPow requires a number and nonnegative integer exponent");
        mp_bitcnt_t prec=big_precision285(args);
        db_big285 *b=big_new285(p,prec?VAL_BIGFLOAT285:VAL_BIGINT285,prec);
        if(!b)return raise_at(e,line,"Not enough memory for GMP value");
        if(prec){big_to_f285(b->u.f,args);mpf_pow_ui(b->u.f,b->u.f,(unsigned long)args[1].number);}
        else{big_to_z285(b->u.z,args);mpz_pow_ui(b->u.z,b->u.z,(unsigned long)args[1].number);}
        return big_result285(out,b,e,line);
    }
    if(equal(path,"BIGPRECISION")){
        if(argc!=1||args[0].kind!=VAL_BIGFLOAT285||big_precision285(args)>2147483647ul)
            return raise_at(e,line,"BigPrecision requires one BigFloat");
        *out=(db_value){.kind=VAL_INT,.number=(int)big_precision285(args)};return 1;
    }
    int floating=equal(path,"BIGFLOAT");
    if(!argc||argc>(floating?2u:1u)||(!big_numeric285(args)&&args[0].kind!=VAL_STRING)||
       (argc==2&&(args[1].kind!=VAL_INT||args[1].number<2)))
        return raise_at(e,line,"BigInteger(value) or BigFloat(value [, precision bits]) expected");
    mp_bitcnt_t prec=argc==2?(mp_bitcnt_t)args[1].number:big_precision285(args);
    if(!prec)prec=GMP285_PREC;
    db_big285 *b=big_new285(p,floating?VAL_BIGFLOAT285:VAL_BIGINT285,prec);
    if(!b)return raise_at(e,line,"Not enough memory for GMP value");
    if(args[0].kind==VAL_STRING){
        int invalid=floating?mpf_set_str(b->u.f,args[0].text,10):mpz_set_str(b->u.z,args[0].text,10);
        if(invalid)return raise_type(e,line,DB_TYPE_ERROR,"Invalid GMP numeric string");
    }else if(floating)big_to_f285(b->u.f,args);else big_to_z285(b->u.z,args);
    return big_result285(out,b,e,line);
}
