/* Standard 35-track 1541 image. All I/O uses bounded buffers and the same
 * FAT32 volume selected at C64 boot. No full-size image is allocated in RAM. */
enum { D64_SECTORS=683, D64_BYTES=D64_SECTORS*256, D64_TRACKS=35,
       D64_PAYLOAD=254, D64_DIR_TRACK=18, D64_BAM_END=4*(D64_TRACKS+1) };

static unsigned d64_count(unsigned track)
{
    return track<18?21:track<25?19:track<31?18:17;
}

static int d64_sector(unsigned track,unsigned sector)
{
    if (!track || track>D64_TRACKS || sector>=d64_count(track)) return -1;
    unsigned block=sector;
    for (unsigned t=1;t<track;++t) block+=d64_count(t);
    return (int)block;
}

/* The native D64 backend runs one request at a time. Clear the detail at
 * the public entry so successful or unrelated operations cannot inherit it. */
static c64_dos_status d64_detail;
static int d64_fault(int error,unsigned code,unsigned track,unsigned sector)
{
    d64_detail=(c64_dos_status){(u8)code,(u8)track,(u8)sector};
    return error;
}

static int d64_bad_link(unsigned track,unsigned sector)
{
    unsigned code=d64_sector(track,sector)<0?C64_DOS_BLOCK:C64_DOS_DIRECTORY;
    return d64_fault(13,code,track,sector);
}

static int d64_read_sector(fatfile *file,unsigned track,unsigned sector,u8 *data)
{
    int block=d64_sector(track,sector);
    u32 done;
    if (block<0) return d64_bad_link(track,sector);
    if (fat_seek(file,(u32)block*256) || fat_read(file,data,256,&done) || done!=256)
        return d64_fault(C64_D64_READ_IMAGE,C64_DOS_READ,track,sector);
    return 0;
}

static int d64_write_sector(fatfile *file,unsigned track,unsigned sector,const u8 *data)
{
    int block=d64_sector(track,sector);
    u32 done;
    if (block<0) return d64_bad_link(track,sector);
    if (fat_seek(file,(u32)block*256) || fat_write(file,data,256,&done) || done!=256)
        return d64_fault(C64_D64_WRITE_IMAGE,C64_DOS_WRITE,track,sector);
    return 0;
}

static int d64_free(const u8 *bam,unsigned track,unsigned sector)
{
    return bam[4*track+1+sector/8]&(1u<<(sector%8));
}

static void d64_reserve(u8 *bam,unsigned track,unsigned sector)
{
    if (!d64_free(bam,track,sector)) return;
    --bam[4*track];
    bam[4*track+1+sector/8]&=(u8)~(1u<<(sector%8));
}

static void d64_bam_all_free(u8 *bam)
{
    for (unsigned t=1;t<=D64_TRACKS;++t) {
        unsigned count=d64_count(t);
        bam[4*t]=(u8)count;
        for (unsigned s=0;s<count;++s) bam[4*t+1+s/8]|=(u8)(1u<<(s%8));
    }
}

static int d64_bam(fatfile *file,u8 *bam)
{
    int error=d64_read_sector(file,D64_DIR_TRACK,0,bam);
    if (error) return error;
    return bam[0]==D64_DIR_TRACK && bam[1] && bam[1]<d64_count(D64_DIR_TRACK) &&
           bam[2]==0x41?0:d64_fault(13,C64_DOS_DIRECTORY,D64_DIR_TRACK,0);
}

static int d64_writable_bam(const u8 *bam,unsigned directory)
{
    if (d64_free(bam,D64_DIR_TRACK,0)) return 0;
    for (unsigned t=1;t<=D64_TRACKS;++t) {
        unsigned free=0;
        for (unsigned s=0;s<d64_count(t);++s) if (d64_free(bam,t,s)) {
            if (t==D64_DIR_TRACK && (directory&(1u<<s))) return 0;
            ++free;
        }
        if (free!=bam[4*t]) return 0;
    }
    return 1;
}

