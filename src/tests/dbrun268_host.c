/* A fresh DBRUN process sees exactly one renamed bytecode file. Any access
   to the source, dependencies, project catalog or storage API fails the test. */
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include "../userland/dbasec/parser.h"
#include "../userland/dbasec/preproc218.h"
static unsigned pp_drive218 = 'C', pp_media218;
#include "../userland/dbasec/files248.h"
static db_program vm;
static pp218 pp;
static unsigned char image[65536];
static unsigned bytes, opens, reads;
static int form;

#ifdef REDE_DBASEW262
int db_break263(void) { return 0; }
#endif
uint32_t RedeCdStat(rede_cd56 *r) { (void)r; abort(); }
uint32_t RedeCdRead(rede_cd56 *r) { (void)r; abort(); }
uint32_t RedeFsCall(rede_request54 *r)
{
    if (r->op == R54_MOUNT)
        return 0;
    assert(!strcmp(r->path, form ? "FORM1   WFO" : "FOO     PRO"));
    if (r->op == R54_OPEN)
    {
        opens++;
        r->size = bytes;
        return 0;
    }
    assert(r->op == R54_FETCH250 && !r->offset && r->length == bytes);
    reads++;
    memcpy((void *)(uintptr_t)r->buffer, image, bytes);
    r->result = bytes;
    return 0;
}
int main(int argc, char **argv)
{
    assert(argc == 3);
    form = strstr(argv[1], "FORM1.WFO") != NULL;
    FILE *f = fopen(argv[1], "rb");
    assert(f);
    bytes = fread(image, 1, sizeof image, f);
    assert(feof(f) && bytes > 128);
    fclose(f);
    assert(read_command268("C:/foo.prg", 'C', 0));
    assert(!read_command268(form ? "C:/form1.wfo" : "C:/foo.pro", 'C', 0));
    assert(wire267.mode == DB_EXPLICIT267);
    int ok = launch267(&vm, &pp);
    assert(!image267.data);
    if (!strcmp(argv[2], "other"))
        assert(!ok && strstr(decode_error268, DB_TARGET267 == 1 ? "DOS32" : "WIN32"));
    else if (!strcmp(argv[2], "corrupt"))
        assert(!ok && strstr(decode_error268, "Invalid bytecode"));
    else if (form)
    {
        assert(ok && vm.exec.status == DB_WAIT_MODAL);
#ifdef REDE_DBASEW262
        assert(vm.objects[0].w == 354 && vm.objects[0].h == 226);
        assert(vm.objects[1].x == 28 && vm.objects[1].y == 48);
#else
        assert(vm.objects[0].w == 48 && vm.objects[0].h == 10);
        assert(vm.objects[1].x == 4 && vm.objects[1].y == 3);
#endif
        assert(db_click(&vm, 1));
        assert(db_resume_modal(&vm, 0) == DB_DONE);
        assert(vm.output_count == 2 && !strcmp(vm.output[1], "Form closed"));
    }
    else
    {
        assert(ok && vm.output_count == 4);
        assert(!strcmp(vm.output[0], DB_TARGET267 == 1 ? "DOS32 DBRUN" : "GUI DBRUN"));
        assert(!strcmp(vm.output[1], "42") && !strcmp(vm.output[2], "Bytecode"));
        assert(!strcmp(vm.output[3], "1979"));
    }
    assert(opens == 1 && reads == 1);
    return 0;
}
