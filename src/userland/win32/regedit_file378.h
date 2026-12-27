/* Included by the Registry Editor. File selection and verified publication
 * use the common hosted file dialog. Registry mutation stays in the supervisor. */
#include "file_dialog364.h"
#include "../../native/registry_reg378.h"

static u8 reg_file378[REG378_LIMIT];
static REDE_OPENFILE_RESULTA picked378;
static unsigned pending378, imported378, omitted378;

static void start_file378(registry160_wire *w, unsigned command, unsigned key)
{
    if (pending378 || dialog.type) return;
    if (command==REG378_IMPORT)
    {
        static const REDE_OPENFILEA options={.caption="Import Registry File",.extensions={"REG"}};
        if (file_dialog364(OPEN363_START,&options,sizeof options)<0)
        {
            feedback="Could not open the import dialog.";
            return;
        }
    }
    else
    {
        unsigned branch=command==REG378_EXPORT_BRANCH ? key : 1;
        unsigned size=reg378_export(w,branch,reg_file378,sizeof reg_file378,&omitted378);
        if (!size)
        {
            feedback="Could not encode the selected registry tree.";
            return;
        }
        static rede_savefile362 save;
        save=(rede_savefile362){.options={.caption="Export Registry File",
                           .filename="REGISTRY.REG",.extension="REG"},
                           .data=(uint32_t)(uintptr_t)reg_file378,.size=size};
        if (command==REG378_EXPORT_BRANCH)
            literal(save.options.filename,sizeof save.options.filename,"BRANCH.REG");
        if (file_dialog364(SAVE362_START,&save,sizeof save)<0)
        {
            feedback="Could not open the export dialog.";
            return;
        }
    }
    pending378=command;
    feedback=0;
}

static unsigned read_file378(const REDE_OPENFILE_RESULTA *pick)
{
    unsigned length=pslen209(pick->path,sizeof pick->path);
    if (!length || length==sizeof pick->path) return 0;
    if (pick->drive=='D')
    {
        rede_cd56 r={.version=REDE54_ABI,.op=R56_STAT};
        reg214_copy(r.path,pick->path,length+1);
        if (RedeCdStat(&r) || (r.attr&16) || !r.size || r.size>sizeof reg_file378)
            return 0;
        unsigned size=r.size;
        r.op=R56_READ;
        for (unsigned offset=0; offset<size;)
        {
            unsigned n=min(REDE54_IO,size-offset);
            r.offset=offset; r.length=n;
            r.buffer=(uint32_t)(uintptr_t)(reg_file378+offset);
            if (RedeCdRead(&r) || r.result!=n) return 0;
            offset+=n;
        }
        return size;
    }
    rede_request54 r={.version=REDE54_ABI,.op=R54_FETCH250,.flags=pick->generation,
                      .length=sizeof reg_file378,.buffer=(uint32_t)(uintptr_t)reg_file378};
    unsigned prefix=0;
    if (pick->drive!='C')
    {
        if (pick->drive<'E' || pick->drive>'Z') return 0;
        r.path[0]=pick->drive;
        r.path[1]=':';
        prefix=2;
    }
    if (length>=sizeof r.path-prefix) return 0;
    reg214_copy(r.path+prefix,pick->path,length+1);
    return RedeFsCall(&r) || r.result>sizeof reg_file378 ? 0 : r.result;
}

static void file_event378(void)
{
    if (pending378==REG378_IMPORT)
    {
        int result=file_dialog364(OPEN363_RESULT,&picked378,sizeof picked378);
        if (result==REDE_OPEN_WAITING) return;
        pending378=0;
        if (result!=REDE_OPEN_SELECTED)
        {
            feedback=result==REDE_OPEN_CANCELLED ? "Import cancelled." : "Could not open the import file.";
            return;
        }
        imported378=read_file378(&picked378);
        if (!imported378)
        {
            feedback="Could not read the file. Maximum size is 128 KiB.";
            return;
        }
        const char *leaf=picked378.path;
        for (const char *p=leaf; *p; ++p)
            if (*p=='/' || *p=='\\') leaf=p+1;
        dialog=(reg375_dialog){.type=REG375_SZ,.action=REG378_CONFIRM_IMPORT};
        literal(dialog.name,sizeof dialog.name,leaf);
        return;
    }
    if (pending378)
    {
        int result=file_dialog364(SAVE362_RESULT,0,0);
        if (result==REDE_SAVE_WAITING) return;
        pending378=0;
        feedback=result==REDE_SAVE_WRITTEN ?
            (omitted378 ? "Registry exported. Protected print token omitted." : "Registry exported.") :
            result==REDE_SAVE_CANCELLED ? "Export cancelled." : "Could not save the export file.";
    }
}

static void import_status378(unsigned result)
{
    unsigned status=result&255u, line=result>>8;
    if (status==REG378_OK || status==REG378_ONE_COPY || status==REG378_EMPTY)
    {
        imported378=0;
        dialog.type=0;
        feedback=status==REG378_OK ? "Registry import saved." :
                 status==REG378_EMPTY ? "Import complete. No registry changes." :
                 "Import saved in one hive. Backup copy could not be updated.";
        return;
    }
    const char *error=status==REG378_IO ? "Could not write the registry hive." :
                      status==REG378_CONFLICT ? "Registry keys conflict with the current hive." :
                      status==REG378_FULL ? "Registry has no free key IDs or value entries." :
                      status==REG378_PROTECTED ? "The file changes a protected registry item." :
                      status==REG378_ENCODING ? "File uses an unsupported character or encoding." :
                      "Unsupported or invalid .reg syntax.";
    literal(dialog.message,sizeof dialog.message,error);
    if (line)
    {
        unsigned at=pslen209(dialog.message,sizeof dialog.message);
        literal(dialog.message+at,sizeof dialog.message-at," Line ");
        at+=6;
        char reversed[8]; unsigned n=0;
        do { reversed[n++]=(char)('0'+line%10); line/=10; } while (line && n<sizeof reversed);
        while (n && at+1<sizeof dialog.message) dialog.message[at++]=reversed[--n];
        dialog.message[at]=0;
    }
}

static void confirm_import378(registry160_wire *w, unsigned command, unsigned arg,
                               unsigned ch, unsigned scan)
{
    if (command==REG378_RESULT) import_status378(arg);
    else if (command==REG375_CANCEL || ch==27 || scan==1)
    {
        dialog.type=0;
        imported378=0;
        feedback="Import cancelled.";
    }
    else if (command==REG375_OK || scan==0x1c)
    {
        w->import_address=(uint32_t)(uintptr_t)reg_file378;
        w->import_size=imported378;
    }
}
