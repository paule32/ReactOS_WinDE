#include <assert.h>
#include <string.h>
#define APP160_ROLE 9
#include "../userland/win32/apps160.c"
static panel159_wire w;
static void key(unsigned a)
{
    w.version = PANEL159_ABI;
    w.kind = 9;
    w.op = 3;
    w.a = a;
    assert(!panel_entry159(&w));
}
static void seq(const char *s)
{
    while (*s)
        key((unsigned char)*s++);
}
static void result(const char *s)
{
    assert(!strcmp(w.lines[0], s));
}
int main(void)
{
    w.version = PANEL159_ABI;
    w.kind = 9;
    w.op = 0;
    assert(!panel_entry159(&w));
    result("0");
    seq("12.5+7.25=");
    result("19.75");
    key('=');
    result("27");
    seq("C2+9Q+1=");
    result("6");
    seq("C2+3=7=");
    result("7");
    seq("C2+*3=");
    result("6");
    seq("C7/2=");
    result("3.5");
    seq("C9Q");
    result("3");
    seq("C4I");
    result("0.25");
    seq("C200+10%=");
    result("220");
    seq("C5S C2mR");
    result("7");
    key('M');
    key('R');
    result("0");
    seq("C123");
    key(8);
    result("12");
    key('N');
    result("-12");
    key('E');
    result("0");
    seq("C2/0=");
    result("Arithmetic error");
    seq("C999999");
    result("999999");
#ifdef REDE_GMP285
    seq("C2147483647+1="); result("2147483648");
    seq("CN2147483648-1="); result("-2147483649");
    seq("C2000000000*2000000000="); result("4000000000000000000");
    seq("C123456789012345678901234567890+1="); result("123456789012345678901234567891");
    seq("C1/3=*3="); result("1");
    seq("C0.00000000000000000000000001*100000000000000000000000000="); result("1");
    seq("C2Q"); assert(!strncmp(w.lines[0],"1.4142135623730950488",21));
    seq("C1000000000000000000000000000000000000000000000000000000000000000000000*2=");
    assert(strchr(w.lines[0],'e'));
    seq("/2="); assert(mpz_sizeinbase(mpq_numref(cal_value285),10)>60 && mpz_cmp_ui(mpq_denref(cal_value285),1)==0);
#else
    seq("C2147483647"); result("2147483647");
    seq("+1="); result("Arithmetic error");
    seq("CN2147483648"); result("-2147483648");
    seq("-1="); result("Arithmetic error");
    seq("C0-2147483647=-1="); result("-2147483648");
    key('N'); result("Arithmetic error");
    seq("C2147483648"); result("Arithmetic error");
    seq("C2000000000*0.5="); result("1000000000");
    seq("C2000000000*2000000000="); result("Arithmetic error");
    seq("C2147483647/2147483647="); result("1");
    seq("CN2147483648/1="); result("-2147483648");
    seq("CN2147483648/1N="); result("Arithmetic error");
    seq("C2147483647Q"); result("46340.95");
    seq("C2147483646.9999"); result("2147483646.9999");
    key(8); result("2147483646.999");
    seq("C2000000000-50%="); result("1000000000");
    seq("C2147483647S C1m"); result("Arithmetic error");
#endif
    key('C');
    result("0");
    w.op = 2;
    w.a = 107;
    assert(!panel_entry159(&w));
    result("7");
    return 0;
}
