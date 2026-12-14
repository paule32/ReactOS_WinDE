/* Compiled into DBASEW.EXE only. Each running document has its own VM. */
#include "../../common/clock152.h"
#include "../dbasec/parser.h"
#include "../dbasec/preproc218.h"
static unsigned pp_drive218 = 'C', pp_media218;
#include "../dbasec/files248.h"
static pp218 project_pp248;
static db_program vm;
static char running241[13];
static unsigned char source[65536];
static void interpret(run240 *r)
{
    unsigned file = r->file;
    if (file > 1)
        return;
    int local;
    if (r->action == RUN_OPEN)
    {
        const char *name = r->path[0] ? r->path : fatnames[file];
        int n = read_named241(file, name, source, sizeof source, &local);
        if (n > 0)
            short241(running241, name);
        if (n < 1)
        {
            r->failed = 1;
            copy(r->title, sizeof r->title, "Source not found, empty or over 64 KiB");
            return;
        }
        char root[256] = "C:/";
        unsigned pos = 3;
        if (local)
            pp_fat_display218(root, &pos, name);
        else
        {
            copy(root, sizeof root, "D:/WIN32/PROJECT/");
            append(root, sizeof root, running241);
        }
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
        if (state != PP218_OK)
        {
            r->failed = 1;
            copy(r->title, sizeof r->title,
                 state == PP218_PAUSED ? "#break requires F2" : pp->error);
            pp218_abort(pp);
            return;
        }
        if (db_parse(&vm, (const unsigned char *)pp->out, pp->used))
        {
            connect_do248(&vm, pp);
            db_execute(&vm);
        }
    }
    else if (r->action == RUN_CLICK && r->target < vm.object_count)
    {
        db_click(&vm, (int)r->target);
    }
    else if (r->action == RUN_RESUME && r->target < vm.object_count)
    {
        if (vm.exec.status == DB_WAIT_MODAL)
            db_resume_modal(&vm, (int)r->target);
        else
            vm.objects[r->target].open = 0;
    }
    *r = (run240){.file = file, .form = -1};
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
        r->width = limit(f->w, 16, 92);
        r->height = limit(f->h, 4, 26);
        for (unsigned i = 0; i < vm.object_count && r->count < 16; i++)
        {
            db_object *o = &vm.objects[i];
            if (!o->active || o->owner != r->form || !db_button_class(&vm, o->class_id))
                continue;
            int k = r->count++;
            r->buttons[k].id = i;
            r->buttons[k].x = limit(o->x, 0, 92) * 7;
            r->buttons[k].y = limit(o->y, 0, 26) * 16;
            r->buttons[k].w = limit(o->w, 5, 92) * 7 + 10;
            r->buttons[k].h = limit(o->h, 1, 26) * 16 + 8;
            copy(r->buttons[k].text, sizeof r->buttons[k].text, o->text);
        }
    }
    else
        copy(r->title, sizeof r->title, running241);
    unsigned start = vm.output_count > 12 ? vm.output_count - 12 : 0;
    for (unsigned i = start; i < vm.output_count; i++)
        copy(r->output[r->lines++], 80, vm.output[i]);
}
