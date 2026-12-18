#define main old176_main
#include "amiga176_fat_host.c"
#undef main
int main(void){
 ul_backend backend;assert(ul_platform_backend(&p,&backend)&&backend.create(backend.ctx,&space));
 assert(backend.map(backend.ctx,space,REQ,0,8192,0xc0000000u));assert(!format_volume(0,rd,wr,SECTORS));
 service.probe=probe;service.read=rd;service.write=wr;
 unsigned char boot[512];memcpy(boot,disk[0],512);
 expect("FORMAT.EXE","DF0.ADF|",APP70_DONE,"image created");
 fatfile f;assert(fat_open(&service.fs,"DF0     ADF",&f));assert(!fat_open(&service.fs,"AMIGA      /ADF        /DF0     ADF",&f)&&f.size==ADF_BYTES);
 assert(!fat_create(&service.fs,"SENTINELBIN",&f));u32 got;unsigned char bytes[1500];for(unsigned i=0;i<sizeof bytes;i++)bytes[i]=i%251;
 assert(!fat_write_extend(&f,bytes,sizeof bytes,&got)&&got==sizeof bytes);
 expect("FORMAT.EXE","HD0.HDF|4 FFS",APP70_DONE,"FFS image created");
 assert(!fat_open(&service.fs,"AMIGA      /ADF        /HD0     HDF",&f)&&f.size==4*1024*1024);
 expect("MKDIR.EXE","HD0.HDF|Tools",APP70_DONE,"Directory created");
 expect("FILEOP.EXE","HD0.HDF|ITools/Payload\037C:\\SENTINEL.BIN",APP70_DONE,"Imported");
 expect("FILEOP.EXE","HD0.HDF|ETools/Payload\037C:\\OUT.BIN",APP70_DONE,"Exported");
 assert(!fat_open(&service.fs,"OUT     BIN",&f)&&f.size==sizeof bytes);unsigned char out[1500];assert(!fat_read(&f,out,sizeof out,&got)&&got==sizeof out&&!memcmp(out,bytes,sizeof out));
 /* Real mapped carrier copy/step/abort, not just memory-image callbacks. */
 rede_app70 q={.version=REDE_APP70_ABI,.op=APP70_START};strcpy(q.program,"FILEOP.EXE");strcpy(q.input,"HD0.HDF|CTools\037DF0.ADF\037");
 assert(!app_entry(&q)&&q.status==APP70_RUNNING&&q.output[0]=='T');q.op=APP70_STOP;q.length=0;assert(!app_entry(&q)&&q.status==APP70_FAILED);
 expect("FILEOP.EXE","HD0.HDF|CTools\037DF0.ADF\037",APP70_DONE,"Copied");
 expect("FILEOP.EXE","DF0.ADF|ETools/Payload\037C:\\OUT2.BIN",APP70_DONE,"Exported");
 assert(!fat_open(&service.fs,"OUT2    BIN",&f)&&f.size==sizeof bytes&&!fat_read(&f,out,sizeof out,&got)&&got==sizeof out&&!memcmp(out,bytes,sizeof out));
 unsigned w=writes179;expect("FORMAT.EXE","HD0.HDF|4 FFS",APP70_FAILED,"already exists");assert(writes179==w);
 expect("FORMAT.EXE","../BAD.ADF|",APP70_FAILED,"filename");
 expect("FORMAT.EXE","DF0.ADF|ERASE",APP70_DONE,"image created");
 assert(!memcmp(boot,disk[0],512));assert(!fat_open(&service.fs,"SENTINELBIN",&f));assert(!fat_read(&f,out,sizeof out,&got)&&got==sizeof out&&!memcmp(out,bytes,sizeof out));
 assert(!fat_open(&service.fs,"AMIGA      /ADF        /HD0     HDF",&f)&&f.size==4*1024*1024);
 puts("AMIGA297 FAT carrier sentinel, mapped ADF/HDF format, explicit erase and import/export OK");return 0;
}
