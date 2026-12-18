#define SECTORS 786432u
#define main old176_main
#include "amiga176_fat_host.c"
#undef main
int main(void){
 ul_backend backend;assert(ul_platform_backend(&p,&backend)&&backend.create(backend.ctx,&space));
 assert(backend.map(backend.ctx,space,REQ,0,8192,0xc0000000u));assert(!format_volume(0,rd,wr,SECTORS));
 service.probe=probe;service.read=rd;service.write=wr;
 unsigned char boot[512];memcpy(boot,disk[0],512);
 /* Mount via a real tool; all subsequent writes are normal FAT32 files. */
 expect("FORMAT.EXE","DF0.ADF|",APP70_DONE,"image created");
 fatfile f;assert(!fat_create(&service.fs,"SENTINELBIN",&f));u32 got;unsigned char bytes[1500];memset(bytes,0x5a,sizeof bytes);assert(!fat_write_extend(&f,bytes,sizeof bytes,&got)&&got==sizeof bytes);
 expect("FORMAT.EXE","HD0.HDF|256 FFS",APP70_DONE,"FFS image created");
 assert(!fat_open(&service.fs,"AMIGA      /ADF        /HD0     HDF",&f)&&f.size==ADF_MAX_BYTES297);
 expect("MOUNT.EXE","HD0.HDF|:MOUNT",APP70_DONE,"mounted");
 expect("MKDIR.EXE","HD0.HDF|Tools",APP70_DONE,"Directory created");
 expect("FILEOP.EXE","HD0.HDF|ITools/Payload\037C:\\SENTINEL.BIN",APP70_DONE,"Imported");
 expect("FILEOP.EXE","HD0.HDF|ETools/Payload\037C:\\OUT.BIN",APP70_DONE,"Exported");
 assert(!memcmp(boot,disk[0],512));assert(!fat_open(&service.fs,"OUT     BIN",&f));unsigned char out[1500];assert(!fat_read(&f,out,sizeof out,&got)&&got==sizeof out&&!memcmp(bytes,out,sizeof out));
 puts("HDF298 actual FAT32 carrier FORMAT 256 FFS, mount, mkdir, import/export, boot-sector preservation OK");return 0;
}
