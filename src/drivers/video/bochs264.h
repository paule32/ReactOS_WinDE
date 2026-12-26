#ifndef BOCHS264_H
#define BOCHS264_H
#include "bochs263.h"
#define BOCHS264_ABI 3u
typedef struct { unsigned size, width, height, bpp, enable, virtual_width, virtual_height, x, y; } bochs264_mode;
typedef struct { unsigned size, dispi, vram_bytes; } bochs264_caps;
typedef struct { unsigned size, abi; int (*probe)(unsigned,unsigned,bochs263_result *); int (*get_mode)(bochs264_mode *); int (*get_caps)(bochs264_caps *); int (*set_mode)(const bochs264_mode *); int (*flip)(const bochs264_mode *,unsigned,unsigned); } bochs264_service;
#endif
