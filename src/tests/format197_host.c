#include <assert.h>
#include <string.h>
#include "../userland/netapps/format197.c"
static unsigned calls[32], fail_op;
uint32_t RedeFsCall(rede_request54 *q)
{
    assert(q->version == REDE54_ABI && !q->path[0]);
    calls[q->op]++;
    q->capacity = 1048576;
    q->result = q->op == R54_MOUNT && fail_op == q->op ? D115_MIRROR : 0;
    return q->op == fail_op ? REDE54_ERR : 0;
}
static rede_app70 r;
static void req(unsigned op, const char *input, unsigned expected)
{
    memset(&r, 0, sizeof r);
    r.version = REDE_APP70_ABI;
    r.op = op;
    strcpy(r.input, input);
    assert(!app_entry(&r) && r.status == expected);
}
int main(void)
{
    req(APP70_START, "D:", APP70_FAILED);
    req(APP70_START, "C: /Y", APP70_FAILED);
    assert(!calls[R54_FORMAT_PREPARE]);
    req(APP70_START, "C:", APP70_PROMPT);
    assert(calls[R54_FORMAT_PREPARE] == 1 && !calls[R54_FORMAT_COMMIT]);
    req(APP70_STEP, "", APP70_PROMPT);
    req(APP70_INPUT, "NO", APP70_DONE);
    assert(calls[R54_FORMAT_CANCEL] == 1 && !calls[R54_FORMAT_COMMIT]);
    req(APP70_START, "C:", APP70_PROMPT);
    req(APP70_STOP, "", APP70_DONE);
    assert(calls[R54_FORMAT_CANCEL] == 2 && !calls[R54_FORMAT_COMMIT]);
    req(APP70_START, "C:", APP70_PROMPT);
    req(APP70_INPUT, "JA", APP70_DONE);
    assert(calls[R54_FORMAT_COMMIT] == 1 && calls[R54_MOUNT] == 1);
    fail_op = R54_FORMAT_PREPARE;
    req(APP70_START, "C:", APP70_FAILED);
    fail_op = R54_FORMAT_COMMIT;
    req(APP70_START, "C:", APP70_PROMPT);
    req(APP70_INPUT, "YES", APP70_FAILED);
    assert(calls[R54_MOUNT] == 1);
    fail_op = R54_MOUNT;
    req(APP70_START, "C:", APP70_PROMPT);
    req(APP70_INPUT, "YES", APP70_FAILED);
    assert(strstr((const char *)r.output, "FAT mirror mismatch"));
    return 0;
}
