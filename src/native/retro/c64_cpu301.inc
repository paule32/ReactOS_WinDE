/* Project 301: bounded, functional 6510 instruction interpreter. The bus is
 * the existing C64 model, not the host address space. Not cycle accurate. */
#define CPU301_N 0x80u
#define CPU301_V 0x40u
#define CPU301_Z 0x02u
#define CPU301_C 0x01u
#define CPU301_BUDGET 10000u
static struct { u8 a,x,y,sp,p,opcode; u16 pc,fault; unsigned steps; } cpu301;
static u8 cpu301_read(u16 a) { return (u8)c64_mem_read(a); }
static void cpu301_write(u16 a,u8 v) { c64_mem_write(a,v); }
static u8 cpu301_fetch(void) { u8 v=cpu301_read(cpu301.pc); cpu301.pc++; return v; }
static u16 cpu301_word(void) { u16 lo=cpu301_fetch(); return lo|((u16)cpu301_fetch()<<8); }
static void cpu301_push(u8 v) { cpu301_write(0x100u+cpu301.sp,v); cpu301.sp--; }
static u8 cpu301_pop(void) { cpu301.sp++; return cpu301_read(0x100u+cpu301.sp); }
static void cpu301_nz(u8 v) { cpu301.p=(cpu301.p&~(CPU301_N|CPU301_Z))|(v&CPU301_N)|(v?0:CPU301_Z); }
static void cpu301_cmp(u8 a,u8 b) { cpu301.p=(cpu301.p&~CPU301_C)|(a>=b?CPU301_C:0); cpu301_nz((u8)(a-b)); }
static void cpu301_branch(int take) { u8 off=cpu301_fetch(); if(take) cpu301.pc=(u16)(cpu301.pc+(off<128?(int)off:(int)off-256)); }
static void cpu301_reset(void) { cpu301.a=cpu301.x=cpu301.y=0; cpu301.p=0x20; cpu301.sp=0xff; cpu301.pc=cpu301.fault=0; cpu301.opcode=0; cpu301.steps=0; }
/* Returns 0 on top-level RTS, 15 for unsupported opcodes, 16 on budget.
 * Registers are retained across SYS calls; stack is private to each call. */
