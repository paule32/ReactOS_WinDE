/* Compiled into DBASEW.EXE only. Each running document has its own VM. */
#include "../../common/clock152.h"
#include "../dbasec/parser.h"
#include "../dbasec/controls275.h"
#include "../dbasec/preproc218.h"
static unsigned pp_drive218 = 'C', pp_media218;
#include "../dbasec/files248.h"
static pp218 project_pp248;
static db_program vm;
static char running241[13];
#ifndef REDE_DBASEW262
#error DBASEW requires the streaming parser and preprocessor
#endif
#include "../dbasec/alloc262.h"
/* A single interpreter instance owns this latch; the kernel only supplies
   a one-shot input event. No pointer crosses the PE process boundary. */
static unsigned interrupted263;
#ifdef REDE_TEST_BREAK263
static unsigned (*test_poll263)(void);
#endif
int db_break263(void)
{
    if (!interrupted263)
    {
#ifdef _WIN32
        interrupted263 = RedePollBreak263();
#elif defined(REDE_TEST_BREAK263)
        if (test_poll263) interrupted263 = test_poll263();
#endif
    }
    return interrupted263 != 0;
}
static void source_failure262(run240 *r, const char *why)
{
    r->failed = 1;
    r->form = -1;
    r->lines = r->count = 0;
    r->position.control_total293=r->position.control_next293=0;
    copy(r->title, sizeof r->title, why);
}
static unsigned control_total293(int form)
{
    unsigned n=0;
    for(unsigned i=0;i<vm.object_count;i++) {
        db_object *o=&vm.objects[i];
        if(o->active && o->owner==form && db_button_class(&vm,o->class_id)) n++;
    }
    return n;
}
/* Deterministic wire representation: zero string tails before comparing. */
static run_control293 control294(unsigned i)
{
    db_object *o=&vm.objects[i];
    run_control293 c={.id=i,.kind=kind275(o->class_id),.state=o->state275,
        .x=o->x,.y=o->y,.w=o->w,.h=o->h};
    copy(c.text,sizeof c.text,o->text);
    return c;
}
static void controls_page293(run240 *r,unsigned start)
{
    unsigned i=start;
    for (; i<vm.object_count && (unsigned)r->count<RUN_PAGE_SIZE293; i++) {
        db_object *o=&vm.objects[i];
        if (!o->active || o->owner!=r->form || !db_button_class(&vm,o->class_id)) continue;
        r->buttons[r->count++]=control294(i);
    }
    r->position.control_next293=i;
}
/* One snapshot per runtime process. Changes use ordered snapshot indices, not
 * user addresses. Structural changes and unknown revisions use a full reply. */
