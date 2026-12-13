#ifndef REDE_VGA_GRAPH219_H
#define REDE_VGA_GRAPH219_H
/* Requires the validated QEMU standard VGA PCI BAR. Port functions are
 * supplied by the supervisor (or the register mock). */
typedef struct {
    ul8 seq[5],crt[25],gc[9],attr[21],misc,si,ci,gi;
    ul16 enable;
} vga_graph_save219;
static int vga_graph_supported219(void)
{
    ul16 id=dispi_get219(0);
    return id>=0xb0c2u && id<=0xb0c5u && !(dispi_get219(4)&1u);
}
static void vga_graph_save_regs219(vga_graph_save219 *s)
{
    s->enable=dispi_get219(4);
    s->misc=in8(0x3cc);s->si=in8(0x3c4);s->ci=in8(0x3d4);s->gi=in8(0x3ce);
    for(unsigned i=0;i<5;i++)s->seq[i]=font59_get(0x3c4,(ul8)i);
    for(unsigned i=0;i<25;i++)s->crt[i]=font59_get(0x3d4,(ul8)i);
    for(unsigned i=0;i<9;i++)s->gc[i]=font59_get(0x3ce,(ul8)i);
    for(unsigned i=0;i<21;i++){
        (void)in8(0x3da);out8(0x3c0,(ul8)(0x20u|i));s->attr[i]=in8(0x3c1);
    }
    (void)in8(0x3da);out8(0x3c0,0x20);
}
static void vga_graph_restore219(const vga_graph_save219 *s)
{
    dispi_put219(4,s->enable);
    out8(0x3c2,s->misc);
    font59_put(0x3c4,0,1);
    for(unsigned i=1;i<5;i++)font59_put(0x3c4,(ul8)i,s->seq[i]);
    font59_put(0x3c4,0,s->seq[0]);
    font59_put(0x3d4,0x11,(ul8)(s->crt[0x11]&0x7fu));
    for(unsigned i=0;i<25;i++)if(i!=0x11)font59_put(0x3d4,(ul8)i,s->crt[i]);
    font59_put(0x3d4,0x11,s->crt[0x11]);
    for(unsigned i=0;i<9;i++)font59_put(0x3ce,(ul8)i,s->gc[i]);
    for(unsigned i=0;i<21;i++){
        (void)in8(0x3da);out8(0x3c0,(ul8)i);out8(0x3c0,s->attr[i]);
    }
    (void)in8(0x3da);out8(0x3c0,0x20);
    out8(0x3c4,s->si);out8(0x3d4,s->ci);out8(0x3ce,s->gi);
}
static int vga_graph_start219(volatile ul16 *fb)
{
    if(!fb || !vga_graph_supported219())return 0;
    vga_graph_save219 save;
    vga_graph_save_regs219(&save);
    dispi_put219(4,0);dispi_put219(1,800);dispi_put219(2,600);dispi_put219(3,16);
    dispi_put219(5,0);
    /* LFB + NOCLEARMEM: on failure text contents/font planes are intact. */
    dispi_put219(4,0xc1);dispi_put219(6,800);dispi_put219(8,0);dispi_put219(9,0);
    if((dispi_get219(4)&0x41u)!=0x41u || dispi_get219(1)!=800 ||
       dispi_get219(2)!=600 || dispi_get219(3)!=16 || dispi_get219(6)!=800 ||
       dispi_get219(7)<600 || dispi_get219(8) || dispi_get219(9))goto fail;
    /* DISPI programs packed-pixel VGA registers; explicitly select graphics
     * and unblank the screen even when leaving a cropped/wide text mode. */
    font59_put(0x3ce,6,(ul8)(font59_get(0x3ce,6)|1u));
    font59_put(0x3c4,1,(ul8)(font59_get(0x3c4,1)&~0x20u));
    (void)in8(0x3da);out8(0x3c0,0x30);
    ul8 a=in8(0x3c1);(void)in8(0x3da);out8(0x3c0,0x10);out8(0x3c0,(ul8)(a|1u));
    (void)in8(0x3da);out8(0x3c0,0x20);
    ul16 first=fb[0],last=fb[800u*600u-1u];
    fb[0]=0x1234;fb[800u*600u-1u]=0xabcd;
    int ok=fb[0]==0x1234 && fb[800u*600u-1u]==0xabcd;
    fb[0]=first;fb[800u*600u-1u]=last;
    if(!ok)goto fail;
    for(unsigned i=0;i<800u*600u;i++)fb[i]=0;
    return 1;
fail:
    vga_graph_restore219(&save);
    return 0;
}
#endif
