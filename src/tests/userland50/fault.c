int entry(void)
{
    unsigned value;
    __asm__ volatile("movl 0x100000,%0" : "=r"(value)::"memory");
    return (int)value;
}