static int d64_name_matches(const u8 *entry,const u8 *name)
{
    if (name[0]=='*' && !name[1]) return (entry[2]&0x8fu)==0x82;
    unsigned i=0;
    while (i<16 && name[i] && name[i]==entry[5+i]) ++i;
    return !name[i] && (i==16 || entry[5+i]==0xa0);
}

typedef struct {
    unsigned free_sector, free_entry, last, seen, match_sector, match_entry;
    u8 match[32];
} d64_directory;

static int d64_scan(fatfile *file,const u8 *bam,const u8 *name,d64_directory *found,
                    c64_d64_listing *listing)
{
    u8 block[256];
    unsigned track=bam[0], sector=bam[1];
    while (track) {
        if (track!=D64_DIR_TRACK || !sector || sector>=d64_count(track) ||
            (found->seen&(1u<<sector))) return d64_bad_link(track,sector);
        int error=d64_read_sector(file,track,sector,block);
        if (error) return error;
        found->seen|=1u<<sector;
        found->last=sector;
        for (unsigned i=0;i<8;++i) {
            const u8 *entry=block+i*32;
            if (!entry[2]) {
                if (!found->free_sector) { found->free_sector=sector; found->free_entry=i; }
            } else {
                if (name && !found->match[2] && d64_name_matches(entry,name)) {
                    found->match_sector=sector;
                    found->match_entry=i;
                    for (unsigned j=0;j<32;++j) found->match[j]=entry[j];
                }
                if (listing) {
                    if (listing->count>=C64_D64_DIR_MAX) return 13;
                    c64_d64_entry *item=&listing->entries[listing->count++];
                    item->type=entry[2];
                    item->blocks=(u16)(entry[30]|(unsigned)entry[31]<<8);
                    for (unsigned j=0;j<16;++j) item->name[j]=entry[5+j];
                }
            }
        }
        track=block[0]; sector=block[1];
    }
    return 0;
}

static int d64_listing(fatfile *file,const u8 *bam,d64_directory *directory,c64_d64_listing *listing)
{
    listing->count=listing->free_blocks=0;
    for (unsigned j=0;j<16;++j) listing->label[j]=bam[0x90+j];
    for (unsigned j=0;j<2;++j) {
        listing->id[j]=bam[0xa2+j];
        listing->dos_type[j]=bam[0xa5+j];
    }
    for (unsigned t=1;t<=D64_TRACKS;++t) {
        if (t==D64_DIR_TRACK) continue;
        for (unsigned s=0;s<d64_count(t);++s)
            if (d64_free(bam,t,s)) ++listing->free_blocks;
    }
    return d64_scan(file,bam,0,directory,listing);
}

static int d64_load_prg(fatfile *file,const d64_directory *dir,u8 *buffer,u32 capacity,u32 *size)
{
    if (!dir->match[2]) return 10;
    if ((dir->match[2]&0x8fu)!=0x82) return d64_fault(13,C64_DOS_TYPE,0,0);
    if (!dir->match[3]) return d64_fault(13,C64_DOS_DIRECTORY,D64_DIR_TRACK,dir->match_sector);
    u8 block[256], seen[(D64_SECTORS+7)/8]={0};
    unsigned track=dir->match[3], sector=dir->match[4];
    u32 offset=0;
    do {
        int index=d64_sector(track,sector);
        if (index<0 || track==D64_DIR_TRACK || (seen[index/8]&(1u<<(index%8))))
            return d64_bad_link(track,sector);
        seen[index/8]|=(u8)(1u<<(index%8));
        int error=d64_read_sector(file,track,sector,block);
        if (error) return error;
        if (!block[0] && !block[1]) return d64_bad_link(track,sector);
        track=block[0]; sector=block[1];
        unsigned used=track?D64_PAYLOAD:sector-1;
        if (used>capacity-offset) return 13;
        for (unsigned j=0;j<used;++j) buffer[offset++]=block[j+2];
    } while (track);
    *size=offset;
    return 0;
}

