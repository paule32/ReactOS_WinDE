#ifndef REDE_PAGEFILE_H
#define REDE_PAGEFILE_H
#include "../platform.h"
#define PAGEFILE144_SLOTS 4096u /* 16 MiB, plus one 4 KiB header page */
#define PAGEFILE144_NAME "PAGEFILESYS"
typedef struct
{
    fat32 *fs;
    ul_platform43 *platform;
    ul32 *clusters, count, slots;
} ul_pagefile144;
int ul_pagefile_open144(ul_pagefile144 *, fat32 *, ul_platform43 *, ul32);
void ul_pagefile_close144(ul_pagefile144 *);
int ul_pagefile_read144(void *, ul32, void *);
int ul_pagefile_write144(void *, ul32, const void *);
#endif
