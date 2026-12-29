#include "file_dialog364.h"

enum { PICTURE_OPEN364=1, PICTURE_SAVE364 };
static unsigned picture_dialog364;
static REDE_OPENFILE_RESULTA picture_target364;
static int picture_bytes364,picture_scaled364;

static void begin250(int loading)
{
    static rede_save_options364 options;
    options=(rede_save_options364){.choices={.caption="Save Picture As",
        .extensions={"BMP","ICO","PNG","JPG"}},.extra_extensions={"GIF"},.extension="BMP"};
    options.initial_file.drive=disk250;
    options.initial_file.generation=ticket250;
    copy(options.initial_file.path,sizeof options.initial_file.path,path);
    if (loading && cdPath364[0]) {
        options.initial_file.drive='D';
        copy(options.initial_file.path,sizeof options.initial_file.path,cdPath364);
    }
    unsigned command=SAVE364_START;
    if (loading) {
        copy(options.choices.caption,sizeof options.choices.caption,"Open Picture");
        command=OPEN364_START;
    } else if (*path) {
        short241(options.choices.filename,path);
    } else {
        copy(options.choices.filename,sizeof options.choices.filename,"PICTURE.BMP");
    }
    hold=0;
    if (file_dialog364(command,&options,sizeof options)<0) {
        after=0;
        status("Could not open the file dialog.");
        return;
    }
    picture_dialog364=loading?PICTURE_OPEN364:PICTURE_SAVE364;
    dialog=0;
}

static void prepare_picture364(void)
{
    static rede_save_payload364 payload;
    payload=(rede_save_payload364){0};
    picture_bytes364=0;
    const char *error=0;
    if (file_dialog364(SAVE364_TARGET,&picture_target364,sizeof picture_target364)<0 ||
        !valid241(5,picture_target364.path)) {
        error="Choose BMP, ICO, PNG, JPG or GIF in a shorter path.";
    } else if (picture_target364.drive==disk250 && picture_target364.generation==ticket250 &&
               equal(picture_target364.path,path)) {
        if (protectOriginal) error="Use a new name to preserve the original GIF or ICO.";
        else if (original>=0) {
            int size=fetch250(disk250,ticket250,path,encoded);
            if (size!=original || !sameBytes250(raw,encoded,original))
                error="Original changed. Save under a new name.";
        }
    }
    if (!error) {
        picture_bytes364=encode_picture364(leaf241(picture_target364.path)+8,&picture_scaled364);
        if (!picture_bytes364) error=message;
    }
    if (error) copy(payload.error,sizeof payload.error,error);
    else {
        payload.data=(uint32_t)(uintptr_t)encoded;
        payload.size=(unsigned)picture_bytes364;
    }
    (void)file_dialog364(SAVE364_SUPPLY,&payload,sizeof payload);
}

static int picture_dialog_event364(panel159_wire *p)
{
    if (!picture_dialog364) return 0;
    if (p->op!=MDI_WHEEL) return 1;
    if (p->b==REDE_FILE_PREPARE364 && picture_dialog364==PICTURE_SAVE364) {
        prepare_picture364();
        return 1;
    }
    if (p->b!=REDE_FILE_DIALOG_EVENT) return 1;
    if (picture_dialog364==PICTURE_OPEN364) {
        int result=file_dialog364(OPEN363_RESULT,&picture_target364,sizeof picture_target364);
        if (result==REDE_OPEN_WAITING) return 1;
        picture_dialog364=0;
        if (result==REDE_OPEN_SELECTED) {
            if (picture_target364.drive!='D' && !valid241(5,picture_target364.path))
                status("Choose a supported picture in a shorter path.");
            else if (load251(picture_target364.path,picture_target364.drive,
                             picture_target364.generation,0)) p->mode=4;
        } else status(result==REDE_OPEN_CANCELLED?"Open cancelled.":"Could not open the file dialog.");
        return 1;
    }
    int result=file_dialog364(SAVE362_RESULT,0,0);
    if (result==REDE_SAVE_WAITING) return 1;
    picture_dialog364=0;
    int next=after;
    after=0;
    if (result==REDE_SAVE_WRITTEN) {
        saved_picture364(picture_target364.path,picture_target364.drive,
                         picture_target364.generation,picture_bytes364,picture_scaled364);
        if (next) file247(next);
        if (!p->mode) p->mode=4;
    } else status(result==REDE_SAVE_CANCELLED?"Save cancelled.":"Could not open the file dialog.");
    return 1;
}

static void paint_prompt385(int kind)
{
    static rede_app_dialog379 prompt;
    prompt=(rede_app_dialog379){.buttons=kind==1?3u:kind==4?2u:1u,
        .input=kind==4,.title="Paint"};
    if (kind==1) {
        copy(prompt.label,sizeof prompt.label,"Save changes to the picture?");
        copy(prompt.caption[0],sizeof prompt.caption[0],"Save");
        copy(prompt.caption[1],sizeof prompt.caption[1],"Discard");
    } else if (kind==4) {
        copy(prompt.title,sizeof prompt.title,"Image attributes");
        copy(prompt.label,sizeof prompt.label,"Width x height in pixels (max. 800 x 600)");
        copy(prompt.initial,sizeof prompt.initial,name);
        copy(prompt.caption[0],sizeof prompt.caption[0],"OK");
        copy(prompt.caption[1],sizeof prompt.caption[1],"Cancel");
    } else {
        copy(prompt.title,sizeof prompt.title,"About Paint");
        copy(prompt.label,sizeof prompt.label,"Paint for ReactOS DE");
        copy(prompt.detail,sizeof prompt.detail,"BMP, ICO, PNG, JPG and GIF");
        copy(prompt.caption[0],sizeof prompt.caption[0],"OK");
    }
    copy(prompt.caption[2],sizeof prompt.caption[2],"Cancel");
    if (file_dialog364(APP379_START,&prompt,sizeof prompt)<0) {
        dialog=after=0;
        status("Could not open the Paint dialog.");
    } else {
        dialog=kind;
        hold=0;
    }
}

static int paint_prompt_reply385(panel159_wire *p)
{
    if (!dialog) return 0;
    if (p->op!=MDI_WHEEL || p->b!=REDE_FILE_DIALOG_EVENT) return 1;
    static rede_dialog_answer379 answer;
    int result=file_dialog364(APP379_RESULT,&answer,sizeof answer);
    if (result==REDE_SAVE_WAITING) return 1;
    int kind=dialog;
    dialog=0;
    if (result!=REDE_SAVE_WRITTEN) { after=0; return 1; }
    if (kind==1 && answer.choice==1) file247(3);
    else if (kind==1 && answer.choice==2) {
        int next=after,was_dirty=dirty;
        after=dirty=0;
        file247(next);
        if (next==2) dirty=was_dirty;
    } else if (kind==1) after=0;
    else if (kind==4 && answer.choice==1) {
        if (length(answer.text)>=sizeof name) {
            status("Use WIDTHxHEIGHT up to 800x600.");
            paint_prompt385(4);
            return 1;
        }
        copy(name,sizeof name,answer.text);
        dialog=4;
        accept247();
        if (dialog) paint_prompt385(4);
    }
    return 1;
}
