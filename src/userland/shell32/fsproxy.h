#ifndef REDE_FSPROXY54_H
#define REDE_FSPROXY54_H
#include "abi.h"
#include "../../native/native.h"
u32 shell_mount_error115(void);
int shell_diskinfo115(rede_request54 *, int);
int shell_mount54(fat32 *, u32 *);
int shell_mount_drive69(fat32 *, u32 *, char);
int shell_eject69(fat32 *);
int shell_format54(u32, u32 *);
#endif
