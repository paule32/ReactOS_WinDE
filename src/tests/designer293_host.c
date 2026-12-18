#define FIXTURE_ONLY243
#include "dbf242_host.c"
static unsigned char source293[4*1024*1024];
int main(void)
{
    FILE *f=fopen("MASS.WFM","rb");assert(f);
    unsigned n=fread(source293,1,sizeof source293-1,f);
    assert(n && feof(f) && !fclose(f));
    send(0,0,0);send(MDI_KEY,0,0x52);
    assert(edit241.design);leave273();
    assert(replace243(0,edit241.n,source293,n));
    toggle273();assert(edit241.design);
    Form273 *d=edit241.design;
    assert(d->count==8192 && d->capacity293>=8192);
    assert(!strcmp(d->buttons[8191].path,"THIS.C8192"));
    assert(!strcmp(d->buttons[8191].handler,"Click8192"));
    tool273(d,1);assert(!d->adding && strstr(message,"8192"));
    d->selected=8191;edit241.dock.treeTop=8180;
    send(1,748,522);
    assert(d->bar276[0].range>8000);
    edit241.dock.treeTop=d->bar276[0].range;
    send(MDI_WHEEL,0,0);
    tap242(TREE275,8191,0);assert(d->selected==8191);
    toggle273();assert(!edit241.design);toggle273();
    assert(edit241.design && edit241.design->count==8192 && edit241.design->selected==8191);
    /* Simulate the paged value-only replies of a live runtime. */
    out=&packet;
    run240 first={.file=0,.form=0,.count=16,.position={.generation=9,.control_total293=8192,.control_next293=17},.width=1000,.height=1000};
    for(int i=0;i<16;i++)first.buttons[i].id=i+1;
    received(&first);
    assert(packet.run.action==RUN_PAGE293 && run_loaded293[0]==16);
    for(unsigned at=16;at<8192;at+=16){
        run240 r=packet.run;
        assert(r.action==RUN_PAGE293 && r.target==at+1 && r.position.generation==9);
        r.count=16;r.position.control_total293=8192;r.position.control_next293=at+17;
        for(int i=0;i<16;i++)r.buttons[i].id=at+i+1;
        packet.run.action=0;page_reply293(&r);
    }
    assert(!packet.run.action && run_loaded293[0]==8192 && run_controls293[0][8191].id==8192);
    clear_controls293(0);assert(!run_controls293[0]);
    received(&first);
    run240 bad=packet.run;bad.count=1;bad.position.control_total293=8192;bad.position.control_next293=18;
    packet.run.action=0;page_reply293(&bad);
    assert(runs[0].failed && !run_controls293[0]);
    puts("Project 293: designer, 8192 controls, last tree item, reopen, 512 MDI pages and last ID OK");
    return 0;
}