static run_control293 *snapshot294;
static uint16_t *changed294;
static unsigned capacity294,count294,revision294,serial294,generation294,file294;
static unsigned changes294,base294,delta294;
static int form294=-1;
static void reset294(void)
{
    release262(snapshot294);release262(changed294);
    snapshot294=0;changed294=0;capacity294=count294=revision294=0;
    changes294=base294=delta294=0;form294=-1;
}
static int equal_control294(const run_control293 *a,const run_control293 *b)
{
    const unsigned char *x=(const unsigned char *)a,*y=(const unsigned char *)b;
    for(unsigned i=0;i<sizeof *a;i++)if(x[i]!=y[i])return 0;
    return 1;
}
static void delta_page294(run240 *r,unsigned start)
{
    r->position.delta294=1;r->position.base294=base294;
    r->position.revision294=revision294;r->position.changes294=changes294;
    r->position.control_total293=count294;
    r->count=0;
    for(unsigned i=0;i<RUN_PAGE_SIZE293;i++)r->buttons[i]=(run_control293){0};
    while(start<changes294 && (unsigned)r->count<RUN_PAGE_SIZE293)
        r->buttons[r->count++]=snapshot294[changed294[start++]];
    r->position.control_next293=start;
}
static void snapshot_reply294(run240 *r,unsigned acknowledged)
{
    r->position.revision294=r->position.base294=r->position.delta294=r->position.changes294=0;
    if(r->failed || r->form<0){reset294();return;}
    unsigned total=r->position.control_total293;
    if(total>DB_FORM_COMPONENTS293){reset294();return;}
    int same=revision294 && acknowledged==revision294 && form294==r->form &&
        generation294==r->position.generation && file294==r->file && count294==total;
    if(total>capacity294){
        reset294();same=0;
        unsigned cap=16;
        while(cap<total)cap*=2;
        snapshot294=allocate262(cap*sizeof *snapshot294);
        changed294=allocate262(cap*sizeof *changed294);
        if(!snapshot294 || !changed294){reset294();return;}
        capacity294=cap;
    }
    unsigned n=0;changes294=0;
    for(unsigned i=0;i<vm.object_count;i++){
        db_object *o=&vm.objects[i];
        if(!o->active || o->owner!=r->form || !db_button_class(&vm,o->class_id))continue;
        run_control293 c=control294(i);
        if(same){
            if(snapshot294[n].id!=c.id)same=0;
            else if(!equal_control294(&snapshot294[n],&c))changed294[changes294++]=(uint16_t)n;
        }
        snapshot294[n++]=c;
    }
    base294=same?revision294:0;delta294=(unsigned)same;
    if(!same)changes294=0;
    if(++serial294==0)++serial294;
    revision294=serial294;count294=total;form294=r->form;
    generation294=r->position.generation;file294=r->file;
    r->position.revision294=revision294;
    if(same)delta_page294(r,0);
}
static void execute_request263(run240 *r)
{
    unsigned file = r->file;
    if (file > 1)
        return;
    if (r->action == RUN_OPEN)
    {
#ifdef REDE_DBRUN267
        if (r->target == COMMAND268)
        {
            db_dispose262(&vm);
            pp_dispose262(&project_pp248);
            const char *error = read_command268(r->path, (unsigned char)r->path[0], 0);
            if (error)
            {
                source_failure262(r, error);
                return;
            }
            const char *name = r->path;
            for (const char *p = name; *p; p++)
                if (*p == '/') name = p + 1;
            copy(running241, sizeof running241, name);
        }
        else
            short241(running241,r->path[0]?r->path:fatnames[file]);
        if (r->target==DIRECT267){
            char root[256]="C:/", path[256];
            unsigned pos=3;
            if(!valid241(file,r->path)||!pp_fat_display218(root,&pos,r->path)||
               !name267(root,path)||!pp_read_path266('C',0,path,0x7fffffffu,&image267.data,&image267.size)){
                source_failure262(r,"No WIN32 bytecode. Use F2 to compile.");
                return;
            }
            wire267.mode=DB_EXPLICIT267;
        }
        if(!image267.data||!launch267(&vm,&project_pp248)){
            source_failure262(r,decode_error268 ? decode_error268 : "Missing bytecode");return;
        }
#else
        int local;
#ifdef REDE_BC267
        reset_image267();discard_previous267();
#endif
        const char *name = r->path[0] ? r->path : fatnames[file];
        db_dispose262(&vm);
        pp_dispose262(&project_pp248);
#if defined(REDE_BC267) && defined(_WIN32)
        /* The project manager saves edited documents before RUN_OPEN. A
           strictly current disk cache needs no source allocation or read. */
        if(valid241(file,name) && fat_call(R54_MOUNT,"",0,0,0)>=0){
            char candidate[256]="C:/";unsigned at=3;
            if(pp_fat_display218(candidate,&at,name) && probe267(candidate,0,0,0)){
                short241(running241,name);return;
            }
        }
#endif
        int n = read_named241(file, name, 0, PP218_CAP, &local);
        if (n < 1)
        {
            source_failure262(r, n ? "Cannot open source file" : "Source file is empty");
            return;
        }
        unsigned char *source = allocate262((unsigned)n);
        if (!source)
        {
            source_failure262(r, "Not enough memory to load source");
            return;
        }
        int origin = local;
        if (read_named241(file, name, source, n, &local) != n || local != origin)
        {
            release262(source);
            source_failure262(r, "Source changed or could not be read completely");
            return;
        }
        short241(running241, name);
        char root[256] = "C:/";
        unsigned pos = 3;
        if (local)
            pp_fat_display218(root, &pos, name);
        else
        {
            copy(root, sizeof root, "D:/WIN32/PROJECT/");
            append(root, sizeof root, running241);
        }
#ifdef REDE_BC267
        if(probe267(root,source,(unsigned)n,0)){release262(source);return;}
#endif
        pp218 *pp = &project_pp248;
        pp->read = pp_read218;
        pp->release = pp_release218;
        unsigned today = RedeGetDate();
        copy(pp->date, 16, "0000-00-00");
        unsigned y = 1980 + (today >> 9), m = (today >> 5) & 15, d = today & 31;
        for (int k = 3; k >= 0; k--)
        {
            pp->date[k] = '0' + y % 10;
            y /= 10;
        }
        pp->date[5] = '0' + m / 10;
        pp->date[6] = '0' + m % 10;
        pp->date[8] = '0' + d / 10;
        pp->date[9] = '0' + d % 10;
        clock_format152(r->target,pp->time);
        int state = pp218_run(pp, root, source, (unsigned)n, 0);
        vm.stream262 = pp;
        int parsed = state == PP218_OK &&
                     db_parse(&vm, (const unsigned char *)pp->out, pp->used);
        vm.stream262 = 0;
        pp218_abort(pp);
        release262(source);
        /* Parser references now point only into VM blocks. Release source
           before the first DO or a modal form that can stay open indefinitely. */
        if (state != PP218_OK || pp->error[0])
        {
            source_failure262(r, pp->error);
            db_dispose262(&vm);
            pp_dispose262(pp);
            return;
        }
        if (parsed)
        {
#ifdef REDE_BC267
            if(!finish267(&vm,pp,local))source_failure262(r,"Cannot create bytecode");
            db_dispose262(&vm);pp_dispose262(pp);return;
#else
            connect_do248(&vm, pp);
            db_execute(&vm);
#endif
        }
#endif
    }
    else if (r->action == RUN_CLICK && (r->target & 65535u) < vm.object_count)
    {
        int id = r->target & 65535u;
        db_object *o = vm.objects + id;
        if (kind275(o->class_id) == LIST275 && (r->target >> 16))
            o->state275 = ((r->target >> 16) - 1) & 255;
        db_click(&vm, id);
    }
    else if (r->action == RUN_RESUME && r->target < vm.object_count)
    {
        if (vm.exec.status == DB_WAIT_MODAL)
            db_resume_modal(&vm, (int)r->target);
        else
            vm.objects[r->target].open = 0;
    }
    *r = (run240){.file = file, .form = -1};
#ifdef REDE_DBRUN267
    r->target = wire267.mode;
#endif
    if (vm.error || vm.runtime_error)
    {
        char line[12];
        pp218_pos where =
            pp218_location(&project_pp248, vm.error ? vm.error_line : vm.runtime_line);
        digits(line, where.line);
        r->failed = 1;
        copy(r->title, sizeof r->title, "Line ");
        append(r->title, sizeof r->title, line);
        append(r->title, sizeof r->title, " - ");
        append(r->title, sizeof r->title, vm.error ? vm.error : vm.runtime_error);
        return;
    }
    for (unsigned i = 0; i < vm.object_count; i++)
        if (vm.objects[i].open)
            r->form = (int)i;
    if (vm.exec.status == DB_WAIT_MODAL)
        r->form = vm.exec.modal_object;
    if (r->form >= 0)
    {
        db_object *f = &vm.objects[r->form];
        copy(r->title, sizeof r->title, f->text);
        r->position.left = f->x;
        r->position.top = f->y;
        r->position.generation = f->generation;
        r->width = f->w;
        r->height = f->h;
        r->position.control_total293=control_total293(r->form);
        controls_page293(r,0);
    }
    else
        copy(r->title, sizeof r->title, running241);
    unsigned start = vm.output_count > 12 ? vm.output_count - 12 : 0;
    for (unsigned i = start; i < vm.output_count; i++)
        copy(r->output[r->lines++], 80, vm.output[i]);
}