/* The seed callback walks the FAT chain once. A blank image contains the
 * BAM and one empty directory sector, each at its 1541 position. */
typedef struct { fatfile *source; const u8 *bam; u32 pos; int error; } d64_seed;

static int d64_seed_fault(d64_seed *seed,u32 offset,int error,unsigned code)
{
    unsigned track=0, sector=0;
    if (offset<D64_BYTES) {
        sector=offset/256;
        for (track=1;sector>=d64_count(track);++track) sector-=d64_count(track);
    }
    seed->error=d64_fault(error,code,track,sector);
    return -1;
}

static int d64_seed_image(void *ctx,u32 lba,u32 sectors)
{
    d64_seed *seed=ctx;
    sector_io write=volume.write;
#ifdef REDE_RETRO30
    if (write==ata_pio_write) write=ata_stage250;
#endif
    while (sectors--) {
        u8 data[512]={0};
        u32 offset=seed->pos;
        if (offset<D64_BYTES) {
            u32 take=D64_BYTES-offset,done;
            if (take>512) take=512;
            if (seed->source) {
                if (fat_read(seed->source,data,take,&done) || done!=take)
                    return d64_seed_fault(seed,offset,C64_D64_READ_IMAGE,C64_DOS_READ);
            } else {
                unsigned bam=(unsigned)d64_sector(D64_DIR_TRACK,0);
                for (unsigned half=0;half<2;++half) {
                    unsigned sector=offset/256+half;
                    if (sector==bam)
                        for (unsigned i=0;i<256;++i) data[half*256+i]=seed->bam[i];
                    if (sector==bam+1) data[half*256+1]=255;
                }
            }
            seed->pos+=take;
        }
        if (write(volume.ctx,lba++,data))
            return d64_seed_fault(seed,offset,C64_D64_WRITE_IMAGE,C64_DOS_WRITE);
    }
#ifdef REDE_RETRO30
    /* A detached extent is durable before the allocator writes either FAT. */
    if (write==ata_stage250 && ata_pio_flush(volume.ctx))
        return d64_seed_fault(seed,D64_BYTES,C64_D64_IMAGE_FLUSH,C64_DOS_WRITE);
#endif
    return 0;
}

static int d64_seed_result(const d64_seed *seed,int status)
{
    switch (status) {
    case FAT_SEEDED_FULL: return C64_D64_FAT_FULL;
    case FAT_SEEDED_FAT_READ: return C64_D64_FAT_READ;
    case FAT_SEEDED_FAT_MIRROR: return C64_D64_FAT_MIRROR;
    case FAT_SEEDED_FAT_WRITE: return C64_D64_FAT_WRITE;
    default: return seed->error?seed->error:status<0?C64_D64_WRITE_IMAGE:status;
    }
}

static int d64_create_image(const char *path,const u8 *label)
{
    u8 attr;
    int target=fat_probe(&volume,path,0,0);
    if (target<0) return C64_D64_FAT_DIR;
    if (target) return 12;
    if (!volume.write) return 18;
    const char dir[]="C64        ";
    int folder=fat_probe(&volume,dir,&attr,0);
    if (folder<0 || (folder && (attr&24)!=16)) return C64_D64_FAT_DIR;
    if (!folder && fat_mkdir(&volume,dir)) return C64_D64_CREATE_DIR;
    u8 bam[256]={D64_DIR_TRACK,1,0x41,0};
    d64_bam_all_free(bam);
    d64_reserve(bam,D64_DIR_TRACK,0); d64_reserve(bam,D64_DIR_TRACK,1);
    for (unsigned i=0x90;i<=0xaa;++i) bam[i]=0xa0;
    for (unsigned i=0;i<16;++i) bam[0x90+i]=label[i];
    bam[0xa2]=label[16]; bam[0xa3]=label[17]; bam[0xa5]='2'; bam[0xa6]='A';
    d64_seed seed={.bam=bam};
    int status=fat_create_seeded(&volume,path,D64_BYTES,d64_seed_image,&seed);
    switch (status) {
    case FAT_SEEDED_SLOT: return C64_D64_IMAGE_SLOT;
    case FAT_SEEDED_PUBLISH: return C64_D64_IMAGE_ENTRY;
    default: return d64_seed_result(&seed,status);
    }
}

