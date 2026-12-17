/* One independent controller per PE process. The guest timer runs at 100 Hz.
 * snapshot is copied to the local supervisor, never to the remote client. */
typedef struct {
    uint32_t fps10,bytesLo,bytesHi,perSecond,saved10,limit;
} snapshot284;
_Static_assert(sizeof(snapshot284)==24,"rdpstats284.asm row");
typedef struct {
    snapshot284 report;
    uint64_t total,raw,packed;
    unsigned stamp,frames,windowBytes;
    unsigned begin,lastProgress,lastDone,deadline,level,good;
    unsigned rawFrame,packedFrame;
    byte on,busy,sealed;
} flow284;
static flow284 flow;
static const unsigned period284[4]={2,4,10,20};

static void start284(unsigned now)
{
    flow=(flow284){0};
    flow.on=1;
    flow.stamp=flow.lastDone=flow.deadline=now;
    flow.report.limit=50;
}
/* Do not cancel a partially encoded image. Coalesce only redraw requests
 * for the next image. Input and network receive continue independently. */
static int ready284(unsigned now)
{
    if(!flow.on)return 1;
    if(flow.busy)return 0;
    if(now-flow.lastDone>=200){
        flow.level=flow.good=0;
        return 1;
    }
    return (int)(now-flow.deadline)>=0;
}
static void begin284(unsigned now)
{
    flow.busy=1;
    flow.begin=flow.lastProgress=now;
    flow.rawFrame=flow.packedFrame=0;
}
static void payload284(unsigned raw,unsigned packed)
{
    if(flow.busy){
        flow.rawFrame+=raw;
        flow.packedFrame+=packed;
    }
}
static void progress284(unsigned now,unsigned n)
{
    if(!flow.on)return;
    flow.total+=n;
    flow.windowBytes+=n;
    flow.lastProgress=now;
}
static void slow284(unsigned level)
{
    if(level>flow.level)flow.level=level;
    flow.good=0;
}
static void blocked284(unsigned now)
{
    if(!flow.busy)return;
    unsigned idle=now-flow.lastProgress;
    /* A full normal TCP window at the end of one tick is not a stall. */
    if(idle>=3)slow284(idle>=12?3:idle>=6?2:1);
}
static unsigned batch284(void)
{
    static const byte sizes[4]={24,16,10,6};
    return sizes[flow.level];
}
static void complete284(unsigned now)
{
    if(!flow.busy || !flow.sealed)return;
    unsigned elapsed=now-flow.begin;
    flow.busy=flow.sealed=0;
    ++flow.frames;
    flow.raw+=flow.rawFrame;
    flow.packed+=flow.packedFrame;
    /* Recover toward the achievable rate even on a connection that
     * cannot sustain 50 FPS. A matching sample breaks the fast streak. */
    unsigned needed=elapsed>=13?3:elapsed>=6?2:elapsed>=3?1:0;
    if(needed>=flow.level)slow284(needed);
    else if(++flow.good>=4){
        --flow.level;
        flow.good=0;
    }
    flow.deadline=flow.begin+period284[flow.level];
    flow.lastDone=now;
}
/* No 64-bit division helper in the freestanding i386 runtime. Scale both
 * totals together before calculating the percentage in tenths. */
static unsigned saving284(uint64_t raw,uint64_t packed)
{
    if(!raw || packed>=raw)return 0;
    while(raw>4000000u){raw>>=1;packed>>=1;}
    unsigned n=(unsigned)raw;
    return ((n-(unsigned)packed)*1000u+n/2)/n;
}
static void sample284(unsigned now)
{
    unsigned dt=now-flow.stamp;
    if(!flow.on || dt<100)return;
    if(!flow.busy && now-flow.lastDone>=200)flow.level=flow.good=0;
    snapshot284 *r=&flow.report;
    r->fps10=(flow.frames*1000u+dt/2)/dt;
    r->bytesLo=(uint32_t)flow.total;
    r->bytesHi=(uint32_t)(flow.total>>32);
    r->perSecond=(flow.windowBytes/dt)*100u+(flow.windowBytes%dt)*100u/dt;
    r->saved10=saving284(flow.raw,flow.packed);
    r->limit=100/period284[flow.level];
    flow.stamp=now;
    flow.frames=flow.windowBytes=0;
}
