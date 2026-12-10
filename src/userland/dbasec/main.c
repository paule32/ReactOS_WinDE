/* DBASEC.EXE runs in its own Ring-3 GUI process. Source is a snapshot of
 * the active EDIT.EXE document, transferred as bounded value chunks. */
#include "parser.h"
#include "../shell32/gui.h"
#include "../shell32/heap.h"
#include "../tvision/tvision.h"
#include "../tvision/utf8.h"
static db_program program;
static unsigned char *source;
static uint32_t used, capacity, id;
static int started, ran, oom, log_open, scroll_y, scroll_x, front = -1, drag = -2, gx, gy,
                                                            drag_mode, drag_last;
static TWindow log_window, forms[DB_CLASS_LIMIT];
static TWindowZoom log_zoom, form_zoom[DB_CLASS_LIMIT];
/* A candidate is a completed, unmoved title click on this exact window. */
static int click_target = -2, click_x, click_y, press_x, press_y, title_moved;
static uint32_t click_tick, press_tick, click_serial, press_serial;
static void cancel_click(void)
{
    click_target = -2;
}
static unsigned char form_open[DB_CLASS_LIMIT];
static unsigned form_generation[DB_CLASS_LIMIT];
static tv_rect form_requested[DB_CLASS_LIMIT];
static int button_capture = -1, button_pressed;
static unsigned button_generation;
static int modal_form(void)
{
    return program.exec.status == DB_WAIT_MODAL ? program.exec.modal_object : -1;
}
static void sync_forms(void)
{
    for (unsigned i = 0; i < program.object_count; i++)
    {
        db_object *o = &program.objects[i];
        if (o->open)
        {
            tv_rect request = {o->x, o->y, o->w, o->h};
            tv_rect old = form_requested[i];
            if (!form_open[i] || form_generation[i] != o->generation)
            {
                TWindowInit(&forms[i], request.x, request.y, request.w, request.h, 0x1f);
                form_zoom[i] = (TWindowZoom){0};
                form_generation[i] = o->generation;
            }
            else if (request.x != old.x || request.y != old.y || request.w != old.w ||
                     request.h != old.h)
            {
                TWindow updated;
                TWindowInit(&updated, request.x, request.y, request.w, request.h, 0x1f);
                if (form_zoom[i].maximized)
                    form_zoom[i].normal = updated.bounds;
                else
                    forms[i] = updated;
            }
            form_requested[i] = request;
        }
        form_open[i] = (unsigned char)o->open;
    }
    int modal = modal_form();
    if (modal >= 0)
        front = modal;
}
static char *append(char *p, const char *s)
{
    while (*s)
        *p++ = *s++;
    *p = 0;
    return p;
}
static char *decimal(char *p, unsigned v)
{
    char b[10];
    unsigned n = 0;
    do
    {
        b[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        *p++ = b[--n];
    *p = 0;
    return p;
}
static int add(const unsigned char *p, uint32_t n)
{
    if (oom)
        return 0;
    if (n > 0x7fffffffu - used)
    {
        oom = 1;
        return 0;
    }
    uint32_t need = used + n;
    if (need > capacity)
    {
        uint32_t cap = capacity ? capacity : 4096;
        while (cap < need)
        {
            if (cap > 0x3fffffffu)
            {
                cap = need;
                break;
            }
            cap *= 2;
        }
        void *h = GetProcessHeap();
        void *q = source ? HeapReAlloc(h, 0, source, cap) : HeapAlloc(h, 0, cap);
        if (!q)
        {
            oom = 1;
            return 0;
        }
        source = q;
        capacity = cap;
    }
    for (uint32_t i = 0; i < n; i++)
        source[used + i] = p[i];
    used = need;
    return 1;
}
static void free_source(void)
{
    if (source)
        HeapFree(GetProcessHeap(), 0, source);
    source = 0;
    used = capacity = 0;
}
static void run(void)
{
    if (ran)
        return;
    ran = 1;
    if (!oom && db_parse(&program, source, used))
    {
        db_execute(&program);
        sync_forms();
    }
    free_source();
}
static int live(void)
{
    if (log_open)
        return 1;
    for (unsigned i = 0; i < program.object_count; i++)
        if (form_open[i])
            return 1;
    return 0;
}
static int hit(int x, int y)
{
    int modal = modal_form();
    if (modal >= 0)
        return TWindowContains(&forms[modal], x, y) ? modal : -2;
    if (front == -1 && log_open && TWindowContains(&log_window, x, y))
        return -1;
    if (front >= 0 && form_open[front] && TWindowContains(&forms[front], x, y))
        return front;
    if (log_open && TWindowContains(&log_window, x, y))
        return -1;
    for (int i = (int)program.object_count - 1; i >= 0; i--)
        if (form_open[i] && TWindowContains(&forms[i], x, y))
            return i;
    return -2;
}
static TWindow *window(int i)
{
    return i == -1 ? &log_window : &forms[i];
}
static TWindowZoom *zoom(int i)
{
    return i == -1 ? &log_zoom : &form_zoom[i];
}
/* Stable order: log (-1), then open FORM instances in declaration order. */
static int task_switch147(int direction, int enter)
{
    if (modal_form() >= 0)
    {
        front = modal_form();
        return 1;
    }
    int n = (int)program.object_count, at = enter ? (direction > 0 ? -2 : n) : front;
    for (int i = at + direction; i >= -1 && i < n; i += direction)
    {
        if (i == -1 ? log_open : form_open[i])
        {
            front = i;
            drag = -2;
            cancel_click();
            return 1;
        }
    }
    return 0;
}
static void close_window(int i)
{
    int modal = modal_form();
    if (modal >= 0 && i != modal)
        return;
    cancel_click();
    drag = -2;
    button_capture = -1;
    button_pressed = 0;
    front = -1;
    if (i == -1)
        log_open = 0;
    else if (i >= 0)
    {
        form_open[i] = 0;
        program.objects[i].open = 0;
        if (i == modal)
        {
            db_resume_modal(&program, i);
            sync_forms();
            if (modal_form() >= 0)
                return;
        }
    }
    if (!log_open)
        for (int j = (int)program.object_count - 1; j >= 0; j--)
            if (form_open[j])
            {
                front = j;
                break;
            }
}
/* Keep the log's resize handle and both bars inside the 80x23 workspace. */
enum
{
    LOG_GREEN = 0x2f,
    LOG_ERROR = 0x4f,
    LOG_MIN_W = 16,
    LOG_MIN_H = 6
};
enum
{
    DR_MOVE = 0,
    DR_SIZE,
    DR_VBAR,
    DR_HBAR,
    DR_MAX_TITLE
};
/* The desktop PIT is 100 Hz, matching the graphical WM 50-tick interval. */
enum
{
    DOUBLE_CLICK_TICKS = 50
};
static int clamp(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}
static int text_len(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}
static void reset_run(void)
{
    free_source();
    db_cancel(&program);
    program.count = program.object_count = program.output_count = 0;
    program.runtime_error = 0;
    program.runtime_line = 0;
    program.error = 0;
    program.error_line = 0;
    program.line = 1;
    for (unsigned i = 0; i < DB_CLASS_LIMIT; i++)
        form_open[i] = 0;
    ran = oom = scroll_x = scroll_y = 0;
    log_open = 1;
    front = -1;
    drag = -2;
    button_capture = -1;
    button_pressed = 0;
    cancel_click();
}
static int log_rows(void)
{
    return !ran || oom ? 1
           : program.error
               ? 2
               : 1 + (int)program.output_count + (program.runtime_error ? 3 : (int)program.count);
}
/* Logical lines are not wrapped: the horizontal bar exposes the entire line. */
static void log_line(int row, char *b)
{
    *b = 0;
    if (row < 0 || row >= log_rows())
        return;
    if (!ran)
    {
        append(b, "Receiving source...");
        return;
    }
    if (oom)
    {
        append(b, "Error: not enough memory for source.");
        return;
    }
    if (program.error)
    {
        if (row == 0)
        {
            char *p = append(b, "Syntax error at line ");
            p = decimal(p, program.error_line);
            append(p, ":");
        }
        else
            append(b, program.error);
        return;
    }
    if (!row)
    {
        append(b, "Parse successful.");
        return;
    }
    --row;
    if (row < (int)program.output_count)
    {
        append(b, program.output[row]);
        return;
    }
    row -= (int)program.output_count;
    if (program.runtime_error)
    {
        if (!row)
        {
            char *p = append(b, "Runtime error at line ");
            p = decimal(p, program.runtime_line);
            append(p, ":");
        }
        else if (row == 1)
            append(b, program.runtime_error);
        else
        {
            char *p = append(b, "Exception type: ");
            append(p, db_exception_name(&program, program.runtime_type));
        }
        return;
    }
    db_class *c = &program.classes[row];
    char *p = append(b, "Line ");
    p = decimal(p, c->line);
    p = append(p, ": ");
    p = append(p, c->name);
    append(p, c->form ? " - FORM" : " - class");
}
static int log_width(const char *s)
{
    int n = text_len(s), col = 0;
    for (int at = 0; at < n;)
    {
        int next;
        unsigned u = utf59_decode((const unsigned char *)s, n, at, &next);
        col += utf59_width(u, 1);
        at = next;
    }
    return col;
}
static int log_cols(void)
{
    char b[DB_TEXT_CAP];
    int max = 0;
    for (int i = 0; i < log_rows(); i++)
    {
        log_line(i, b);
        int n = log_width(b);
        if (n > max)
            max = n;
    }
    return max;
}
static void log_text(tv_cell *f, int x, int y, const char *s, int attr, int end)
{
    int n = text_len(s), col = 0;
    for (int at = 0; at < n && x < end;)
    {
        int next;
        unsigned char glyph[10];
        unsigned u = utf59_decode((const unsigned char *)s, n, at, &next);
        int count = utf59_cells(u, 1, glyph);
        at = next;
        for (int i = 0; i < count && x < end; i++, col++)
            if (col >= scroll_x)
                TCell(f, x++, y, glyph[i], attr, 1);
    }
}
static int log_page(int vertical)
{
    return vertical ? log_window.bounds.h - 2 : log_window.bounds.w - 3;
}
static int log_total(int vertical)
{
    return vertical ? log_rows() : log_cols();
}
static int *log_offset(int vertical)
{
    return vertical ? &scroll_y : &scroll_x;
}
static int log_limit(int vertical)
{
    int n = log_total(vertical) - log_page(vertical);
    return n > 0 ? n : 0;
}
static void log_scroll(int vertical, int delta)
{
    int *p = log_offset(vertical);
    *p = tv_scroll(*p, log_total(vertical), log_page(vertical), delta);
}
static void log_clamp(void)
{
    log_scroll(0, 0);
    log_scroll(1, 0);
}
static void log_move(int x, int y)
{
    tv_rect b = log_window.bounds;
    TWindowMove(&log_window, clamp(x, 0, 80 - b.w), clamp(y, 1, 24 - b.h));
}
static void log_resize(int x, int y)
{
    tv_rect *b = &log_window.bounds;
    b->w = clamp(x - b->x + 1, LOG_MIN_W, 80 - b->x);
    b->h = clamp(y - b->y + 1, LOG_MIN_H, 24 - b->y);
    log_clamp();
}
static int bar_first(int vertical)
{
    return vertical ? log_window.bounds.y + 1 : log_window.bounds.x + 1;
}
static int bar_length(int vertical)
{
    return vertical ? log_window.bounds.h - 2 : log_window.bounds.w - 2;
}
static int bar_thumb(int vertical)
{
    int limit = log_limit(vertical);
    return bar_first(vertical) + 1 +
           (limit ? *log_offset(vertical) * (bar_length(vertical) - 3) / limit : 0);
}
static void bar_press(int vertical, int pos)
{
    int first = bar_first(vertical), last = first + bar_length(vertical) - 1;
    if (!log_limit(vertical))
        return;
    if (pos == first)
        log_scroll(vertical, -1);
    else if (pos == last)
        log_scroll(vertical, 1);
    else if (pos < bar_thumb(vertical))
        log_scroll(vertical, -log_page(vertical));
    else if (pos > bar_thumb(vertical))
        log_scroll(vertical, log_page(vertical));
    else
    {
        drag = -1;
        drag_mode = vertical ? DR_VBAR : DR_HBAR;
        drag_last = pos;
    }
}
static void bar_drag(int vertical, int pos)
{
    int travel = bar_length(vertical) - 3, limit = log_limit(vertical);
    if (pos == drag_last)
        return;
    if (travel > 0)
    {
        int at = clamp(pos - bar_first(vertical) - 1, 0, travel);
        *log_offset(vertical) = (at * limit + travel / 2) / travel;
    }
    else
        log_scroll(vertical, clamp(pos - drag_last, -80, 80));
    drag_last = pos;
}
/* Owner-relative coordinates are zero based inside the form frame. */
static int button_hit(int owner, int x, int y)
{
    if (owner < 0 || !form_open[owner])
        return -1;
    tv_rect b = forms[owner].bounds;
    if (x <= b.x || x >= b.x + b.w - 1 || y <= b.y || y >= b.y + b.h - 1)
        return -1;
    for (int j = (int)program.object_count - 1; j >= 0; j--)
    {
        db_object *o = &program.objects[j];
        if (!o->active || o->class_id != DB_BASE_BUTTON || o->owner != owner)
            continue;
        int bx = b.x + 1 + o->x, by = b.y + 1 + o->y;
        if (x >= bx && x < bx + o->w && y == by)
            return j;
    }
    return -1;
}
static void activate_button(int j)
{
    if (j < 0)
        return;
    db_click(&program, j);
    sync_forms();
    if (front >= 0 && !form_open[front])
        front = modal_form();
}
static void mouse(const rede_gui *r)
{
    if (button_capture >= 0)
    {
        int j = button_capture;
        db_object *o = &program.objects[j];
        int inside = o->active && o->generation == button_generation &&
                     button_hit(o->owner, r->x, r->y) == j;
        button_pressed = inside && r->held;
        if (!r->held)
        {
            button_capture = -1;
            if (inside)
                activate_button(j);
        }
        return;
    }
    if (drag != -2)
    {
        int title = drag_mode == DR_MOVE || drag_mode == DR_MAX_TITLE;
        if (title && (r->x != press_x || r->y != press_y))
        {
            title_moved = 1;
            cancel_click();
        }
        if (!r->held)
        {
            if (title && !title_moved && (uint32_t)(r->tick - press_tick) <= DOUBLE_CLICK_TICKS)
            {
                click_target = drag;
                click_x = press_x;
                click_y = press_y;
                click_tick = press_tick;
                click_serial = press_serial;
            }
            drag = -2;
            return;
        }
        if (drag_mode == DR_SIZE)
            log_resize(r->x, r->y);
        else if (drag_mode == DR_VBAR || drag_mode == DR_HBAR)
            bar_drag(drag_mode == DR_VBAR, drag_mode == DR_VBAR ? r->y : r->x);
        else if (drag_mode == DR_MOVE)
        {
            if (drag == -1)
                log_move(r->x - gx, r->y - gy);
            else
                TWindowMove(window(drag), r->x - gx, r->y - gy);
        }
        return;
    }
    int i = hit(r->x, r->y);
    if (i == -2)
    {
        if (r->pressed || r->right)
            cancel_click();
        return;
    }
    if (r->right || r->wheel)
        cancel_click();
    if (i == -1 && r->wheel)
    {
        log_scroll(1, -clamp(r->wheel, -127, 127));
    }
    if (!r->pressed)
        return;
    front = i;
    TWindow *w = window(i);
    tv_rect b = w->bounds;
    if (r->y == b.y)
    {
        if (r->x >= b.x + 1 && r->x <= b.x + 3)
        {
            close_window(i);
            return;
        }
        if (click_target == i && r->x == click_x && r->y == click_y &&
            (uint32_t)((uint32_t)r->field - click_serial) == 1u &&
            (uint32_t)(r->tick - click_tick) <= DOUBLE_CLICK_TICKS)
        {
            cancel_click();
            TWindowToggleMaximize(w, zoom(i));
            if (i == -1)
                log_clamp();
            return;
        }
        cancel_click();
        drag = i;
        drag_mode = zoom(i)->maximized ? DR_MAX_TITLE : DR_MOVE;
        gx = r->x - b.x;
        gy = r->y - b.y;
        press_x = r->x;
        press_y = r->y;
        press_tick = r->tick;
        press_serial = (uint32_t)r->field;
        title_moved = 0;
        return;
    }
    cancel_click();
    if (i != -1)
    {
        int j = button_hit(i, r->x, r->y);
        if (j >= 0)
        {
            button_capture = j;
            button_generation = program.objects[j].generation;
            button_pressed = 1;
        }
        return;
    }
    if (r->x == b.x + b.w - 1 && r->y == b.y + b.h - 1)
    {
        if (!log_zoom.maximized)
        {
            drag = -1;
            drag_mode = DR_SIZE;
        }
    }
    else if (r->x == b.x + b.w - 1 && r->y < b.y + b.h - 1)
        bar_press(1, r->y);
    else if (r->y == b.y + b.h - 1 && r->x > b.x)
        bar_press(0, r->x);
}
/* The shell uses GUI_SHADOW for transparent shadow cells; preserve glyphs of
 * FORM windows already drawn into this same DBASEC surface as well. */
static void log_shadow_cell(tv_cell *f, int x, int y)
{
    if (x >= 0 && x < 80 && y >= 1 && y < 24)
    {
        int at = y * 80 + x;
        f[at] = (tv_cell)((f[at] & 255) | GUI_SHADOW);
    }
}
static void draw_log(tv_cell *f)
{
    char line[DB_TEXT_CAP];
    tv_rect b = log_window.bounds;
    int attr = ran && (program.error || program.runtime_error) && !oom ? LOG_ERROR : LOG_GREEN;
    for (int y = b.y + 1; y <= b.y + b.h; y++)
        log_shadow_cell(f, b.x + b.w, y);
    for (int x = b.x + 1; x < b.x + b.w; x++)
        log_shadow_cell(f, x, b.y + b.h);
    TWindowDraw(f, &log_window, "Interpreter log - DBASEC");
    TFill(f, b.x + 1, b.y + 1, b.w - 2, b.h - 2, ' ', attr, 1);
    log_clamp();
    for (int row = 0; row < log_page(1); row++)
    {
        log_line(scroll_y + row, line);
        log_text(f, b.x + 2, b.y + 1 + row, line, attr, b.x + b.w - 1);
    }
    tv_surface surface = {f, 80, 25};
    tv_scrollbar(&surface, b.x + b.w - 1, b.y + 1, bar_length(1), 1, log_total(1), log_page(1),
                 scroll_y, LOG_GREEN);
    tv_scrollbar(&surface, b.x + 1, b.y + b.h - 1, bar_length(0), 0, log_total(0), log_page(0),
                 scroll_x, LOG_GREEN);
    TCell(f, b.x + b.w - 1, b.y + b.h - 1, 217, LOG_GREEN, 1);
}
static tv_cell button_surface[GUI_CELLS];
static void draw_form(tv_cell *f, unsigned i)
{
    TWindow *w = &forms[i];
    tv_rect b = w->bounds;
    TWindowDraw(f, w, program.objects[i].text);
    for (unsigned j = 0; j < program.object_count; j++)
    {
        db_object *o = &program.objects[j];
        if (!o->active || o->class_id != DB_BASE_BUTTON || o->owner != (int)i)
            continue;
        int x = b.x + 1 + o->x, y = b.y + 1 + o->y;
        if (o->x < 0 || o->y < 0 || x >= b.x + b.w - 1 || y >= b.y + b.h - 1)
            continue;
        int width = clamp(o->w, 1, 80);
        for (unsigned k = 0; k < GUI_CELLS; k++)
            button_surface[k] = 0;
        TButtonEx(button_surface, x, y, width, o->text, button_capture == (int)j && button_pressed,
                  0x70, w->attr, 1);
        for (int yy = clamp(y, 1, 24); yy <= y + 1 && yy < b.y + b.h - 1 && yy < 24; yy++)
            for (int xx = clamp(x, 0, 80); xx <= x + width + 1 && xx < b.x + b.w - 1 && xx < 80;
                 xx++)
            {
                int k = yy * 80 + xx;
                if (button_surface[k])
                    f[k] = button_surface[k];
            }
    }
}
static void draw(rede_gui *r)
{
    for (unsigned i = 0; i < GUI_CELLS; i++)
        r->cells[i] = 0;
    for (unsigned i = 0; i < program.object_count; i++)
        if (form_open[i] && (int)i != front)
            draw_form(r->cells, i);
    if (log_open)
        draw_log(r->cells);
    if (front >= 0 && form_open[front])
        draw_form(r->cells, (unsigned)front);
}
int gui_entry(rede_gui *r)
{
    if (!r || r->version != GUI_ABI || r->kind != GUI_DBASEC || !r->id)
        return -1;
    if (r->op == GUI_OPEN)
    {
        if (started)
            return -1;
        started = 1;
        id = r->id;
        log_open = 1;
        int x = r->x, y = r->y, w = r->pressed;
        if (w < 36)
            w = 36;
        if (w > 79)
            w = 79;
        if (x < 0)
            x = 0;
        if (x > 79 - w)
            x = 79 - w;
        if (y < 1)
            y = 1;
        if (y > 17)
            y = 17;
        TWindowInit(&log_window, x, y, w, 6, LOG_GREEN);
        log_move(x, y);
    }
    else if (!started || id != r->id)
        return -1;
    else if (r->op == GUI_SOURCE_APPEND)
    {
        if (modal_form() >= 0)
        {
            r->search_result = -1;
        }
        else
        {
            if (r->cliplen > GUI_CLIP_CAP)
                return -1;
            if (r->pressed)
                reset_run();
            if (ran)
                return -1;
            r->search_result = add(r->clip, r->cliplen) ? 1 : -1;
        }
    }
    else if (r->op == GUI_RUN)
        run();
    else if (r->op == GUI_MOUSE)
        mouse(r);
    else if (r->op == GUI_TASK_SWITCH)
    {
        if ((r->field != 1 && r->field != -1) || (r->pressed != 0 && r->pressed != 1))
            return -1;
        cancel_click();
        r->search_result = task_switch147(r->field, r->pressed);
    }
    else if (r->op == GUI_KEY)
    {
        cancel_click();
        if (r->scan == 0x3e || r->ch == 27)
            close_window(front);
        else if (front == -1 && log_open)
        {
            switch (r->scan)
            {
            case 0x48:
                log_scroll(1, -1);
                break;
            case 0x50:
                log_scroll(1, 1);
                break;
            case 0x4b:
                log_scroll(0, -1);
                break;
            case 0x4d:
                log_scroll(0, 1);
                break;
            case 0x49:
                log_scroll(1, -log_page(1));
                break;
            case 0x51:
                log_scroll(1, log_page(1));
                break;
            }
        }
    }
    else if (r->op == GUI_REFRESH && r->pressed)
    {
        log_open = 1;
        front = modal_form();
        drag = -2;
        cancel_click();
    }
    else if (r->op == GUI_CLOSE)
    {
        db_cancel(&program);
        free_source();
        log_open = 0;
        for (unsigned i = 0; i < program.object_count; i++)
            form_open[i] = 0;
    }
    else if (r->op != GUI_REFRESH && r->op != GUI_KEY)
        return -1;
    r->editor_flags = modal_form() >= 0 ? GUI_EDIT_MODAL : 0;
    r->cliplen = 0;
    r->caret = -1;
    r->help = 0;
    r->capture = drag != -2 || button_capture >= 0;
    r->status = live() ? GUI_LIVE : GUI_CLOSED;
    if (r->status == GUI_LIVE)
        draw(r);
    return 0;
}
