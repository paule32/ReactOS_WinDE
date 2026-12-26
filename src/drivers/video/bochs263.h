#ifndef BOCHS263_H
#define BOCHS263_H
#define BOCHS263_SERVICE 11u
#define BOCHS263_ABI 1u
typedef struct { unsigned size, abi, physical, dispi; } bochs263_result;
typedef struct { unsigned size, abi; int (*probe)(unsigned,unsigned,bochs263_result *); } bochs263_service;
#endif