/* Claim free data blocks using the 1541 map, never from the directory track. */
static unsigned d64_take(u8 *bam)
{
    for (unsigned t=1;t<=D64_TRACKS;++t) {
        if (t==D64_DIR_TRACK || !bam[4*t]) continue;
        for (unsigned s=0;s<d64_count(t);++s) if (d64_free(bam,t,s)) {
            d64_reserve(bam,t,s);
            return t<<8|s;
        }
    }
    return 0;
}

static int d64_reserve_dir_entry(fatfile *image,u8 *bam,d64_directory *dir)
{
    if (dir->free_sector) return 0;
    unsigned sector=1;
    while (sector<d64_count(D64_DIR_TRACK) &&
           (!d64_free(bam,D64_DIR_TRACK,sector) || (dir->seen&(1u<<sector)))) ++sector;
    if (sector==d64_count(D64_DIR_TRACK)) return 17;
    u8 block[256];
    int error=d64_read_sector(image,D64_DIR_TRACK,dir->last,block);
    if (error) return error;
    block[0]=D64_DIR_TRACK; block[1]=(u8)sector;
    error=d64_write_sector(image,D64_DIR_TRACK,dir->last,block);
    if (error) return error;
    for (unsigned i=0;i<256;++i) block[i]=0;
    block[1]=255;
    error=d64_write_sector(image,D64_DIR_TRACK,sector,block);
    if (error) return error;
    d64_reserve(bam,D64_DIR_TRACK,sector);
    dir->free_sector=sector;
    dir->free_entry=0;
    return 0;
}

static int d64_record_prg(fatfile *image,const u8 *bam,const d64_directory *dir,
                          const u8 *name,unsigned first,unsigned blocks)
{
    u8 block[256];
    int error=d64_read_sector(image,D64_DIR_TRACK,dir->free_sector,block);
    if (error) return error;
    u8 *entry=block+dir->free_entry*32;
    for (unsigned i=2;i<32;++i) entry[i]=0;
    entry[2]=0x82; entry[3]=(u8)(first>>8); entry[4]=(u8)first;
    unsigned i=0;
    for (;i<16 && name[i];++i) entry[i+5]=name[i];
    for (;i<16;++i) entry[i+5]=0xa0;
    entry[30]=(u8)blocks; entry[31]=(u8)(blocks>>8);
    error=d64_write_sector(image,D64_DIR_TRACK,dir->free_sector,block);
    return error?error:d64_write_sector(image,D64_DIR_TRACK,0,bam);
}

static int d64_write_prg(fatfile *image,u8 *bam,const d64_directory *dir,const u8 *name,
                         const u8 *bytes,u32 length)
{
    u8 block[256];
    unsigned first=d64_take(bam), current=first, blocks=0;
    if (!current) return 17;
    while (length) {
        unsigned take=length>D64_PAYLOAD?D64_PAYLOAD:length;
        unsigned next=length>take?d64_take(bam):take+1;
        if (!next) return 17;
        block[0]=(u8)(next>>8); block[1]=(u8)next;
        for (unsigned i=0;i<D64_PAYLOAD;++i) block[i+2]=i<take?bytes[i]:0;
        int error=d64_write_sector(image,current>>8,current&255,block);
        if (error) return error;
        ++blocks; bytes+=take; length-=take; current=next;
    }
    return d64_record_prg(image,bam,dir,name,first,blocks);
}

static unsigned d64_prg_blocks(const d64_directory *dir)
{
    return dir->match[30]|(unsigned)dir->match[31]<<8;
}

