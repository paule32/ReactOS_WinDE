/* Stage 133: shell-side compositor for cooperative Ring-3 GUI applications.
 * Only value-type surfaces are transferred. No child pointers in the shell. */
#include "../../userland/shell32/gui.h"
struct gui_view {u32 id,kind,drive,media,busy,editor_flags,save_pending;int caret;char path[GUI_PATH];u16 cells[GUI_CELLS];};
static struct gui_view gui_views[GUI_LIMIT];
static int gui_order[GUI_LIMIT],gui_count,gui_focus=NONE,gui_capture=NONE;
static u32 gui_menu_target;
static rede_gui gui_request;
static void gui_help(int topic);
static void open_modal(int kind);
static void gui_remove(int slot){
 int i=0;while(i<gui_count&&gui_order[i]!=slot)i++;
 if(i<gui_count){for(;i+1<gui_count;i++)gui_order[i]=gui_order[i+1];gui_count--;}
 gui_views[slot].id=0;gui_views[slot].save_pending=0;if(gui_focus==slot){
#ifdef REDE_EDIT_EXTERNAL
 gui_focus=gui_count?gui_order[gui_count-1]:NONE;
#else
 gui_focus=NONE;
#endif
 }if(gui_capture==slot)gui_capture=NONE;
}
static void gui_raise(int slot){int i=0;while(i<gui_count&&gui_order[i]!=slot)i++;if(i==gui_count)gui_order[gui_count++]=slot;else{for(;i+1<gui_count;i++)gui_order[i]=gui_order[i+1];gui_order[gui_count-1]=slot;}
 gui_focus=slot;s.float_focus123=0;s.focus=F_EDITOR;s.editor_front=0;TGadgetBlur();
}
static int gui_reply(int slot){rede_gui*r=&gui_request;
 int isedit=r->kind==GUI_EDIT||(slot>=0&&gui_views[slot].id&&gui_views[slot].kind==GUI_EDIT);
 if(isedit){r->cliplen=(u32)s.cliplen;for(int i=0;i<s.cliplen;i++)r->clip[i]=s.clip[i];}
 int rc=RedeGuiCall(r);
 if(!rc&&isedit&&r->cliplen<=GUI_CLIP_CAP&&(r->status==GUI_LIVE||r->status==GUI_CLOSED)){s.cliplen=(int)r->cliplen;for(int i=0;i<s.cliplen;i++)s.clip[i]=r->clip[i];}
 if(!rc&&r->op!=GUI_TICK&&r->kind==GUI_CONSOLE&&(r->status==GUI_LIVE||r->status==GUI_CLOSED)){
  r->cwd_c[GUI_PATH-1]=r->cwd_d[GUI_PATH-1]=r->cwd_e[GUI_PATH-1]=0;
  dos_copy(dos.cwd,r->cwd_c);cd_copy56(cd_cwd56,r->cwd_d);dos_copy(dos_usb_cwd69,r->cwd_e);
  cd_active56=r->cwd_drive=='D';dos_usb_active69=r->cwd_drive=='E';dos_usb69.fat=r->cwd_media;
 }
 if(rc||r->status!=GUI_LIVE){if(slot>=0)gui_remove(slot);return 0;}
 if(slot<0)return 0;
 struct gui_view*v=&gui_views[slot];v->id=r->id;v->kind=r->kind;v->busy=r->kind==GUI_CONSOLE&&r->console_busy;v->caret=r->caret;v->editor_flags=r->editor_flags;
 for(unsigned i=0;i<GUI_CELLS;i++)v->cells[i]=r->cells[i];
 if(r->capture)gui_capture=slot;else if(gui_capture==slot)gui_capture=NONE;
 return 1;
}
static int gui_launch(u32 kind,u32 drive,u32 media,const char*path){
 int slot=NONE;
 for(unsigned i=0;i<GUI_LIMIT;i++){struct gui_view*v=&gui_views[i];if(v->id&&v->kind==kind&&kind!=GUI_CONSOLE&&kind!=GUI_EDIT&&(kind!=GUI_TABLE||(v->drive==drive&&v->media==media&&length(v->path)==length(path)&&fmt_equal((const u8*)v->path,path,length(path))))){slot=(int)i;break;}}
 if(slot<0)for(unsigned i=0;i<GUI_LIMIT;i++)if(!gui_views[i].id){slot=(int)i;break;}
 if(slot<0||(unsigned)length(path)>=GUI_PATH)return 0;
 rede_gui*r=&gui_request;*r=(rede_gui){0};r->version=GUI_ABI;r->op=GUI_OPEN;r->kind=kind;r->drive=drive;r->media=media;
 for(int i=0;i<=length(path);i++)r->path[i]=path[i];
 if(kind==GUI_CONSOLE){r->cwd_drive=cd_active56?'D':dos_usb_active69?'E':'C';r->cwd_media=dos_usb69.fat;dos_copy(r->cwd_c,dos.cwd);cd_copy56(r->cwd_d,cd_cwd56);dos_copy(r->cwd_e,dos_usb_cwd69);}
 if(!gui_reply(slot))return 0;
 struct gui_view*v=&gui_views[slot];v->drive=drive;v->media=media;for(int i=0;i<=length(path);i++)v->path[i]=path[i];
 gui_raise(slot);if(r->help)gui_help(r->help);return 1;
}
static int gui_has_table(u32 drive,u32 media,const char*parent){
 int n=length(parent);for(unsigned i=0;i<GUI_LIMIT;i++){struct gui_view*v=&gui_views[i];if(v->id&&(v->kind==GUI_TABLE||v->kind==GUI_EDIT)&&v->path[0]&&v->drive==drive&&v->media==media&&n<=length(v->path)&&fmt_equal((const u8*)parent,v->path,n)&&(!n||!v->path[n]||v->path[n]=='/'))return 1;}return 0;
}
static void gui_begin(int slot,u32 op){gui_request=(rede_gui){0};gui_request.version=GUI_ABI;gui_request.op=op;gui_request.id=gui_views[slot].id;}
static void gui_finish(int slot){if(!gui_reply(slot))return;
 if(gui_request.help)gui_help(gui_request.help);
 if(gui_request.console_edit&&gui_views[slot].kind==GUI_CONSOLE){char path[GUI_PATH];dos_copy(path,gui_request.path);u32 drive=gui_request.drive,media=gui_request.media;if(!gui_launch(GUI_EDIT,drive,media,path))open_modal(M_GUI_ERROR);}
}
static int gui_save142(int slot,u32 op,u32 drive,u32 media,const char*path,int confirmed){
 gui_begin(slot,op);gui_request.drive=drive;gui_request.media=media;gui_request.field=confirmed;if(path)dos_copy(gui_request.path,path);
 if(!gui_reply(slot))return -1;
 int result=gui_request.search_result;gui_views[slot].save_pending=result==3;if(result==1){struct gui_view*v=&gui_views[slot];v->drive=gui_request.drive;v->media=gui_request.media;dos_copy(v->path,gui_request.path);}return result;
}
static int gui_target141(void){if(gui_focus>=0)return gui_focus;if(s.menu>=0&&gui_menu_target)for(unsigned i=0;i<GUI_LIMIT;i++)if(gui_views[i].id==gui_menu_target)return (int)i;return NONE;}
static void gui_next141(int slot){if(!gui_count)return;int i=0;while(i<gui_count&&gui_order[i]!=slot)i++;gui_raise(gui_order[i>0?i-1:gui_count-1]);}
static void gui_edit_action141(int slot,int op){gui_begin(slot,GUI_EDIT_ACTION);gui_request.field=op;gui_finish(slot);}
static void gui_key(u32 scan,u32 ch){int slot=gui_focus;if(slot<0)return;gui_begin(slot,GUI_KEY);gui_request.scan=scan;gui_request.ch=ch;gui_finish(slot);}
static int gui_hit(int slot,int x,int y){u16 c;if(slot<0||x<0||x>=W||y<1||y>=H-1)return 0;c=gui_views[slot].cells[y*W+x];return c&&c!=GUI_SHADOW;}
static int gui_mouse(int x,int y,int pressed,int held,int wheel,int right){
 int slot=gui_capture;
 if(slot<0){if(!pressed&&!wheel&&!right)return 0;for(int i=gui_count-1;i>=0;i--)if(gui_hit(gui_order[i],x,y)){slot=gui_order[i];break;}}
 if(slot<0){if(pressed||right)gui_focus=NONE;return 0;}
 if(pressed||right)gui_raise(slot);
 gui_begin(slot,GUI_MOUSE);gui_request.x=x;gui_request.y=y;gui_request.pressed=pressed;gui_request.held=held;gui_request.wheel=wheel;gui_request.right=right;gui_finish(slot);return 1;
}
static void gui_tick140(void){for(unsigned i=0;i<GUI_LIMIT;i++)if(gui_views[i].id){
 if(gui_views[i].kind==GUI_CONSOLE&&gui_views[i].busy){gui_begin(i,GUI_TICK);gui_finish(i);s.dirty=1;}
 else if(gui_views[i].kind==GUI_EDIT&&gui_views[i].save_pending){int rc=gui_save142(i,GUI_SAVE,0,0,0,0);if(rc!=3){s.dirty=1;if(rc<0||rc==2){gui_views[i].save_pending=0;open_modal(M_SAVE_ERROR142);}}}
}}
static void gui_draw(void){for(int i=0;i<gui_count;i++){struct gui_view*v=&gui_views[gui_order[i]];for(int j=W;j<W*(H-1);j++){u16 c=v->cells[j];if(c==GUI_SHADOW)s.frame[j]=(u16)((s.frame[j]&255)|GUI_SHADOW);else if(c)s.frame[j]=c;}}if(gui_focus>=0)s.caret=gui_views[gui_focus].caret;}
