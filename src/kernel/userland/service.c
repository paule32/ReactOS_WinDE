#include "service.h"
#include "dos21_288.h"
#include "../../common/dos21_287.h"
#include "../../common/dos21_386.h"
#define ERR 0xffffffffu
static int string(ul_service49 *t, ul32 sp, ul32 va, char *s, ul32 cap)
{
    for (ul32 i = 0; i < cap; i++)
    {
        if (va > 0xffffffffu - i || !ul_copy46(t->platform, sp, va + i, s + i, 1, 0))
            return 0;
        if (!s[i])
            return i != 0;
    }
    return 0;
}
static int linked(ul_service49 *t, ul_process *p)
{
    return t->loader && t->loader->pid == p->pid && t->loader->space == p->space;
}
ul32 ul_dispatch49(ul_service49 *t, ul32 fn, ul32 a, ul32 b, ul32 c, ul32 d, ul32 e)
{
    ul_process *p;
    ul32 n = 0, sp;
    char path[256], name[64];
    ul_event48 ev;
    if (!t || !t->platform || !t->processes || t->exit_requested ||
        !(p = ul_process_find(t->processes, t->pid)) || p->state != UL_RUNNING)
        return ERR;
    sp = p->space;
    switch (fn)
    {
    case UL49_EXIT:
        t->exit_requested = 1;
        t->exit_code = a;
        return 0;
    case UL218_GET_LAST_ERROR:
        return p->last_error;
    case UL218_SET_LAST_ERROR:
        p->last_error = a;
        return 0;
    case UL49_PID:
        return p->pid;
    case CAB120_SYSCALL:
        return linked(t, p) ? ul_loader_pack120(t->loader, a, b, c) : ERR;
    case UL49_READ:
    case UL49_WRITE:
        if (!string(t, sp, a, path, sizeof path) ||
            !ul_file47(t->platform, sp, t->fs, path, b, c, d, fn == UL49_WRITE, &n))
            return ERR;
        return n;
    case UL49_LOAD:
        if (!linked(t, p) || !t->loader->suspended || b || c ||
            !string(t, sp, a, name, sizeof name))
            return ERR;
        return ul_load_auto50(t->loader, name);
    case UL49_FREE:
        if (!linked(t, p) || !t->loader->suspended)
            return ERR;
        return ul_free_auto50(t->loader, a) ? 0 : ERR;
    case UL49_EXPORT:
        if (b && !string(t, sp, b, name, sizeof name))
            return ERR;
        if (linked(t, p))
            return ul_export_auto50(t->loader, a, b ? name : 0, c, &n) ? n : 0;
        if (!t->modules || t->modules->pid != p->pid || t->modules->space != sp)
            return ERR;
        return ul_export47(t->modules, a, b ? name : 0, c, &n) ? n : 0;
    case UL49_GET:
        if (!string(t, sp, a, name, sizeof name))
            return ERR;
        if (linked(t, p))
            return ul_get_auto50(t->loader, name);
        if (!t->modules || t->modules->pid != p->pid || t->modules->space != sp)
            return ERR;
        return ul_get47(t->modules, name);
    case UL49_POST:
        return t->ui && ul_post48(t->ui, t->processes, p->pid, a, b, c, d) ? 0 : ERR;
    case UL49_RECV:
        if (!t->ui || !ul_user_range(t->platform, sp, a, sizeof ev, 1) ||
            !ul_recv48(t->ui, p->pid, &ev))
            return ERR;
        return ul_copy46(t->platform, sp, a, &ev, sizeof ev, 1) ? 0 : ERR;
    case UL49_WINDOW:
        return t->ui
                   ? ul_window_create48(t->ui, t->processes, p->pid, (int)a, (int)b, (int)c, (int)d)
                   : 0;
    case UL49_MOVE:
        return t->ui && ul_window_move48(t->ui, p->pid, a, (int)b, (int)c, (int)d, (int)e) ? 0
                                                                                           : ERR;
    default:
        return t->extension ? t->extension(t->extension_ctx, t->platform, sp, fn, a, b) : ERR;
    }
}
/* Only this vector can enter the DOS ABI. Never interpret INT80 EAX as AH. */
static int dos21_dispatch287(ul_gate49 *g, ul_trap46 *f)
{
    ul_service49 *t=g->service;
    ul_process *p=t->processes?ul_process_find(t->processes,t->pid):0;
    ul32 ax=f->eax&0xffffu;
    f->flags|=1u;
    if(!p||p->state!=UL_RUNNING||!t->platform||t->exit_requested||!t->dos21){f->eax=1;return 0;}
    if(ax==DOS21_ID287){
        f->ebx=t->dos21(t->dos21_ctx,0);f->eax=DOS21_MAGIC287;
    }else if(ax==DOS21_PROBE287){
        char path[256];
        f->eax=0;
        if(!string(t,p->space,f->edx,path,sizeof path))return 0;
        f->eax=t->dos21(t->dos21_ctx,path);
        if(!f->eax)return 0;
    }else if((ax>>8)==0x30){
        f->eax=(f->eax&0xffff0000u)|7u; /* DOS compatibility version 7.0 */
        f->ebx=0;f->ecx=0;
    }else if(g->call_mode && ((ax&0xff00u)==0x4c00u || ax==REDE_DOS21_EXIT32)){
        /* The caller's EXEC receives the zero-extended AL from a DOS exit. */
        g->cpu->result=ax==REDE_DOS21_EXIT32?f->edx:ax&0xffu;
        g->completion=2;
        return 1;
    }else{
        return ul_dos_dispatch288(g,f);
    }
    f->flags&=~1u;return 0;
}
int ul_trap_dispatch49(void *opaque, ul_trap46 *f)
{
    ul_gate49 *g = opaque;
    ul_service49 *t;
    ul_loader50 *l;
    ul32 suspended = 0, resume = 0;
    if (!g || !g->cpu || !(t = g->service) || !f)
        return 1;
    if (f->saved_esp >= DOS288_VECTOR_MARK && f->saved_esp < DOS288_VECTOR_MARK + DOS288_VECTORS)
        return ul_dos_vector288(g,f,f->saved_esp-DOS288_VECTOR_MARK);
    if (f->saved_esp == DOS21_MARK287)
        return dos21_dispatch287(g,f);
    if (f->eax == UL49_RETURN)
    {
        if (!g->call_mode || f->eip != UL_CALL_GATE50 + 9u)
        {
            f->eax = ERR;
            return 0;
        }
        g->cpu->result = f->ebx;
        g->completion = 1;
        return 1;
    }
    l = t->loader;
    if (l && l->pid == t->pid)
    {
        suspended = l->suspended;
        resume = l->resume_eip;
        l->suspended = 1;
        l->resume_eip = f->eip;
    }
    f->eax = ul_dispatch49(t, f->eax, f->ebx, f->ecx, f->edx, f->esi, f->edi);
    if (l && l->pid == t->pid)
    {
        l->suspended = suspended;
        l->resume_eip = resume;
    }
    if (t->exit_requested)
    {
        g->cpu->result = t->exit_code;
        g->completion = 2;
        return 1;
    }
    return 0;
}
