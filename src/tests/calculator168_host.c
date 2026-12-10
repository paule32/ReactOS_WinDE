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
    result("Arithmetic error");
    key('C');
    result("0");
    w.op = 2;
    w.a = 107;
    assert(!panel_entry159(&w));
    result("7");
    return 0;
}
