#include "codec247.h"
#include <assert.h>
#include <stdio.h>

static unsigned pixels[PIC_MAX247];
static byte247 data[FILE_MAX247];
int main(int argc, char **argv)
{
    const char *types[] = {"BMP", "ICO", "PNG", "GIF", "JPG"};
    for (int k = 0; k < 5; k++)
    {
        int w = k == 1 ? 32 : 800, h = k == 1 ? 32 : 600, x, y;
        for (int i = 0; i < w * h; i++)
            pixels[i] = i % 1103 ? 0xff1133aa : 0xffee9933;
        int n = encode247(types[k], data, pixels, w, h);
        assert(n > 0 && n <= FILE_MAX247);
        unsigned *p = decode247(data, n, &x, &y);
        assert(p && x == w && y == h);
        if (k != 4)
            assert(!memcmp(p, pixels, w * h * 4));
        FREE247(p);
        if (argc > 1)
        {
            char file[24];
            snprintf(file, sizeof file, "out.%s", types[k]);
            FILE *f = fopen(file, "wb");
            assert(f && fwrite(data, 1, n, f) == (unsigned)n);
            fclose(f);
        }
    }
    for (int width = 1; width <= 5; width++)
    {
        int stride = (width * 3 + 3) & ~3;
        memset(data, 0xa5, 256);
        assert(encode247("BMP", data, pixels, width, 3) == 54 + 3 * stride);
        for (int y = 0; y < 3; y++)
            for (int i = width * 3; i < stride; i++)
                assert(data[54 + y * stride + i] == 0);
        assert(data[54 + 3 * stride] == 0xa5);
    }
    for (int i = 1; i < argc; i++)
    {
        FILE *f = fopen(argv[i], "rb");
        assert(f);
        int n = fread(data, 1, sizeof data, f);
        fclose(f);
        int x, y;
        unsigned *p = decode247(data, n, &x, &y);
        assert(p && x == 32 && y == 32);
        FREE247(p);
    }
    for (int i = 0; i < 800 * 600; i++)
        pixels[i] = (unsigned)i * 2654435761u;
    int w, h, n = encode247("PNG", data, pixels, 800, 600);
    unsigned *img = decode247(data, n, &w, &h);
    assert(img && w == 800 && h == 600 && !memcmp(img, pixels, 800 * 600 * 4));
    FREE247(img);
    assert(!encode247("ICO", data, pixels, 257, 128));
    assert(!encode247("PNG", data, pixels, 801, 600));
    assert(!decode247(data, 3, 0, 0));
    puts("BMP ICO PNG GIF JPG round trips OK");
}