/* Copy raw 1541 payload sectors, including the PRG load address. Read the
 * source through its old FAT32 chain until the staged image is published. */
static int d64_copy_prg(fatfile *source,fatfile *image,u8 *bam,const d64_directory *dir,
                        const u8 *name)
{
    u8 block[256];
    unsigned first=d64_take(bam), current=first, blocks=d64_prg_blocks(dir);
    unsigned track=dir->match[3], sector=dir->match[4];
    if (!current) return 17;
    for (unsigned i=0;i<blocks;++i) {
        int error=d64_read_sector(source,track,sector,block);
        if (error) return error;
        track=block[0]; sector=block[1];
        if ((i+1<blocks)!=!!track || (!track && !sector)) return 13;
        unsigned next=0;
        if (track) {
            next=d64_take(bam);
            if (!next) return 17;
            block[0]=(u8)(next>>8);
            block[1]=(u8)next;
        }
        error=d64_write_sector(image,current>>8,current&255,block);
        if (error) return error;
        current=next;
    }
    return d64_record_prg(image,bam,dir,name,first,blocks);
}

static int d64_chain_disjoint(fatfile *file,unsigned track,unsigned sector,const u8 *released)
{
    u8 block[256];
    for (unsigned steps=0;track;++steps) {
        int index=d64_sector(track,sector);
        if (index<0 || steps>=D64_SECTORS || released[index/8]&(1u<<(index%8)))
            return d64_bad_link(track,sector);
        int error=d64_read_sector(file,track,sector,block);
        if (error) return error;
        track=block[0]; sector=block[1];
    }
    return 0;
}

static int d64_check_release(fatfile *file,const d64_directory *dir,const u8 *released)
{
    u8 block[256];
    for (unsigned sector=1;sector<d64_count(D64_DIR_TRACK);++sector) {
        if (!(dir->seen&(1u<<sector))) continue;
        int error=d64_read_sector(file,D64_DIR_TRACK,sector,block);
        if (error) return error;
        for (unsigned i=0;i<8;++i) {
            const u8 *entry=block+i*32;
            if (!entry[2] || (sector==dir->match_sector && i==dir->match_entry)) continue;
            error=d64_chain_disjoint(file,entry[3],entry[4],released);
            if (!error && (entry[2]&0x0fu)==4)
                error=d64_chain_disjoint(file,entry[21],entry[22],released);
            if (error) return error;
        }
    }
    return 0;
}

static int d64_check_prg_chain(fatfile *file,const u8 *bam,const d64_directory *dir,u8 *visited)
{
    u8 block[256];
    unsigned track=dir->match[3], sector=dir->match[4], count=0;
    do {
        int index=d64_sector(track,sector);
        if (index<0 || track==D64_DIR_TRACK || d64_free(bam,track,sector) ||
            (visited[index/8]&(1u<<(index%8)))) return d64_bad_link(track,sector);
        int error=d64_read_sector(file,track,sector,block);
        if (error) return error;
        visited[index/8]|=(u8)(1u<<(index%8));
        ++count;
        track=block[0]; sector=block[1];
    } while (track);
    return sector && count==d64_prg_blocks(dir)?0:d64_bad_link(D64_DIR_TRACK,dir->match_sector);
}

static int d64_release_prg(fatfile *file,u8 *bam,const d64_directory *dir)
{
    u8 released[(D64_SECTORS+7)/8]={0};
    int error=d64_check_prg_chain(file,bam,dir,released);
    if (error) return error;
    error=d64_check_release(file,dir,released);
    if (error) return error;
    unsigned index=0;
    for (unsigned t=1;t<=D64_TRACKS;++t) {
        for (unsigned s=0;s<d64_count(t);++s,++index) {
            if (!(released[index/8]&(1u<<(index%8)))) continue;
            ++bam[4*t];
            bam[4*t+1+s/8]|=(u8)(1u<<(s%8));
        }
    }
    return 0;
}

