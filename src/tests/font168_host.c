#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define APP160_ROLE 8
#include "../userland/win32/apps160.c"
void *GetProcessHeap(void)
{
    return 0;
}
void *HeapAlloc(void *h, uint32_t f, uint32_t n)
{
    (void)h;
    (void)f;
    return malloc(n);
}
int HeapFree(void *h, uint32_t f, void *p)
{
    (void)h;
    (void)f;
    free(p);
    return 1;
}
uint32_t RedeFsCall(rede_request54 *r)
{
    (void)r;
    return REDE54_ERR;
}
uint32_t RedeCdNext(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
uint32_t RedeCdRead(rede_cd56 *r)
{
    (void)r;
    return REDE54_ERR;
}
int main(int argc, char **argv)
{
    assert(argc == 2);
    FILE *f = fopen(argv[1], "rb");
    assert(f);
    assert(!fseek(f, 0, SEEK_END));
    font_size = (unsigned)ftell(f);
    rewind(f);
    font_data = malloc(font_size);
    assert(font_data && fread(font_data, 1, font_size, f) == font_size);
    fclose(f);
    assert(!ttf_open(&face, 0, memread, font_size));
    font_samples168();
    unsigned width[3] = {0}, ink[3] = {0};
    for (unsigned p = 0; p < 3; p++)
        for (unsigned y = 0; y < FONT168_H; y++)
            for (unsigned x = 0; x < FONT168_W; x++)
                if (samples168[p][y][x / 8] & (1u << (x & 7)))
                {
                    ink[p]++;
                    if (width[p] < x)
                        width[p] = x;
                }
    assert(width[0] > 100 && width[1] > width[0] && width[2] > width[1]);
    assert(ink[2] > ink[1] && ink[1] > ink[0]);
    printf("sample widths: %u %u %u\n", width[0], width[1], width[2]);
    free(font_data);
    return 0;
}
