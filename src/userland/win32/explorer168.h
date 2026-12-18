/* Explorer's tree, file list, offsets and divider belong to its PE process.
 * The kernel sees only bounded presentation rows and scalar mouse actions. */
typedef struct
{
    char name[256], path[256];
    unsigned attr, depth, expanded;
} ex_node168;
static ex_node168 *ex_tree168, *ex_files168;
static unsigned ex_dir238; /* right pane directory, separate from tree highlight */
static unsigned ex_error168, ex_widest169[2], ex_width_dirty169 = 3;
static unsigned ex_nt168, ex_nf168, ex_ct168, ex_cf168, ex_sel168, ex_file168, ex_top168[2],
    ex_left168[2], ex_split168, ex_width168 = 440, ex_height168 = 300, ex_last168 = ~0u, ex_tick168;
static unsigned ex_min168(unsigned a, unsigned b)
{
    return a < b ? a : b;
}
static int ex_reserve168(ex_node168 **p, unsigned *cap, unsigned need)
{
    if (need <= *cap)
        return 1;
    unsigned c = *cap ? *cap : 16;
    while (c < need)
    {
        if (c >= 0x100000u)
            return 0;
        c *= 2;
    }
    void *n = *p ? HeapReAlloc(GetProcessHeap(), 0, *p, c * sizeof(ex_node168))
                 : HeapAlloc(GetProcessHeap(), 0, c * sizeof(ex_node168));
    if (!n)
        return 0;
    *p = n;
    *cap = c;
    return 1;
}
static int ex_append168(ex_node168 **p, unsigned *n, unsigned *cap, const char *name,
                        const char *full, unsigned attr, unsigned depth)
{
    if (!ex_reserve168(p, cap, *n + 1))
        return 0;
    ex_node168 *e = &(*p)[(*n)++];
    cp(e->name, 256, name);
    cp(e->path, 256, full);
    e->attr = attr;
    e->depth = depth;
    e->expanded = 0;
    return 1;
}
static int ex_list168(const char *base, unsigned iscd)
{
    ex_nf168 = 0;
    ex_width_dirty169 |= 2;
    if (eq160(base, "@desktop"))
        return ex_append168(&ex_files168, &ex_nf168, &ex_cf168, "My Computer", "@computer", 0x210,
                            0);
    if (eq160(base, "@computer"))
    {
        return ex_append168(&ex_files168, &ex_nf168, &ex_cf168, "(C:) Hard Disk", "", 0x410, 0) &&
               ex_append168(&ex_files168, &ex_nf168, &ex_cf168, "(D:) CD-ROM", "D:/", 0x410, 0);
    }
    unsigned offset = 0, at = 0, batch = 0;
    rede_cd56 c = {0};
    rede_request54 r = {0};
    if (iscd)
    {
        c.version = REDE54_ABI;
        c.op = R56_NEXT;
        cp(c.path, 256, base);
    }
    else
    {
        r.version = REDE54_ABI;
        r.op = R54_MOUNT;
        r.flags = REDE290_MOUNT_REUSE;
        if (RedeFsCall(&r))
            return 0;
    }
    for (;;)
    {
        char label[256], full[256];
        unsigned attr;
        const char *raw;
        static rede_dirent54 e[32];
        if (iscd)
        {
            if (RedeCdNext(&c))
                return 0;
            if (!c.result)
                break;
            raw = c.name;
            cp(label, 256, raw);
            attr = c.attr;
        }
        else
        {
            if (at >= batch)
            {
                zero160(&r, sizeof r);
                r.version = REDE54_ABI;
                r.op = R54_LIST;
                r.offset = offset;
                r.length = 32;
                r.buffer = (uint32_t)(uintptr_t)e;
                cp(r.path, 256, base);
                if (RedeFsCall(&r) || r.result > 32)
                    return 0;
                if (!r.result)
                    break;
                batch = r.result;
                at = 0;
                offset += batch;
            }
            raw = e[at].name;
            shortname160(label, raw);
            attr = e[at++].attr;
        }
        if (eq160(label, ".") || eq160(label, ".."))
            continue;
        if (!cat(full, 256, base, raw))
            continue;
        /* Empty FAT root is encoded without a leading slash. */
        if (!iscd && !base[0])
            cp(full, 256, raw);
        if (!ex_append168(&ex_files168, &ex_nf168, &ex_cf168, label, full, attr, 0))
            return 0;
    }
    return 1;
}
static unsigned ex_cd168(unsigned i)
{
    return ex_tree168[i].path[0] == 'D' && ex_tree168[i].path[1] == ':';
}
static int ex_select168(unsigned i)
{
    if (i >= ex_nt168)
        return 0;
    ex_dir238 = ex_sel168 = i;
    ex_file168 = ~0u;
    ex_top168[1] = ex_left168[1] = 0;
    ex_error168 = !ex_list168(ex_tree168[i].path, ex_cd168(i));
    return !ex_error168;
}
static int ex_expand168(unsigned i)
{
    if (i >= ex_nt168)
        return 0;
    if (ex_tree168[i].expanded)
        return ex_select168(i);
    if (!ex_select168(i))
        return 0;
    unsigned n = 0;
    for (unsigned j = 0; j < ex_nf168; j++)
        if (ex_files168[j].attr & 16)
            n++;
    if (!ex_reserve168(&ex_tree168, &ex_ct168, ex_nt168 + n))
        return 0;
    for (unsigned j = ex_nt168; j > i + 1; j--)
        ex_tree168[j + n - 1] = ex_tree168[j - 1];
    unsigned at = i + 1;
    for (unsigned j = 0; j < ex_nf168; j++)
        if (ex_files168[j].attr & 16)
        {
            ex_tree168[at] = ex_files168[j];
            ex_tree168[at++].depth = ex_tree168[i].depth + 1;
        }
    ex_nt168 += n;
    ex_width_dirty169 |= 1;
    ex_tree168[i].expanded = 1;
    return 1;
}
static void ex_collapse168(unsigned i)
{
    unsigned end = i + 1;
    while (end < ex_nt168 && ex_tree168[end].depth > ex_tree168[i].depth)
        end++;
    for (unsigned j = end; j < ex_nt168; j++)
        ex_tree168[j - (end - i - 1)] = ex_tree168[j];
    ex_nt168 -= end - i - 1;
    ex_width_dirty169 |= 1;
    ex_tree168[i].expanded = 0;
    ex_select168(i);
}
static void ex_open168(panel159_wire *w, unsigned i)
{
    if (i >= ex_nf168)
        return;
    ex_node168 f = ex_files168[i];
    if (f.attr & 16)
    {
        unsigned parent = ex_dir238;
        if (!ex_expand168(parent))
            return;
        for (unsigned j = parent + 1;
             j < ex_nt168 && ex_tree168[j].depth > ex_tree168[parent].depth; j++)
            if (ex_tree168[j].depth == ex_tree168[parent].depth + 1 &&
                eq160(ex_tree168[j].path, f.path))
            {
                ex_select168(j);
                return;
            }
    }
    else
    {
        unsigned n = len(f.name);
        if (n > 4 && eq160(f.name + n - 4, ".EXE"))
        {
            if (ex_cd168(ex_dir238))
            {
                if (len(f.path) < sizeof w->status)
                {
                    cp(w->status, sizeof w->status, f.path);
                    w->mode = 2;
                }
            }
            else if (len(f.path) >= 11 &&
                     fat_command160(w->status, sizeof w->status, ex_tree168[ex_dir238].path,
                                    f.path + len(f.path) - 11))
                w->mode = 2;
        }
    }
}
/* The selected tree directory is independent of the file pane directory. */
static nc_pane296 ex_source298,ex_target298;
static char ex_notice298[96];
static unsigned ex_confirm298;
#ifdef NC_ASYNC300
static unsigned ex_queue300,ex_index300,ex_last_job300;
#endif
static int ex_start298(unsigned mode){
    if(ex_dir238>=ex_nt168||ex_sel168>=ex_nt168||ex_file168>=ex_nf168)return 0;
    ex_node168 *f=&ex_files168[ex_file168],*t=&ex_tree168[ex_sel168];
    if(f->attr&0x600 || f->path[0]=='@'||t->path[0]=='@'||ex_cd168(ex_sel168))return 0;
    ex_source298.drive=ex_cd168(ex_dir238)?'D':'C';ex_target298.drive='C';
    if(!nc_mount297(&ex_target298)||(ex_source298.drive=='C'&&!nc_mount297(&ex_source298)))return 0;
    char leaf[12],dest[256];unsigned size=0;
    const char *name=f->path;for(const char *q=name;*q;q++)if(*q=='/')name=q+1;
    if(!tm_leaf298(&ex_source298,name,leaf)||!tm_join298(dest,t->path,leaf))return 0;
    if(!(f->attr&16)){
        if(ex_source298.drive=='C'){rede_request54 r;if(!nc_req297(&ex_source298,R54_OPEN,f->path,0,0,0,&r))return 0;size=r.size;}
        else{rede_cd56 r={.version=REDE54_ABI,.op=R56_STAT};cp(r.path,256,f->path);if(RedeCdStat(&r))return 0;size=r.size;}
    }
#ifdef NC_ASYNC300
    unsigned id=tc_submit300(mode==6?TM300_MOVE:TM300_COPY,ex_source298.drive,ex_source298.generation,ex_target298.drive,ex_target298.generation,f->path,dest,size,!!(f->attr&16));
    if(id)ex_last_job300=id;
    tc_queued300(ex_notice298,96,id);return id!=0;
#else
    return tm_start298(&nc_job298,&ex_source298,&ex_target298,f->path,dest,size,!!(f->attr&16),mode==6);
#endif
}
static void explorer_entry168(explorer168_wire *e, unsigned op, unsigned a, unsigned b)
{
    panel159_wire *w = &e->panel;
    unsigned old_top[2] = {ex_top168[0], ex_top168[1]},
             old_left[2] = {ex_left168[0], ex_left168[1]};
    unsigned partial238 = 0; /* 1=tree only, 2=file pane only */
    if (op == 0)
    {
        ex_notice298[0]=0;ex_confirm298=0;nc_job298.active=0;
#ifdef NC_ASYNC300
        ex_queue300=ex_index300=ex_last_job300=0;
#endif
        ex_dir238 = ex_sel168 = 0;
        ex_width_dirty169 = 3;
        ex_nt168 = ex_nf168 = 0;
        ex_split168 = 176;
        ex_top168[0] = ex_top168[1] = ex_left168[0] = ex_left168[1] = 0;
        ex_last168 = ~0u;
        ex_error168 = 0;
        ex_append168(&ex_tree168, &ex_nt168, &ex_ct168, "Desktop", "@desktop", 0x210, 0);
        if (ex_nt168 && ex_expand168(0) && ex_nt168 > 1 && ex_expand168(1) && ex_nt168 > 2)
            ex_expand168(2);
    }
    if (op == 1 && a && b)
    {
        ex_width168 = a;
        ex_height168 = b;
    }
    unsigned rows = ex_height168 > 119 ? (ex_height168 - 119) / 18 : 1;
    if (!rows)
        rows = 1;
    if (rows > EXP168_ROWS)
        rows = EXP168_ROWS;
    unsigned upper = ex_width168 > 100 ? ex_width168 - 100 : 80;
    if (ex_split168 > upper)
        ex_split168 = upper;
    if (ex_split168 < 80)
        ex_split168 = 80;
#ifdef NC_ASYNC300
    if(op==5&&ex_last_job300){rede_transfer300 t;
        if(!tc_get300(&t,ex_last_job300,TM300_QUERY))ex_last_job300=0;
        else if(!tc_live300(t.state)){ex_last_job300=0;tc_summary300(ex_notice298,96,&t);ex_select168(ex_dir238);}}
    if(op==3&&b==0x43&&!ex_confirm298){ex_queue300^=1;op=5;}
    if(ex_queue300&&op==3){
        if(a==27)ex_queue300=0;
        else if(b==0x48&&ex_index300)ex_index300--;
        else if(b==0x50&&ex_index300+1<TM300_SLOTS)ex_index300++;
        else {unsigned cmd=nc_upper296((char)a)=='P'?TM300_PAUSE:nc_upper296((char)a)=='R'?TM300_RESUME:nc_upper296((char)a)=='C'?TM300_CANCEL:0;
            rede_transfer300 t;if(cmd&&tc_list300(&t,ex_index300)&&t.id)(void)tc_get300(&t,t.id,cmd);}
        op=5;
    }
#endif
    if(nc_job298.active){
        if(op==3&&a==27)tm_cancel298(&nc_job298);
        if(op==5)tm_step298(&nc_job298);
        if(!nc_job298.active){cp(ex_notice298,96,tm_result298(nc_job298.result));ex_select168(ex_dir238);}
        op=5;
    }else if(ex_confirm298&&op==3){
        unsigned mode=ex_confirm298;ex_confirm298=0;ex_notice298[0]=0;
        if(a==13){if(!ex_start298(mode))cp(ex_notice298,96,"Transfer cannot start (target, collision or I/O)");}
        op=5;
    }else if(op==3&&(b==0x3f||b==0x40)){
        ex_confirm298=b==0x3f?5:6;
        cp(ex_notice298,96,ex_confirm298==5?"Copy to selected tree folder? Enter / Esc":"Move to selected tree folder? Enter / Esc");op=5;
    }else if(op==2||op==3){ex_notice298[0]=0;ex_confirm298=0;}
    if (op == 2)
    {
        if (a >= 200 && a < 200 + EXP168_ROWS)
        {
            unsigned i = ex_top168[0] + a - 200;
            if (i < ex_nt168)
            {
                int dbl = ex_last168 == i && b - ex_tick168 <= 50;
                ex_last168 = i;
                ex_tick168 = b;
                if (dbl)
                {
                    ex_last168 = ~0u;
                    if (ex_tree168[i].expanded)
                        ex_collapse168(i);
                    else
                        ex_expand168(i);
                    w->available = 2; /* directory opened: both panes/status change */
                }
                else
                {
                    w->available = ex_sel168 != i;
                    ex_sel168 = i;
                    partial238 = 1;
                }
            }
        }
        else if (a >= 240 && a < 240 + EXP168_ROWS)
        {
            unsigned i = ex_top168[1] + a - 240;
            if (i < ex_nf168)
            {
                unsigned target = 0x80000000u | i;
                int dbl = ex_last168 == target && b - ex_tick168 <= 50;
                ex_last168 = target;
                ex_tick168 = b;
                ex_file168 = i;
                if (dbl)
                    ex_open168(w, i);
            }
        }
        else if (a == 300)
        {
            ex_split168 = b < 80 ? 80 : b > upper ? upper : b;
        }
        else if (a >= 301 && a <= 304)
        {
            ex_last168 = ~0u;
            partial238 = 1u << ((a - 301) & 1u);
            if (a <= 302)
                ex_top168[a - 301] = b;
            else
                ex_left168[a - 303] = b;
        }
        else if (a == 305 || a == 306)
        {
            ex_last168 = ~0u;
            unsigned p = a - 305;
            partial238 = 1u << p;
            int delta = (int)b;
            int64_t n = (int64_t)ex_top168[p] + delta;
            ex_top168[p] = n > 0 ? (unsigned)n : 0;
        }
        else if (a == 309 && ex_nt168)
        {
            ex_select168(ex_dir238);
        }
    }
    if (op == 3 && a == 13 && ex_file168 < ex_nf168)
        ex_open168(w, ex_file168);
    e->split = ex_split168;
    e->rows = rows;
    e->total[0] = ex_nt168;
    e->total[1] = ex_nf168;
    e->selected[0] = ex_sel168;
    e->selected[1] = ex_file168;
    for (unsigned p = 0; p < 2; p++)
    {
        if (partial238 && !(partial238 & (1u << p))) continue;
        ex_node168 *list = p ? ex_files168 : ex_tree168;
        unsigned n = e->total[p], max = n > rows ? n - rows : 0;
        if (ex_top168[p] > max)
            ex_top168[p] = max;
        e->top[p] = ex_top168[p];
        if (ex_width_dirty169 & (1u << p))
        {
            unsigned widest = 0;
            for (unsigned i = 0; i < n; i++)
            {
                unsigned z =
                    ex_min168(len(list[i].name), 95) + ex_min168(list[i].depth, 128) * 2 + 4;
                if (z > widest)
                    widest = z;
            }
            ex_widest169[p] = widest;
            ex_width_dirty169 &= ~(1u << p);
        }
        unsigned widest = ex_widest169[p];
        unsigned pane =
            p ? (ex_width168 > ex_split168 ? ex_width168 - ex_split168 : 0) : ex_split168;
        unsigned vis = pane > 32 ? (pane - 32) / 8 : 1;
        max = widest > vis ? widest - vis : 0;
        e->max_left[p] = max;
        if (ex_left168[p] > max)
            ex_left168[p] = max;
        e->left[p] = ex_left168[p];
        for (unsigned j = 0; j < EXP168_ROWS; j++)
        {
            exp168_row *r = &e->pane[p][j];
            zero160(r, sizeof *r);
            unsigned i = ex_top168[p] + j;
            if (i >= n || j >= rows)
                continue;
            cp(r->label, sizeof r->label, list[i].name);
            r->attr = list[i].attr | (list[i].expanded ? 0x100u : 0);
            r->depth = list[i].depth;
        }
    }
    if (op == 2 && a >= 301 && a <= 306)
    {
        unsigned p = (a - 301) & 1;
        w->available = (old_top[p] != ex_top168[p] || old_left[p] != ex_left168[p]);
    }
    if (w->mode != 2)
    {
#ifdef NC_ASYNC300
        if(ex_queue300){rede_transfer300 t;w->available=1;
            if(tc_list300(&t,ex_index300)&&t.id)tc_summary300(w->status,96,&t);else cp(w->status,96,"Empty slot");
            add(w->status,96," | Up/Dn P/R/C Esc");}
        else if(ex_last_job300){w->available=1;rede_transfer300 t;if(tc_get300(&t,ex_last_job300,TM300_QUERY))tc_summary300(w->status,96,&t);else cp(w->status,96,ex_notice298);}
        else
#endif
        if(nc_job298.active){w->available=1;cp(w->status,96,"Transfer: ");char n[16];dec(n,tm_kib298(&nc_job298.progress));add(w->status,96,n);add(w->status,96," KiB | ");dec(n,tm_rate298(&nc_job298.progress));add(w->status,96,n);add(w->status,96," KiB/s | Esc Cancel");}
        else if(ex_notice298[0])cp(w->status,96,ex_notice298);
        else if (ex_error168)
            cp(w->status, 96, "Directory unavailable");
        else
        {
            dec(w->status, ex_nf168);
            add(w->status, 96, " object(s) | F5 Copy / F6 Move / F9 Queue");
        }
    }
}