static int d64_edit_entry(fatfile *file,u8 *bam,const d64_directory *dir,const u8 *new_name)
{
    u8 block[256];
    int error=d64_read_sector(file,D64_DIR_TRACK,dir->match_sector,block);
    if (error) return error;
    u8 *entry=block+dir->match_entry*32;
    if (new_name) {
        unsigned i=0;
        for (;i<16 && new_name[i];++i) entry[5+i]=new_name[i];
        for (;i<16;++i) entry[5+i]=0xa0;
    } else {
        for (unsigned i=2;i<32;++i) entry[i]=0;
    }
    error=d64_write_sector(file,D64_DIR_TRACK,dir->match_sector,block);
    return error || new_name?error:d64_write_sector(file,D64_DIR_TRACK,0,bam);
}

/* Validate against a reconstructed BAM. A sector claimed twice means a
 * cycle or a cross-link, regardless of what the old BAM declared free. */
static int d64_claim_block(fatfile *file,u8 *bam,unsigned track,unsigned sector,u8 *block)
{
    if (!track || track>D64_TRACKS || sector>=d64_count(track) || !d64_free(bam,track,sector))
        return d64_bad_link(track,sector);
    d64_reserve(bam,track,sector);
    return d64_read_sector(file,track,sector,block);
}

static int d64_validate_data_block(fatfile *file,u8 *bam,unsigned *track,unsigned *sector)
{
    u8 block[256];
    int error=d64_claim_block(file,bam,*track,*sector,block);
    if (error) return error;
    if (!block[0] && !block[1]) return d64_bad_link(*track,*sector);
    *track=block[0]; *sector=block[1];
    return 0;
}

static int d64_validate_relative(fatfile *file,u8 *bam,const u8 *entry,unsigned expected)
{
    enum { REL_SIDE_MAX=6, REL_POINTER_START=16 };
    u8 side_index[2*REL_SIDE_MAX], side[256];
    unsigned track=entry[21], sector=entry[22], sides=0, data_blocks=0;
    unsigned data_track=entry[3], data_sector=entry[4];
    if (!track || !entry[23] || entry[23]==255) return 13;
    do {
        if (sides==REL_SIDE_MAX) return 13;
        int error=d64_claim_block(file,bam,track,sector,side);
        if (error) return error;
        if (side[2]!=sides || side[3]!=entry[23] ||
            side[4+2*sides]!=track || side[5+2*sides]!=sector) return d64_bad_link(track,sector);
        for (unsigned i=0;i<sizeof side_index;++i) {
            if (!sides) side_index[i]=side[4+i];
            else if (side_index[i]!=side[4+i]) return d64_bad_link(track,sector);
        }
        /* The last side sector stores the index of its last used byte. */
        unsigned end=side[0]?sizeof side:(unsigned)side[1]+1;
        if (end<REL_POINTER_START+2 || end%2) return d64_bad_link(track,sector);
        for (unsigned i=REL_POINTER_START;i<end;i+=2) {
            if (side[i]!=data_track || side[i+1]!=data_sector) return d64_bad_link(track,sector);
            error=d64_validate_data_block(file,bam,&data_track,&data_sector);
            if (error) return error;
            ++data_blocks;
        }
        ++sides;
        track=side[0]; sector=side[1];
    } while (track);
    for (unsigned i=2*sides;i<sizeof side_index;++i) if (side_index[i]) return 13;
    return !data_track && data_blocks+sides==expected?0:13;
}

static int d64_validate_file(fatfile *file,u8 *bam,const u8 *entry)
{
    unsigned type=entry[2], kind=type&15;
    if (!type) return 0;
    /* Leave incomplete saves and layouts with unhandled auxiliary sectors alone. */
    if (!(type&0x80) || (type&0x30) || kind>4 || entry[28] || entry[29]) return 13;
    unsigned expected=entry[30]|(unsigned)entry[31]<<8;
    if (kind==4) return d64_validate_relative(file,bam,entry,expected);
    if (entry[21] || entry[22] || entry[23]) return 13;
    unsigned track=entry[3], sector=entry[4], count=0;
    if (!track && sector) return 13;
    while (track) {
        int error=d64_validate_data_block(file,bam,&track,&sector);
        if (error) return error;
        ++count;
    }
    return count==expected?0:13;
}

