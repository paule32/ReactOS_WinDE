#define FIXTURE_ONLY243
#include "dbf242_host.c"
static FILE *trace;
static run240 read294(void){run240 r;assert(fread(&r,sizeof r,1,trace)==1);return r;}
static run240 replay294(unsigned expected)
{
    run240 r=read294(),first=r;
    out->run.action=0;received(&r);
    unsigned pages=1;
    while(out->run.action==RUN_PAGE293){
        run240 req=out->run;
        r=read294();
        assert(r.action==req.action && r.target==req.target && r.form==req.form &&
               r.position.revision294==req.position.revision294 && r.position.base294==req.position.base294 &&
               r.position.delta294==req.position.delta294);
        out->run.action=0;page_reply293(&r);pages++;
    }
    assert(pages==expected && !runs[0].failed);
    return first;
}
int main(void)
{
    send(0,0,0);out=&packet;
    trace=fopen("delta294.bin","rb");assert(trace);
    replay294(512);assert(run_loaded293[0]==8192);
    run_control293 *ptr=run_controls293[0];
    unsigned rev=runs[0].position.revision294;
    request(0,RUN_CLICK,1);assert(out->run.position.revision294==rev);
    run240 one=replay294(1);
    assert(run_controls293[0]==ptr && !strcmp(ptr[8191].text,"last changed") && ptr[0].id==1);
    assert(runs[0].position.revision294==one.position.revision294);
    replay294(3);
    for(unsigned i=99;i<132;i++)assert(!strcmp(ptr[i].text,"batch"));
    replay294(1);replay294(1);assert(run_controls293[0]==ptr);
    replay294(512);replay294(512);assert(run_loaded293[0]==8191);
    assert(fgetc(trace)==EOF && !fclose(trace));
    /* Replay an old delta must fail closed instead of changing a new model. */
    received(&one);assert(runs[0].failed && !run_controls293[0]);
    /* Small forms store a complete model inline. Test empty and paged metadata. */
    run240 small={.form=0,.count=2,.position={.generation=4,.control_total293=2,.revision294=10}};
    small.buttons[0].id=1;small.buttons[1].id=2;
    strcpy(small.buttons[0].text,"unchanged");strcpy(small.buttons[1].text,"old");
    out->run.action=0;received(&small);assert(runs[0].position.revision294==10);
    run240 d={.form=0,.count=1,.position={.generation=4,.control_total293=2,.control_next293=1,
        .revision294=11,.base294=10,.delta294=1,.changes294=1}};
    d.buttons[0].id=2;strcpy(d.buttons[0].text,"new");received(&d);
    assert(!runs[0].failed && runs[0].count==2 && !strcmp(runs[0].buttons[0].text,"unchanged") &&
           !strcmp(runs[0].buttons[1].text,"new"));
    d.position.base294=11;d.position.revision294=12;d.count=0;d.position.changes294=d.position.control_next293=0;
    d.position.log_total=1;
    received(&d);assert(!runs[0].failed && runs[0].count==2 && !strcmp(runs[0].buttons[1].text,"new"));
    assert(out->run.action==RUN_LOG285 && out->run.target==0);
    out->run.action=0;d.position.log_total=0;
    d.position.base294=12;d.position.revision294=13;d.count=1;d.position.changes294=d.position.control_next293=1;
    d.buttons[0].id=99;received(&d);assert(runs[0].failed);
    /* Duplicate IDs across delta pages are rejected. */
    run240 full={.form=0,.count=16,.position={.generation=5,.control_total293=18,.control_next293=17,.revision294=20}};
    for(int i=0;i<16;i++)full.buttons[i].id=i+1;
    received(&full);run240 next=out->run;next.count=2;next.position.control_total293=18;next.position.control_next293=19;
    next.buttons[0].id=17;next.buttons[1].id=18;out->run.action=0;page_reply293(&next);
    assert(run_loaded293[0]==18);
    full.position.delta294=1;full.position.base294=20;full.position.revision294=21;
    full.position.changes294=18;full.position.control_next293=16;received(&full);
    assert(out->run.action==RUN_PAGE293);
    next=out->run;next.count=2;next.position.control_total293=18;next.position.changes294=18;next.position.control_next293=18;
    next.buttons[0].id=16;next.buttons[1].id=18;out->run.action=0;page_reply293(&next);
    assert(runs[0].failed && !run_controls293[0]);
    puts("294 MDI: real wire trace replay, small model, stale and malformed deltas rejected");
    return 0;
}
