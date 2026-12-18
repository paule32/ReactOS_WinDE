#define main source262_main
#include "dbasew262_host.c"
#undef main
static char source294[4*1024*1024];
static FILE *trace;
static void record(void){assert(fwrite(&call,sizeof call,1,trace)==1);}
static void event294(unsigned id,unsigned rev)
{
    call=(run240){.action=RUN_CLICK,.target=id,.position.revision294=rev};
    interpret(&call);assert(!call.failed);record();
}
static unsigned pages294(void)
{
    unsigned n=call.count,packets=1,gen=call.position.generation,rev=call.position.revision294;
    unsigned base=call.position.base294,delta=call.position.delta294;
    unsigned total=delta?call.position.changes294:call.position.control_total293;
    int form=call.form;
    while(n<total){
        unsigned cursor=call.position.control_next293;
        call=(run240){.action=RUN_PAGE293,.form=form,.target=cursor,
            .position={.generation=gen,.revision294=rev,.base294=base,.delta294=delta}};
        interpret(&call);assert(!call.failed && call.count>0 && call.count<=16);
        assert(call.position.revision294==rev && call.position.delta294==delta);
        record();n+=call.count;packets++;
    }
    assert(n==total);return packets;
}
int main(void)
{
    mallopt(M_MMAP_MAX,0);
    FILE *f=fopen("DELTA.WFM","rb");assert(f);
    assert(fread(source294,1,sizeof source294-1,f)>0 && feof(f) && !fclose(f));
    trace=fopen("delta294.bin","wb");assert(trace);
    files262[1]=source294;start(1,0);record();
    assert(call.position.control_total293==8192 && !call.position.delta294 && call.position.revision294);
    assert(pages294()==512);
    event294(1,call.position.revision294);
    assert(call.position.delta294 && call.position.changes294==1 && call.count==1 && call.buttons[0].id==8192);
    assert(!strcmp(call.buttons[0].text,"last changed"));
    for(unsigned i=1;i<RUN_PAGE_SIZE293;i++)assert(!call.buttons[i].id && !call.buttons[i].text[0]);
    assert(pages294()==1);
    event294(2,call.position.revision294);
    assert(call.position.delta294 && call.position.changes294==33 && call.count==16);
    unsigned rev=call.position.revision294,base=call.position.base294,gen=call.position.generation;
    int form=call.form;
    run240 stale={.action=RUN_PAGE293,.form=form,.target=16,
        .position={.generation=gen,.revision294=rev+1,.base294=base,.delta294=1}};
    interpret(&stale);assert(stale.failed);
    assert(pages294()==3);
    event294(3,call.position.revision294);
    assert(call.position.delta294 && !call.count && !call.position.changes294 && pages294()==1);
    /* Identical text (including a shorter label) must not be sent again. */
    event294(1,call.position.revision294);
    assert(call.position.delta294 && !call.count && pages294()==1);
    /* An unacknowledged revision forces a new full snapshot. */
    event294(3,0);
    assert(!call.position.delta294 && pages294()==512);
    /* Actual VM topology change: free one control outside the visible event. */
    vm.objects[8192].active=0;
    event294(3,call.position.revision294);
    assert(!call.position.delta294 && call.position.control_total293==8191 && pages294()==512);
    assert(!fclose(trace));
    /* Full -> small delta -> form closes; new OPEN cannot inherit an old baseline. */
    files262[1]="f=NEW F1()\nf.ReadModal()\nf.Free()\nCLASS F1 OF FORM\nTHIS.B=NEW PUSHBUTTON(THIS)\nWITH(THIS.B)\nOnClick=class::Click\nENDWITH\nPROCEDURE Click(Sender)\nSender.Text='x'\nRETURN\nENDCLASS\n";
    start(1,0);assert(!call.position.delta294 && call.count==1);
    call=(run240){.action=RUN_CLICK,.target=1,.position.revision294=call.position.revision294};interpret(&call);
    assert(call.position.delta294 && call.count==1 && !strcmp(call.buttons[0].text,"x"));
    call=(run240){.action=RUN_RESUME,.target=0,.position.revision294=call.position.revision294};interpret(&call);
    assert(!call.failed && call.form<0 && !snapshot294 && !changed294 && !revision294);
    db_dispose262(&vm);pp_dispose262(&project_pp248);
    puts("294 VM: 8192 controls; 512 -> 1 packet for one change, 3 for 33, 1 for no changes; fallback, close OK");
    return 0;
}
