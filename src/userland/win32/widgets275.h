/* Shared drawing for the design surface and DBIDE/DBRUN. Caller clips to r.
   List items are separated by | and the grid uses | for its column headings. */
static void indicator275(int x, int y, int radio, int value)
{
    if (radio)
    {
        for (int j = -6; j <= 6; j++)
        {
            int u = j < 0 ? -j : j;
            int edge = u == 6 ? 2 : u == 5 ? 4 : u >= 3 ? 5 : 6;
            fill(x+6-edge, y+j+6, edge*2+1, 1, SHADOW);
            if (u < 6)
                fill(x+7-edge, y+j+6, edge*2-1, 1, WHITE);
            if (value && u < 3)
                fill(x+(u==2 ? 5 : 4), y+j+6, u==2 ? 3 : 5, 1, NAVY);
        }
    }
    else
    {
        box(x,y,13,13,WHITE,2);
        if (value)
        {
            for (int i=0; i<3; i++) fill(x+3+i,y+5+i,1,3,NAVY);
            for (int i=0; i<5; i++) fill(x+5+i,y+7-i,1,3,NAVY);
        }
    }
}
static void widget_face275(Rect r, int kind, const char *text, int state, int down275,
                           int runtime, int id)
{
    if (kind == CHECK275 || kind == RADIO275)
    {
        fill(r.x,r.y,r.w,r.h,FACE);
        indicator275(r.x+2,r.y+(r.h-13)/2,kind==RADIO275,state ^ down275);
        label(r.x+20,r.y+(r.h-16)/2,r.w-22,text,INK);
    }
    else if (kind == LIST275 || kind == GRID275)
    {
        box(r.x,r.y,r.w,r.h,WHITE,2);
        int n = 1;
        for (const char *p=text; *p; p++)
            if (*p=='|') n++;
        int columns = min(12,max(3,n));
        if (kind == GRID275)
        {
            for (int i=0; i<columns; ++i)
            {
                int x = r.x+2+(r.w-4)*i/columns;
                fill(x,r.y+2,1,r.h-4,SHADOW);
                box(x,r.y+2,max(1,(r.w-4)*(i+1)/columns-(r.w-4)*i/columns),20,FACE,1);
            }
            for (int y=r.y+40; y<r.y+r.h-2; y+=18)
                if (y >= clip.y && y < clip.y+clip.h)
                    fill(r.x+2,y,r.w-4,1,FACE);
        }
        for (int i=0; i<n; i++)
        {
            char item[64];
            int len=0;
            while (*text && *text!='|')
            {
                if (len<63) item[len++]=*text;
                text++;
            }
            item[len]=0;
            if (*text) ++text;
            if (kind == GRID275)
            {
                if (i>=columns) break;
                label(r.x+5+(r.w-4)*i/columns,r.y+4,(r.w-4)/columns-6,item,INK);
            }
            else
            {
                int y=r.y+2+i*18;
                if (y >= r.y+r.h-2) break;
                if (state==i) fill(r.x+2,y,r.w-4,18,NAVY);
                label(r.x+5,y+1,r.w-10,item,i==state ? WHITE : INK);
                if (runtime) control_hit(r.x+2,y,r.w-4,18,BUTTON,id | ((i+1)<<16),1);
            }
        }
        if (kind == LIST275) return;
    }
    else if (nonvisual292(kind))
    {
        box(r.x,r.y,r.w,r.h,PAPER,1);
        folder(r.x+4,r.y+max(2,(r.h-13)/2));
        label(r.x+25,r.y+(r.h-16)/2,r.w-28,text,NAVY);
    }
    else if (kind>=RECTANGLE292)
    {
        int x=r.x,y=r.y,w=r.w,h=r.h;
        if(kind==LINE292) fill(x,y+h/2,w,1,INK);
        else if(kind==TEXTLABEL292 || kind==TEXT292) label(x+2,y+(h-16)/2,w-4,text,INK);
        else if(kind==RECTANGLE292 || kind==SHAPE292 || kind==CONTAINER292 || kind==PAINTBOX292 || kind==IMAGE292) {
            box(x,y,w,h,kind==CONTAINER292?FACE:WHITE,2);
            label(x+4,y+3,w-8,text,SHADOW);
        }
        else if(kind==PROGRESS292 || kind==SLIDER292 || kind==HSCROLLBAR292 || kind==VSCROLLBAR292) {
            box(x,y,w,h,FACE,2);
            if(kind==VSCROLLBAR292) box(x+2,y+h/4,w-4,max(4,h/3),FACE,1);
            else fill(x+3,y+3,max(1,(w-6)/3),max(1,h-6),kind==PROGRESS292?BLUE:SHADOW);
        }
        else {
            box(x,y,w,h,WHITE,2);
            label(x+4,y+3,w-8,text,INK);
            if(kind==COMBOBOX292 || kind==DATETIMEPICKER292 || kind==SPINBOX292) {
                box(x+w-18,y+2,16,h-4,FACE,1);
                label(x+w-15,y+(h-16)/2,12,"v",INK);
            }
            if(kind==NOTEBOOK292 || kind==TABBOX292) {
                box(x+2,y+2,w/2,18,FACE,1); label(x+5,y+3,w/2-5,text,INK);
            }
            if(kind==BROWSE292 || kind==LISTVIEW292 || kind==TREEVIEW292 || kind==REPORTVIEWER292)
                for(int yy=y+22;yy<y+h-2;yy+=18) fill(x+3,yy,w-6,1,SHADOW);
        }
    }
    else
    {
        tv_button242 b;
        TButtonCreate242(&b,r.x,r.y,r.w,r.h,length(text),down275);
        box(r.x,r.y,r.w,r.h,FACE,b.bevel);
        label(b.labelX,b.labelY,r.w-5,text,INK);
    }
    if (runtime) control_hit(r.x,r.y,r.w,r.h,BUTTON,id,1);
}
