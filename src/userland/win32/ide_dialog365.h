#include "file_dialog364.h"

enum {
    IDE_OPEN365=1, IDE_OPEN_PROJECT365, IDE_SAVE365, IDE_SAVE_PROJECT365,
    IDE_NEW_PROJECT366, IDE_PROJECT_FOLDER366
};
enum { IDE_DRIVE_C365=1u<<('C'-'A'), IDE_DRIVE_D365=1u<<('D'-'A') };
static struct {
    int mode, owner, category, after, dbf_pending;
    REDE_OPENFILE_RESULTA file;
} ide_picker365;
static rede_save_options364 ide_options365;

static int ide_start365(unsigned command,int mode)
{
    if (ide_picker365.mode || save242.phase) return 0;
    if (file_dialog364(command,&ide_options365,sizeof ide_options365)<0) {
        status("Could not open the file dialog.");
        return 0;
    }
    ide_picker365.mode=mode;
    ide_picker365.owner=active;
    ide_picker365.dbf_pending=0;
    pathFocus259=dialog241=opening246=saving246=projectMode247=0;
    return 1;
}

static void ide_open365(int project)
{
    ide_options365=(rede_save_options364){.initial_file={.drive='C'},.drives=IDE_DRIVE_C365};
    if (project) {
        copy(ide_options365.choices.caption,sizeof ide_options365.choices.caption,"Open Project");
        copy(ide_options365.choices.extensions[0],4,"PRJ");
        copy(ide_options365.initial_file.path,sizeof ide_options365.initial_file.path,projectName241);
    } else {
#ifdef REDE_TABLE_EDITOR350
        copy(ide_options365.choices.caption,sizeof ide_options365.choices.caption,"Open DBF Table");
        copy(ide_options365.choices.extensions[0],4,"DBF");
        copy(ide_options365.initial_file.path,sizeof ide_options365.initial_file.path,viewer.path);
#else
        copy(ide_options365.choices.caption,sizeof ide_options365.choices.caption,"Open dBASE File");
        ide_options365.drives|=IDE_DRIVE_D365;
        copy(ide_options365.cd_root,sizeof ide_options365.cd_root,"D:/WIN32/PROJECT");
        for (unsigned i=0;i<REDE_OPEN_FILTER_COUNT;++i)
            copy(ide_options365.choices.extensions[i],4,extension241[i]);
        static const char *const other[]={"REP","BMP","TXT","PRJ","ICO","JPG","GIF","PNG"};
        for (unsigned i=0;i<REDE_EXTRA_FILTERS365;++i)
            copy(ide_options365.extra_extensions[i],4,other[i]);
        /* The shared picker starts in the parent of the supplied filename. */
        join259(ide_options365.initial_file.path,projectBase259,"DBIDE   PRJ");
#endif
    }
    ide_start365(OPEN364_START,project?IDE_OPEN_PROJECT365:IDE_OPEN365);
}

static void ide_begin_save366(int mode,int after)
{
    if (!finish_cell242()) return;
    int new_project=mode==IDE_NEW_PROJECT366;
    int project=mode!=IDE_SAVE365;
    int cat=project?7:document246(active)?edit241.cat:2;
    const char *path=project?projectName241:document246(active)?edit241.path:
        active==DESIGN?opened241[2].path:viewer.path;
    ide_options365=(rede_save_options364){.initial_file={.drive='C'},.drives=IDE_DRIVE_C365,
        .flags=REDE_FILE_NEW_ONLY365|REDE_FILE_OWNER_WRITES365};
    if (project && !new_project) ide_options365.flags|=REDE_FILE_CREATE_DIR366;
    copy(ide_options365.choices.caption,sizeof ide_options365.choices.caption,
         new_project?"New Project":project?"Save Project As":"Save dBASE File As");
    copy(ide_options365.choices.extensions[0],4,extension241[cat]);
    copy(ide_options365.extension,4,extension241[cat]);
    copy(ide_options365.initial_file.path,sizeof ide_options365.initial_file.path,path);
    if (new_project) copy(ide_options365.choices.filename,sizeof ide_options365.choices.filename,"PROJECT1.PRJ");
    else short241(ide_options365.choices.filename,path);
    if (ide_start365(SAVE364_START,mode)) {
        ide_picker365.category=cat;
        ide_picker365.after=after;
    }
}

static void ide_save365(int after)
{
    ide_begin_save366(IDE_SAVE365,after);
}

static void project_dialog247(int mode)
{
    if (!mode) ide_open365(1);
    else ide_begin_save366(mode==1?IDE_NEW_PROJECT366:IDE_SAVE_PROJECT365,ONLY_SAVE259);
}

static void saveNew259(int after)
{
    ide_save365(after);
}

static void beginFolder259(void)
{
    ide_options365=(rede_save_options364){.choices={.caption="Project Folder"},
        .initial_file={.drive='C'},.drives=IDE_DRIVE_C365,.flags=REDE_FILE_FOLDER366};
    copy(ide_options365.initial_file.path,sizeof ide_options365.initial_file.path,projectBase259);
    ide_start365(OPEN364_START,IDE_PROJECT_FOLDER366);
}

