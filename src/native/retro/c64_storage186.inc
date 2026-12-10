/* C64 uses the same mounted, validated FAT32 carrier as the native desktop. */
static int c64_fat_io186(int mode,const char *path,u8 *bytes,u32 capacity,u32 *size)
{
    if(!mounted) return 11;
    fatfile file; u32 got=0;
    if(!mode)
    {
        if(fat_open(&volume,path,&file)) return 10;
        if(file.size>capacity) return 13;
        if(fat_read(&file,bytes,file.size,&got)||got!=file.size) return 14;
        *size=got; return 0;
    }
    if(!volume.write || *size>capacity) return 14;
    (void)fat_mkdir(&volume,"C64        ");
    int exists=!fat_open(&volume,path,&file);
    if(exists && mode==1) return 12;
    if(!exists && fat_create(&volume,path,&file)) return 14;
    if(fat_write_extend(&file,bytes,*size,&got)||got!=*size||fat_truncate(&file,*size))
    {
        if(!exists) (void)fat_delete(&volume,path);
        return 14;
    }
    return 0;
}