static int cpu301_sys(u16 address)
{
    cpu301.pc=address; cpu301.sp=0xff; cpu301.steps=0;
    cpu301_push(0xff); cpu301_push(0xff);
    while(cpu301.steps<CPU301_BUDGET)
    {
        cpu301.fault=cpu301.pc; cpu301.opcode=cpu301_fetch(); cpu301.steps++;
        u16 addr; u8 v;
        switch(cpu301.opcode)
        {
#define LOAD301(op,reg,expr) case op: cpu301.reg=(expr); cpu301_nz(cpu301.reg); break
#define STORE301(op,reg,expr) case op: addr=(expr); cpu301_write(addr,cpu301.reg); break
#define CMP301(op,reg,expr) case op: v=(expr); cpu301_cmp(cpu301.reg,v); break
#define R301(a) cpu301_read((u16)(a))
#define Z301 cpu301_fetch()
#define ABS301 cpu301_word()
        LOAD301(0xa9,a,Z301); LOAD301(0xa5,a,R301(Z301)); LOAD301(0xb5,a,R301((u8)(Z301+cpu301.x)));
        LOAD301(0xad,a,R301(ABS301)); LOAD301(0xbd,a,R301(ABS301+cpu301.x)); LOAD301(0xb9,a,R301(ABS301+cpu301.y));
        LOAD301(0xa2,x,Z301); LOAD301(0xa6,x,R301(Z301)); LOAD301(0xb6,x,R301((u8)(Z301+cpu301.y))); LOAD301(0xae,x,R301(ABS301)); LOAD301(0xbe,x,R301(ABS301+cpu301.y));
        LOAD301(0xa0,y,Z301); LOAD301(0xa4,y,R301(Z301)); LOAD301(0xb4,y,R301((u8)(Z301+cpu301.x))); LOAD301(0xac,y,R301(ABS301)); LOAD301(0xbc,y,R301(ABS301+cpu301.x));
        STORE301(0x85,a,Z301); STORE301(0x95,a,(u8)(Z301+cpu301.x)); STORE301(0x8d,a,ABS301); STORE301(0x9d,a,ABS301+cpu301.x); STORE301(0x99,a,ABS301+cpu301.y);
        STORE301(0x86,x,Z301); STORE301(0x96,x,(u8)(Z301+cpu301.y)); STORE301(0x8e,x,ABS301);
        STORE301(0x84,y,Z301); STORE301(0x94,y,(u8)(Z301+cpu301.x)); STORE301(0x8c,y,ABS301);
        CMP301(0xc9,a,Z301); CMP301(0xc5,a,R301(Z301)); CMP301(0xcd,a,R301(ABS301));
        CMP301(0xe0,x,Z301); CMP301(0xe4,x,R301(Z301)); CMP301(0xec,x,R301(ABS301));
        CMP301(0xc0,y,Z301); CMP301(0xc4,y,R301(Z301)); CMP301(0xcc,y,R301(ABS301));
        LOAD301(0xaa,x,cpu301.a); LOAD301(0xa8,y,cpu301.a); LOAD301(0x8a,a,cpu301.x); LOAD301(0x98,a,cpu301.y); LOAD301(0xba,x,cpu301.sp);
        case 0x9a: cpu301.sp=cpu301.x; break;
        case 0xe8: cpu301.x++; cpu301_nz(cpu301.x); break;
        case 0xc8: cpu301.y++; cpu301_nz(cpu301.y); break;
        case 0xca: cpu301.x--; cpu301_nz(cpu301.x); break;
        case 0x88: cpu301.y--; cpu301_nz(cpu301.y); break;
        case 0x48: cpu301_push(cpu301.a); break;
        case 0x68: cpu301.a=cpu301_pop(); cpu301_nz(cpu301.a); break;
        case 0x08: cpu301_push(cpu301.p|0x30); break;
        case 0x28: cpu301.p=(cpu301_pop()&~0x10)|0x20; break;
        case 0x18: cpu301.p&=~CPU301_C; break;
        case 0x38: cpu301.p|=CPU301_C; break;
        case 0x58: cpu301.p&=~4u; break;
        case 0x78: cpu301.p|=4u; break;
        case 0xb8: cpu301.p&=~CPU301_V; break;
        case 0xd8: cpu301.p&=~8u; break;
        case 0xf8: cpu301.p|=8u; break;
        case 0x4c: cpu301.pc=ABS301; break;
        case 0x20: addr=ABS301; v=(u8)((u16)(cpu301.pc-1)>>8); cpu301_push(v); cpu301_push((u8)(cpu301.pc-1)); cpu301.pc=addr; break;
        case 0x60:
            v=cpu301_pop(); addr=v|((u16)cpu301_pop()<<8); cpu301.pc=(u16)(addr+1);
            if(cpu301.sp==0xff && addr==0xffff) return 0;
            break;
        case 0x10: cpu301_branch(!(cpu301.p&CPU301_N)); break;
        case 0x30: cpu301_branch(cpu301.p&CPU301_N); break;
        case 0x50: cpu301_branch(!(cpu301.p&CPU301_V)); break;
        case 0x70: cpu301_branch(cpu301.p&CPU301_V); break;
        case 0x90: cpu301_branch(!(cpu301.p&CPU301_C)); break;
        case 0xb0: cpu301_branch(cpu301.p&CPU301_C); break;
        case 0xd0: cpu301_branch(!(cpu301.p&CPU301_Z)); break;
        case 0xf0: cpu301_branch(cpu301.p&CPU301_Z); break;
        case 0xea: break;
        default: return 15;
#undef LOAD301
#undef STORE301
#undef CMP301
#undef R301
#undef Z301
#undef ABS301
        }
    }
    return 16;
}