static int sample_name365(const char *a,const char *b)
{
    while (*a || *b) {
        unsigned x=(unsigned char)*a++, y=(unsigned char)*b++;
        if (x>='a' && x<='z') x-=32;
        if (y>='a' && y<='z') y-=32;
        if (x!=y) return 0;
    }
    return 1;
}

static void ide_load365(int mode)
{
    const char *path=ide_picker365.file.path;
#ifdef REDE_TABLE_EDITOR350
    if (mode == IDE_OPEN365)
    {
        if (ide_picker365.file.drive == 'C' && cat246(path) == 2)
            open_viewer_path350(path);
        else
            status("Choose a DBF table on C:.");
        return;
    }
#endif
    int cat=-1;
    if (ide_picker365.file.drive=='C') {
        cat=cat246(path);
    } else if (mode==IDE_OPEN365 && ide_picker365.file.drive=='D') {
        for (unsigned i=0;i<7;++i) {
            char sample[64]="D:/WIN32/PROJECT/";
            append(sample,sizeof sample,files[i]);
            if (sample_name365(path,sample)) { path=fatnames[i]; cat=(int)i; break; }
        }
    }
    if (cat<0 || (mode==IDE_OPEN_PROJECT365 && cat!=7)) {
        status("Choose a supported file on C: or a bundled CD example.");
        return;
    }
    if (cat==7) {
        project247(path,0);
        return;
    }
    int idx=position241(cat,path);
    if (idx>=0) {
        selected=cat;
        catalog[cat].index=idx;
        catalog[cat].page=idx/ICON_PAGE;
        icon_selected=1;
    }
    if (cat==2) open_path241(2,path);
    else open_doc246(cat,path,0);
}

static void ide_publish365(void)
{
    static rede_save_payload364 result;
    result=(rede_save_payload364){0};
    int saved=0;
    if (ide_picker365.dbf_pending) {
        saved=finish_save242();
        if (!saved) return; /* Keep pumping one DBF transaction step per idle event. */
        ide_picker365.dbf_pending=0;
        saved=saved>0;
    } else {
        const char *path=ide_picker365.file.path;
        if (file_dialog364(SAVE364_TARGET,&ide_picker365.file,sizeof ide_picker365.file)<0 ||
            ide_picker365.file.drive!='C' || !valid241(ide_picker365.category,path) ||
            active!=ide_picker365.owner) {
            status("Choose an unused 8.3 name on C: with the original extension.");
        } else {
            status("Could not save this file.");
            if (ide_picker365.mode==IDE_SAVE_PROJECT365 || ide_picker365.mode==IDE_NEW_PROJECT366) {
                if (fat_call(R54_OPEN,path,0,0,0)>=0)
                    status("Project already exists. Choose a new name.");
                else saved=project247(path,ide_picker365.mode==IDE_NEW_PROJECT366?1:2);
            } else {
                targetCat246=ide_picker365.category;
                saved=save_to246(path);
                if (saved && save242.phase) {
                    ide_picker365.dbf_pending=1;
                    return;
                }
            }
        }
    }
    if (!saved) copy(result.error,sizeof result.error,message);
    (void)file_dialog364(SAVE365_PUBLISHED,&result,sizeof result);
}

static int ide_event365(const panel159_wire *p)
{
    int mode=ide_picker365.mode;
    if (!mode || p->op<MDI_DOWN || p->op>MDI_WHEEL) return 0;
    if (p->op!=MDI_WHEEL) return 1;
    int folder=mode==IDE_PROJECT_FOLDER366;
    int opening=folder || mode==IDE_OPEN365 || mode==IDE_OPEN_PROJECT365;
    if (p->b==REDE_FILE_PREPARE364 && !opening) {
        ide_publish365();
        return 1;
    }
    if (p->b!=REDE_FILE_DIALOG_EVENT) return 1;
    int rc=opening?file_dialog364(OPEN363_RESULT,&ide_picker365.file,sizeof ide_picker365.file):
                   file_dialog364(SAVE362_RESULT,0,0);
    if (rc==REDE_SAVE_WAITING) return 1;
    ide_picker365.mode=0;
    int after=ide_picker365.after;
    ide_picker365.after=ONLY_SAVE259;
    if (rc==REDE_SAVE_WRITTEN) {
        if (folder) {
            if (ide_picker365.file.drive!='C') status("Choose a project folder on C:.");
            else if (changeBase259(ide_picker365.file.path))
                status(pendingProject261?"Project folder selected. Ctrl+S saves the project.":"Project folder unchanged.");
        } else if (opening) ide_load365(mode);
        else if (after==SAVE_RUN259) run_edit241();
        else if (after==SAVE_CLOSE259) answer246(0);
    } else {
        if (ide_picker365.dbf_pending) {
            if (save242.own) fat_call(R54_DELETE,save242.tmp,0,0,0);
            save242.own=save242.phase=0;
            dbTarget246[0]=0;
            clear_pending271();
            ide_picker365.dbf_pending=0;
        }
        if (!opening && after==SAVE_CLOSE259) quit246=0;
        if (rc!=REDE_SAVE_CANCELLED) status("Could not open the file dialog.");
        else if (folder) status("Project folder unchanged.");
        else if (mode==IDE_NEW_PROJECT366) status("New project cancelled.");
        else status(opening?"Open cancelled.":"Save cancelled.");
    }
    return 1;
}
