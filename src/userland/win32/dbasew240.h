/* Compiled into DBASEW.EXE only. Each running document has its own VM. */
#include "../dbasec/parser.h"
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
        if (db_parse(&vm, source, (unsigned)n))
            db_execute(&vm);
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
        digits(line, vm.error ? vm.error_line : vm.runtime_line);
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
