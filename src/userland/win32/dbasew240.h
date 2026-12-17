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
    copy(r->title, sizeof r->title, why);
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
        for (unsigned i = 0; i < vm.object_count && r->count < 16; i++)
        {
            db_object *o = &vm.objects[i];
            if (!o->active || o->owner != r->form || !db_button_class(&vm, o->class_id))
                continue;
            int k = r->count++;
            r->buttons[k].id = i;
            r->buttons[k].kind = kind275(o->class_id);
            r->buttons[k].state = o->state275;
            r->buttons[k].x = o->x;
            r->buttons[k].y = o->y;
            r->buttons[k].w = o->w;
            r->buttons[k].h = o->h;
            copy(r->buttons[k].text, sizeof r->buttons[k].text, o->text);
        }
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
    if(action==RUN_OPEN) log_total285=0;
    if (entered) execute_request263(r);
    if(entered && (!r->failed || vm.output_count)) log_total285=vm.output_count;
    r->position.log_total=log_total285;
    /* Finish a cancelled read even if no instruction was reached. */
    if (!interrupted263 && r->failed) db_break263();
    if (!interrupted263) return;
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
