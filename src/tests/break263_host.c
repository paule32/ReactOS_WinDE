/* Same PE entry and file service fixture as the DO and large-source tests. */
#define main large_source262
#include "dbasew262_host.c"
#undef main
#include "../drivers/usb/hid_keyboard.h"

static unsigned polls, target;
static unsigned stop263(void) { return ++polls == target; }
static void arm(unsigned at) { polls = 0; target = at; }
static void stopped(void)
{
    assert(!call.failed && call.form == ABORTED_FORM263 && !call.count);
    assert(!vm.exec.call_depth && !vm.do_depth && !vm.object_count);
    assert(!vm.blocks262 && !vm.banks262 && !vm.scopes262);
    assert(!project_pp248.depth && !project_pp248.runs);
    assert(!interrupted263 && polls == target);
}
static void usb_break(void)
{
    const unsigned modifiers[] = {0, 1, 16};
    for (unsigned i = 0; i < sizeof modifiers / sizeof modifiers[0]; ++i)
    {
        unsigned mod = modifiers[i];
        hid_keyboard k = {0};
        unsigned char r[8] = {mod,0,72};
        hid_event event;
        hid_report(&k,r,1);
        int found = 0;
        while (hid_next(&k,1,&event))
            if (event.scan == 0x46 && (event.flags & 0x23) == 0x22) ++found;
        assert(found == !!mod && !k.repeat);
    }
}
int main(void)
{
    mallopt(M_MMAP_MAX,0);
    usb_break();
    test_poll263 = stop263;
    arm(0);
    files262[0] = "i=0\nWHILE i<600000\ni++\nENDWHILE\n? i";
    start(0,0);
    assert(vm.exec.steps > 500000 && !strcmp(call.output[0],"600000"));
    files262[0] = "? 'started'\nDO child\n? 'bad'";
    files262[2] = "TRY\nWHILE .T.\nENDWHILE\nCATCH(Exception E)\n? 'caught'\nFINALLY\n? 'bad'\nENDTRY";
    arm(64);
    start(0,0);
    stopped();
    assert(call.lines == 1 && !strcmp(call.output[0],"started"));
    files262[0] = "? test()\nFUNCTION test()\nWHILE .T.\nENDWHILE\nRETURN 5";
    arm(32);
    start(0,0);
    stopped();
    files262[1] = "f=NEW FORM()\nf.ReadModal()\nWHILE .T.\nENDWHILE";
    arm(0);
    start(1,0);
    assert(call.form >= 0);
    call.action = RUN_RESUME;
    call.target = call.form;
    arm(20);
    interpret(&call);
    stopped();
    arm(0);
    start(1,0);
    call.action = RUN_ABORT263;
    arm(0);
    interpret(&call);
    stopped();
    char *large = malloc(1000001);
    memset(large,'\n',1000000);
    large[1000000] = 0;
    files262[0] = large;
    arm(8);
    start(0,0);
    stopped();
    free(large);
    arm(0);
    files262[0] = "? 42";
    start(0,0);
    assert(!strcmp(call.output[0],"42"));
    db_dispose262(&vm);
    pp_dispose262(&project_pp248);
    puts("DBASEW 263: long loop, DO/TRY, function, modal, preprocessing, restart and USB OK");
    return 0;
}
