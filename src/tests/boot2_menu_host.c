/* The original menu runs against guarded VGA text memory. */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
extern void run_boot_menu(void), run_menu_loop(void), run_menu_draw(void);
extern unsigned char menuFlag;
/* The after-guard is part of the array so its address is guaranteed. */
uint16_t screen[2000 + 16];
uint16_t rtc_hm = 0x1723, rtc_s = 0x1100, key_value;
unsigned char rtc_error, key_pending, chosen, boot_graphics220=1;
static void key(uint16_t value)
{
    key_value = value;
    key_pending = 1;
    run_menu_loop();
    assert(!key_pending);
}
static void text(int row, int col, const char *s)
{
    for (; *s; s++, col++)
        assert((screen[row * 80 + col] & 255) == (unsigned char)*s);
}
static void active(int n)
{
    static const int rows[] = {7, 9, 11, 12};
    assert(menuFlag == n);
    for (int i = 0; i < 4; i++)
        assert((screen[rows[i] * 80 + 16] >> 8) == (i + 1 == n ? 0x2f : 0x1f));
}
int main(void)
{
    for (int i = 2000; i < 2016; i++)
        screen[i] = 0x55aa;
    run_boot_menu();
    active(1);
    assert(screen[80] == 0x1fb1);
    assert(screen[0] == 0x07db);
    assert(screen[24 * 80] == 0x07db);
    assert(screen[5 * 80 + 10] == 0x1ec9);
    assert(screen[5 * 80 + 69] == 0x1ebb);
    text(4, 30, " -=< dBASE 2026 >=- ");
    text(0, 71, "17:23:11");
    text(7, 16, " Start dBase 2026 Text-Mode 80x25");
    text(12, 16, " Start Commodore AMIGA 500 Simulator");
    assert((screen[18 * 80 + 6] >> 8) == 0x20);
    key(0x4800);
    active(4);
    key(0x5000);
    active(1);
    key(0x50e0);
    active(2);
    key(0x5000);
    active(3);
    key(0x5000);
    active(4);
    key(0x5000);
    active(1);
    for (int n = 1; n <= 4; n++)
    {
        key((uint16_t)(0x0200 | ('0' + n)));
        assert(chosen == n);
        run_menu_draw();
        active(n);
        key(0x1c0d);
        assert(chosen == n);
    }
    rtc_hm = 0x2359;
    rtc_s = 0x5900;
    run_menu_loop();
    text(0, 71, "23:59:59");
    rtc_error = 1;
    rtc_hm = 0;
    rtc_s = 0;
    run_menu_loop();
    text(0, 71, "23:59:59");
    rtc_error = 0;
    run_menu_loop();
    text(0, 71, "00:00:00");
    for (int i = 2000; i < 2016; i++)
        assert(screen[i] == 0x55aa);
    boot_graphics220=0;
    run_menu_draw();
    assert(menuFlag==1);
    for(int row=9;row<=12;row++)if(row!=10)assert((screen[row*80+16]>>8)==0x18);
    chosen=0;key(0x4800);key(0x5000);assert(menuFlag==1);
    for(int n=2;n<=4;n++){key((uint16_t)('0'+n));assert(!chosen&&menuFlag==1);}
    key(0x1c0d);assert(chosen==1);
    puts("Boot2 host: original screen, navigation, four targets, clock and bounds OK");
    return 0;
}
