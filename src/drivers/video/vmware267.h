#ifndef VMWARE267_H
#define VMWARE267_H
#define VMWARE267_SERVICE 12u
#define VMWARE267_ABI 5u
typedef struct {
 unsigned size, id, io, framebuffer, fifo, width, height, bpp, pitch, vram, fb_bytes, fifo_bytes, caps, enable, fb_offset;
} vmware267_info;
typedef struct {
 unsigned size, abi;
 int (*probe)(unsigned ids,unsigned bar0,vmware267_info *);
 int (*update)(volatile unsigned *,unsigned,const vmware267_info *,unsigned,unsigned,unsigned,unsigned);
 int (*fill)(volatile unsigned *,unsigned,const vmware267_info *,unsigned,unsigned,unsigned,unsigned,unsigned);
 int (*copy)(volatile unsigned *,unsigned,const vmware267_info *,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned);
 int (*initialize_fifo)(volatile unsigned *,unsigned,const vmware267_info *);
 int (*sync)(const vmware267_info *,unsigned);
 int (*disable_fifo)(const vmware267_info *,unsigned);
 int (*define_cursor)(volatile unsigned *,unsigned,const vmware267_info *,unsigned,unsigned,unsigned,unsigned,const unsigned *,unsigned);
 int (*cursor_position)(const vmware267_info *,unsigned,unsigned,unsigned);
} vmware267_service;
#endif
