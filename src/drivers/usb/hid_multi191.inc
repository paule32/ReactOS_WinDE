/* Shared UHCI boot HID (desktop, text, C64, Amiga): one controller, two root ports, one hub level.
 * Eight independent queue heads/TDs in previously reserved DMA RAM. */
#define HID191_MAX 8u
#define HID191_BASE (DMA_BASE+0x2000u)
#define HID191_Q(i) (HID191_BASE+(i)*0x100u)
#define HID191_T(i) (HID191_Q(i)+16u)
#define HID191_D(i) (HID191_Q(i)+32u)
typedef struct {
    hid_keyboard keys;
    hid_interface desc;
    u16 root;
    u8 addr, slow, mouse, toggle, armed, buttons, live;
    u32 deadline;
} hid191_slot;
static hid191_slot hid191[HID191_MAX];
static unsigned count191, cursor191, nextaddr191;
static int multi191;
static unsigned hid191_buttons(void)
{
    unsigned b=0;
    for(unsigned i=0;i<count191;i++) if(hid191[i].live) b|=hid191[i].buttons;
    return b;
}
static void hid191_reset(void)
{
    count191=cursor191=0; nextaddr191=1;
}
/* Fetch the complete config; keep address 0 exclusive while resetting ports. */
static int hid191_device(u8 *b,u32 *total,u8 *cls)
{
    const volatile u8 *d=PHYS(DATA);
    packet=8; address=0;
    if(control(0x80,6,0x100,0,8) || d[0]!=18 || d[1]!=1) return -1;
    packet=d[7];
    if((packet!=8 && packet!=16 && packet!=32 && packet!=64) || (low_speed && packet!=8)) return -1;
    if(nextaddr191>127 || control(0,5,(u16)nextaddr191,0,0)) return -1;
    address=(u8)nextaddr191++;
    if(delay(3) || control(0x80,6,0x100,0,18) || d[1]!=1 || !d[17]) return -1;
    *cls=d[4];
    if(control(0x80,6,0x200,0,9) || d[1]!=2) return -1;
    *total=d[2]|((u32)d[3]<<8);
    if(*total<9 || *total>256 || control(0x80,6,0x200,0,(u16)*total)) return -1;
    for(u32 j=0;j<*total;j++) b[j]=d[j];
    return 0;
}
static void hid191_bind(const u8 *b,u32 n,u16 root)
{
    hid_interface desc[HID191_MAX]; u8 kind[HID191_MAX];
    unsigned num=hid_collect_boot191(b,n,desc,kind,HID191_MAX);
    if(!num || control(0,9,b[5],0,0)) return;
    for(unsigned j=0;j<num && count191<HID191_MAX && io;j++) {
        if(low_speed && desc[j].maxpacket>8) continue;
        /* Preserve the validated wheel layout from Stage 182, independently
         * for every mouse. Unknown descriptors use three-byte boot protocol. */
        int report=0;
        if(kind[j]==2 && desc[j].maxpacket>=4) {
            u32 size=hid_mouse_descriptor_length182(b,n,desc[j].iface);
            if(size && !control(0x81,6,0x2200,desc[j].iface,(u16)size)) {
                u8 layout[256]; const volatile u8 *d=PHYS(DATA);
                for(u32 k=0;k<size;k++) layout[k]=d[k];
                if(hid_mouse_wheel_layout182(layout,size) && !control(0x21,11,1,desc[j].iface,0))
                    report=1;
            }
        }
        if(!io) break;
        if(!report && control(0x21,11,0,desc[j].iface,0)) continue;
        if(report) usb_log("USB HID WHEEL REPORT READY\n");
        if(control(0x21,10,kind[j]==2?0:0x7d00,desc[j].iface,0) && !io) break;
        hid191_slot *s=&hid191[count191++];
        *s=(hid191_slot){0}; s->desc=desc[j]; s->addr=address; s->slow=low_speed;
        s->root=root; s->mouse=kind[j]==2; s->live=1;
        usb_log(s->mouse?"USB HID MOUSE READY\n":"USB HID KEYBOARD READY\n");
    }
}
static void hid191_hub(u16 root,u8 config)
{
    const volatile u8 *d=PHYS(DATA);
    u8 hub=address, hp=packet;
    if(low_speed || control(0,9,config,0,0) || control(0xa0,6,0x2900,0,7) || d[1]!=0x29) return;
    unsigned ports=d[2], power=2u*d[5]+20u;
    if(ports>8) ports=8;
    for(unsigned p=1;p<=ports && io;p++) (void)control(0x23,3,8,(u16)p,0);
    if(delay(power)) return;
    for(unsigned p=1;p<=ports && io && count191<HID191_MAX;p++) {
        address=hub; packet=hp; low_speed=0;
        if(control(0xa3,0,0,(u16)p,4) || !(d[0]&1)) continue;
        int ok=0;
        if(!control(0x23,3,4,(u16)p,0) && !delay(60) &&
           !control(0xa3,0,0,(u16)p,4) && (d[0]&0x13)==3 && !(d[1]&4)) {
            u8 slow=!!(d[1]&2);
            (void)control(0x23,1,20,(u16)p,0); /* C_PORT_RESET */
            low_speed=slow;
            u8 b[256],cls; u32 n;
            ok=!hid191_device(b,&n,&cls);
            if(ok && cls!=9) hid191_bind(b,n,root);
        }
        if(!ok && io) { address=hub; packet=hp; low_speed=0;
            /* Never reset another port while a failed address-zero device
             * might still be enabled. Stop this hub if disable fails. */
            if(control(0x23,1,1,(u16)p,0)) return;
        }
    }
}
static void hid191_root(u16 p)
{
    out16(p,0x200); if(delay(50)) return;
    out16(p,0); if(delay(10)) return;
    out16(p,0x0e); if(delay(10)) return;
    u16 v=in16(p); if((v&5)!=5) return;
    low_speed=!!(v&0x100);
    u8 b[256],cls; u32 n;
    if(hid191_device(b,&n,&cls)) { if(io) out16(p,0x0a); return; }
    if(cls==9) hid191_hub(p,b[5]); else hid191_bind(b,n,p);
}
static int hid191_start(u32 now)
{
    for(unsigned i=0;i<2 && io && count191<HID191_MAX;i++) {
        u16 p=io+0x10+2*i;
        if(in16(p)&1) hid191_root(p);
    }
    if(!io || !count191) return -1;
    /* Horizontal QH chain: a NAK in one endpoint does not stop another. */
    for(unsigned i=0;i<count191;i++) {
        volatile u32 *q=td(HID191_Q(i));
        q[0]=i+1<count191?(HID191_Q(i+1)|2u):TERM; q[1]=TERM;
        hid191[i].deadline=now;
    }
    __asm__ volatile("":::"memory");
    QH[0]=HID191_Q(0)|2u;
    usb_log("USB HID ENDPOINTS: ");
    out8(0xe9,(u8)('0'+count191)); out8(0xe9,'\n');
    return 0;
}
static int hid191_poll(u32 now,hid_event *event)
{
    if(!io) return -1;
    if(in16(io+2)&0x38) { stop(); return -1; }
    unsigned live=0;
    for(unsigned k=0;k<count191;k++) {
        unsigned i=(cursor191+k)%count191;
        hid191_slot *s=&hid191[i]; volatile u32 *q=td(HID191_Q(i));
        if(!s->live) continue;
        u32 st=td(HID191_T(i))[1];
        if((in16(s->root)&5)!=5 || (s->armed && !(st&ACTIVE) && (st&ERRORS))) {
            q[1]=TERM; s->live=0; s->armed=0;
            if(s->mouse && s->buttons) {
                *event=(hid_event){2,0,0,hid191_buttons()}; cursor191=(i+1)%count191; return 1;
            }
            continue;
        }
        live++;
        int ready=0;
        if(s->armed && !(st&ACTIVE)) {
            s->armed=0; q[1]=TERM; s->toggle^=1;
            u32 n=((st&0x7ff)+1)&0x7ff;
            const volatile u8 *d=PHYS(HID191_D(i));
            u8 r[8];
            if(s->mouse && n>=3 && n<=s->desc.maxpacket) {
                unsigned m=n==4?4:3;
                for(unsigned j=0;j<m;j++) r[j]=d[j];
                ready=hid_mouse_report(r,m,&s->buttons,event);
                if(ready) event->flags=(event->flags&~7u)|hid191_buttons();
            } else if(!s->mouse && n==8) {
                for(unsigned j=0;j<8;j++) r[j]=d[j];
                hid_report(&s->keys,r,now);
            }
            s->deadline=now+(s->desc.interval+9u)/10u;
        }
        if(!s->armed && (int32_t)(now-s->deadline)>=0) {
            address=s->addr; low_speed=s->slow;
            make_td(HID191_T(i),TERM,PID_IN,s->desc.endpoint,s->toggle,s->mouse?s->desc.maxpacket:8,HID191_D(i));
            __asm__ volatile("":::"memory"); q[1]=HID191_T(i); s->armed=1;
        }
        if(!s->mouse) ready=hid_next(&s->keys,now,event);
        if(ready) { cursor191=(i+1)%count191; return 1; }
    }
    if(!live) { stop(); return -1; }
    return 0;
}