static unsigned log_total285;
static void interpret(run240 *r)
{
    if(r->action==RUN_PAGE293) {
        unsigned start=r->target,file=r->file,gen=r->position.generation;
        unsigned rev=r->position.revision294,base=r->position.base294,delta=r->position.delta294;
        int form=r->form;
        *r=(run240){.action=RUN_PAGE293,.target=start,.file=file,.form=form};
        r->position.generation=gen;r->position.revision294=rev;
        r->position.base294=base;r->position.delta294=delta;
        if(file>1 || form<0 || (unsigned)form>=vm.object_count || !vm.objects[form].active ||
           !vm.objects[form].open || vm.objects[form].generation!=gen || delta>1 ||
           (rev && (rev!=revision294 || file!=file294 || form!=form294 || gen!=generation294)) ||
           delta!=delta294 || (delta && (!rev || base!=base294 || start>=changes294)) ||
           (!delta && (base || start>=vm.object_count))) {
            r->failed=1;return;
        }
        if(delta){delta_page294(r,start);return;}
        r->position.control_total293=control_total293(form);
        controls_page293(r,start);
        return;
    }
    if (r->action == RUN_LOG285)
    {
        unsigned start = r->target, file = r->file;
        *r = (run240){.action=RUN_LOG285,.file=file,.target=start,.form=-1};
        r->position.log_total=log_total285;
        if(start>log_total285){r->failed=1;return;}
        for(unsigned i=start;i<log_total285 && i-start<COMMAND_PAGE285;i++)
        {
            copy((char *)r->output+(i-start)*COMMAND_LINE285,COMMAND_LINE285,vm.output[i]);
            r->lines++;
        }
        return;
    }
    unsigned file = r->file;
    if (file > 1) return;
    interrupted263 = r->action == RUN_ABORT263;
    int entered = !db_break263();
    unsigned action=r->action;
    unsigned acknowledged=(action==RUN_CLICK || action==RUN_RESUME)?r->position.revision294:0;
    if(action==RUN_OPEN){log_total285=0;reset294();}
    if (entered) execute_request263(r);
    if(entered && (!r->failed || vm.output_count)) log_total285=vm.output_count;
    r->position.log_total=log_total285;
    /* Finish a cancelled read even if no instruction was reached. */
    if (!interrupted263 && r->failed) db_break263();
    if (!interrupted263) {snapshot_reply294(r,acknowledged);return;}
    reset294();
#ifdef REDE_BC267
    reset_image267();
#endif
    unsigned lines = (!entered && action == RUN_OPEN) ? 0 : vm.output_count;
    *r = (run240){.file = file, .form = ABORTED_FORM263};
    if (interrupted263 != 1)
        source_failure262(r, "Keyboard interrupt service unavailable");
    else
    {
        copy(r->title, sizeof r->title, "Stopped by Ctrl+Break");
        unsigned first = lines > 12 ? lines - 12 : 0;
        for (unsigned k = first; k < lines; ++k)
            copy(r->output[r->lines++], 80, vm.output[k]);
    }
    log_total285=lines;
    r->position.log_total=lines;
    db_dispose262(&vm);
    pp_dispose262(&project_pp248);
    interrupted263 = 0;
}
