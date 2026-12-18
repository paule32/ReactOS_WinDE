#define main stage176_main
#include "amiga176_fat_host.c"
#undef main
int main(void)
{
    ul_backend backend;
    assert(ul_platform_backend(&p, &backend) && backend.create(backend.ctx, &space));
    assert(backend.map(backend.ctx, space, REQ, 0, 8192, 0xc0000000u));
    assert(!format_volume(0, rd, wr, SECTORS));
    service.probe = probe;
    service.read = rd;
    service.write = wr;
    writes179 = reads179 = 0;
    rede_app70 q = {0};
    q.version = REDE_APP70_ABI;
    q.op = APP70_START;
    strcpy(q.program, "FORMAT.EXE");
    strcpy(q.input, "TEST.ADF|");
    int last = -1, frames = 0;
    for (unsigned i = 0;; i++)
    {
        assert(i < 16);
        q.length = 0;
        assert(!app_entry(&q));
        q.output[q.length] = 0;
        if (q.status == APP70_DONE)
            break;
        assert(q.status == APP70_RUNNING && q.output[0] == 'P');
        int v = atoi((char *)q.output + 1);
        assert(v > last && v <= 100);
        last = v;
        frames++;
        q.op = APP70_STEP;
    }
    assert(last == 100 && frames == 9);
    printf("Stage179 FORMAT: %u sector writes, %u sector reads, %d progress frames\n", writes179,
           reads179, frames);
    assert(writes179 < 2100);
    fatfile f;
    assert(!fat_open(&service.fs, name, &f) && f.size == ADF_BYTES);
    adf174 d = {&service.fs, image_read, image_write,0};
    unsigned free, total;
    assert(adf_space(&d, &free, &total) && free == 1756 && total == 1756);
    unsigned char sector[512];
    assert(image_read(&service.fs, 600, sector));
    for (unsigned i = 0; i < 512; i++)
        assert(!sector[i]);
    unsigned writes = writes179;
    expect("FORMAT.EXE", "test.adf|", APP70_FAILED, "already exists");
    assert(writes == writes179);
    expect("MKDIR.EXE", "test.adf|FOO", APP70_DONE, "Directory created");
    assert(adf_space(&d, &free, &total) && free == 1755 && total == 1756);
    expect("MKDIR.EXE", "test.adf|FOO/ABCDEFGHIJKLMNOPQRSTUVWXYZ1234", APP70_DONE,
           "Directory created");
    assert(adf_space(&d, &free, &total) && free == 1754 && total == 1756);
    expect("MKDIR.EXE", "test.adf|FOO", APP70_FAILED, "MKDIR failed");
    assert(adf_space(&d, &free, &total) && free == 1754 && total == 1756);
    backend.destroy(backend.ctx, space);
    return 0;
}