static int d64_rebuild_bam(fatfile *file,u8 *bam,int *changed)
{
    u8 rebuilt[D64_BAM_END], block[256];
    /* GEOS can keep a directory border outside the standard directory chain. */
    if (bam[1]!=1 || bam[0xab] || ((bam[0xad]|32)=='g' && (bam[0xae]|32)=='e' &&
                      (bam[0xaf]|32)=='o' && (bam[0xb0]|32)=='s'))
        return d64_bad_link(D64_DIR_TRACK,0);
    for (unsigned i=4;i<sizeof rebuilt;++i) rebuilt[i]=bam[i];
    d64_bam_all_free(rebuilt);
    d64_reserve(rebuilt,D64_DIR_TRACK,0);
    unsigned track=bam[0], sector=bam[1];
    while (track) {
        if (track!=D64_DIR_TRACK) return d64_bad_link(track,sector);
        int error=d64_claim_block(file,rebuilt,track,sector,block);
        if (error) return error;
        for (unsigned i=0;i<8;++i) {
            error=d64_validate_file(file,rebuilt,block+i*32);
            if (error==13 && !d64_detail.code) return d64_bad_link(track,sector);
            if (error) return error;
        }
        track=block[0]; sector=block[1];
    }
    *changed=0;
    for (unsigned i=4;i<sizeof rebuilt;++i) {
        if (bam[i]!=rebuilt[i]) *changed=1;
        bam[i]=rebuilt[i];
    }
    return 0;
}

typedef struct {
    fatfile *source;
    d64_directory *directory;
    u8 *bam;
    const u8 *name, *bytes;
    u32 length;
    int operation;
} d64_update;

static int d64_edit_staged(fatfile *file,void *opaque)
{
    d64_update *update=opaque;
    if (update->operation==C64_D64_VALIDATE)
        return d64_write_sector(file,D64_DIR_TRACK,0,update->bam);
    if (update->length || update->operation==C64_D64_COPY) {
        int error=d64_reserve_dir_entry(file,update->bam,update->directory);
        if (error) return error;
        if (update->operation==C64_D64_COPY)
            return d64_copy_prg(update->source,file,update->bam,update->directory,update->bytes);
        return d64_write_prg(file,update->bam,update->directory,update->name,update->bytes,update->length);
    }
    const u8 *new_name=update->operation==C64_D64_RENAME?update->bytes:0;
    return d64_edit_entry(file,update->bam,update->directory,new_name);
}

static int d64_commit_update(fatfile *file,d64_update update)
{
    fatfile source=*file;
    if (fat_seek(&source,0)) return C64_D64_READ_IMAGE;
    d64_seed seed={.source=&source};
    update.source=&source;
    int status=fat_replace_seeded(file,d64_seed_image,&seed,d64_edit_staged,&update);
    switch (status) {
    case FAT_SEEDED_SLOT: return C64_D64_FAT_DIR;
    case FAT_SEEDED_PUBLISH: return C64_D64_IMAGE_ENTRY;
    case FAT_SEEDED_RECLAIM: return C64_D64_RECLAIM;
    default: return d64_seed_result(&seed,status);
    }
}

static int d64_validate_image(fatfile *file,u8 attr,u8 *bam,u32 *rebuilt)
{
    if (rebuilt) *rebuilt=0;
    int changed;
    int error=d64_rebuild_bam(file,bam,&changed);
    if (error || !changed) return error;
    if (!file->fs->write || (attr&1)) return 18;
    d64_update update={.bam=bam,.operation=C64_D64_VALIDATE};
    error=d64_commit_update(file,update);
    if (!error && rebuilt) *rebuilt=1;
    return error;
}

