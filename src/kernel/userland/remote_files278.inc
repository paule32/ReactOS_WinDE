/* Prefix valid packed names in supervisor memory. Neither a second rename
 * operand nor the empty directory name may escape the user's own root. */
static int home278(char *dst,const char *path,unsigned user)
{
    if(user<1||user>16||!validpath(path,1))return 0;
    unsigned n=0;
    while(path[n])++n;
    if(n>=244)return 0;
    for(unsigned i=0;i<11;i++)dst[i]="RDP00      "[i];
    dst[3]=(char)('0'+user/10);dst[4]=(char)('0'+user%10);
    if(n)dst[11]='/';
    for(unsigned i=0;i<=n;i++)dst[(n?12:11)+i]=path[i];
    return 1;
}
ul32 remote_files278(ul_shell54 *s,ul_platform43 *p,ul32 space,ul32 a,unsigned user)
{
    rede_request54 r;
    if(!user||user>16||!ul_user_range(p,space,a,sizeof r,1)||
       !ul_copy46(p,space,a,&r,sizeof r,0)||r.version!=REDE54_ABI)return REDE54_ERR;
    char path[256];
    for(unsigned i=0;i<256;i++)path[i]=r.path[i];
    if(!home278(r.path,path,user))return REDE54_ERR;
    r.result=r.size=r.attr=0;
    int rc=-1;
    if(r.op==R54_MOUNT){
        if(path[0])return REDE54_ERR;
        if(!s->mounted&&mount(s,&r))return REDE54_ERR;
        if(s->format_pending)return REDE54_ERR;
        rc=fat_dos_directory(&s->fs,r.path);
        if(rc&&s->fs.write)rc=fat_mkdir(&s->fs,r.path);
    }else if(!s->mounted||s->format_pending)return REDE54_ERR;
    else if(r.op==R54_RENAME117||r.op==R54_REPLACE117){
        char other[256],to[256];
        if(!path[0]||r.length<12||r.length>244||!ul_copy46(p,space,r.buffer,other,r.length,0)||
           !other[0]||other[r.length-1]||!home278(to,other,user))return REDE54_ERR;
        if(ul_transfer_protect300(s,'C',r.path,space)||ul_transfer_protect300(s,'C',to,space))return REDE54_ERR;
        rc=fat_rename117(&s->fs,r.path,to,r.op==R54_REPLACE117);
    }else{
        if(!path[0]&&r.op!=R54_DIR&&r.op!=R54_LIST&&r.op!=R54_LIST130&&r.op!=R54_FREE)
            return REDE54_ERR;
        if((r.op<R54_OPEN||r.op>R54_ATTR)&&r.op!=R54_LIST130&&r.op!=R54_FETCH250&&
           r.op!=R54_STORE250&&r.op!=R54_DATE193)return REDE54_ERR;
        rc=fileop(s,p,space,&r,0);
    }
    for(unsigned i=0;i<256;i++)r.path[i]=path[i];
    r.capacity=s->capacity;r.spc=s->fs.spc;r.writable=s->fs.write!=0;
    return ul_copy46(p,space,a,&r,sizeof r,1)&&!rc?0:REDE54_ERR;
}