static int d64_execute(int operation,const char *path,const u8 *name,u8 *bytes,u32 capacity,u32 *size)
{
    if (!mounted) return 11;
    if (operation==C64_D64_CREATE) return d64_create_image(path,name);
    fatfile file;
    u8 attr;
    int found=fat_probe(&volume,path,&attr,&file);
    if (found<=0) return found<0?C64_D64_FAT_DIR:10;
    if ((attr&24) || file.size!=D64_BYTES) return 13;
    u8 bam[256]; d64_directory directory={0};
    int error=d64_bam(&file,bam);
    if (error) return error;
    if (operation==C64_D64_VALIDATE) return d64_validate_image(&file,attr,bam,size);
    if (operation==C64_D64_LIST) {
        if (!bytes || capacity<sizeof(c64_d64_listing)) return 13;
        return d64_listing(&file,bam,&directory,(c64_d64_listing *)bytes);
    }
    error=d64_scan(&file,bam,name,&directory,0);
    if (error || operation==C64_D64_MOUNT) return error;
    if (operation==C64_D64_LOAD) return d64_load_prg(&file,&directory,bytes,capacity,size);
    if (!volume.write || (attr&1)) return 18;
    if (!d64_writable_bam(bam,directory.seen)) return d64_bad_link(D64_DIR_TRACK,0);
    u32 length=0;
    if (operation==C64_D64_SAVE || operation==C64_D64_REPLACE) {
        if (operation==C64_D64_SAVE && directory.match[2]) return 12;
        if (!size || !*size || *size>capacity) return 14;
        length=*size;
        if (directory.match[2]) {
            if ((directory.match[2]&0x8fu)!=0x82) return d64_fault(13,C64_DOS_TYPE,0,0);
            if (directory.match[2]&0x40) return 18;
            /* Reuse the old slot and blocks in the staged version. The
               mounted D64 keeps its original directory and BAM until commit. */
            error=d64_release_prg(&file,bam,&directory);
            if (error) return error;
            directory.free_sector=directory.match_sector;
            directory.free_entry=directory.match_entry;
        }
    } else {
        if (!directory.match[2]) return 10;
        if ((directory.match[2]&0x8fu)!=0x82)
            return d64_fault(operation==C64_D64_COPY?13:10,C64_DOS_TYPE,0,0);
        if (operation!=C64_D64_COPY && (directory.match[2]&0x40)) return 18;
        if (operation==C64_D64_RENAME || operation==C64_D64_COPY) {
            if (!bytes) return 13;
            if (operation==C64_D64_RENAME && d64_name_matches(directory.match,bytes)) return 0;
            d64_directory destination={0};
            error=d64_scan(&file,bam,bytes,&destination,0);
            if (error) return error;
            if (destination.match[2]) return 12;
            if (operation==C64_D64_COPY) {
                u8 visited[(D64_SECTORS+7)/8]={0};
                error=d64_check_prg_chain(&file,bam,&directory,visited);
                if (error) return error;
                unsigned free=0;
                for (unsigned t=1;t<=D64_TRACKS;++t)
                    if (t!=D64_DIR_TRACK) free+=bam[4*t];
                if (d64_prg_blocks(&directory)>free) return 17;
            }
        } else if (operation==C64_D64_SCRATCH) {
            error=d64_release_prg(&file,bam,&directory);
            if (error) return error;
        } else return 13;
    }
    d64_update update={.directory=&directory,.bam=bam,.name=name,.bytes=bytes,
                       .length=length,.operation=operation};
    return d64_commit_update(&file,update);
}

static int c64_d64_io384(int operation,const char *path,const u8 *name,u8 *bytes,u32 capacity,
                         u32 *size,c64_dos_status *detail)
{
    d64_detail=(c64_dos_status){0};
    int result=d64_execute(operation,path,name,bytes,capacity,size);
    *detail=d64_detail;
    return result;
}
