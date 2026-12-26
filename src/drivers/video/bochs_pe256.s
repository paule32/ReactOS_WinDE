# Standalone PE32 native driver probe. cdecl, Ring 0 only.
# int BochsProbe(unsigned pci_ids, unsigned bar0, unsigned *result)
# result: size, ABI, physical base, DISPI ID. No mapping or mode changes.
.text
.globl _BochsProbe
_BochsProbe:
    pushl %ebx
    pushl %esi
    cmpl $0x11111234,12(%esp)
    jne 1f
    movl 16(%esp),%ebx
    testl $7,%ebx
    jnz 1f
    andl $0xfffffff0,%ebx
    jz 1f
    movl 20(%esp),%esi
    testl %esi,%esi
    jz 1f
    pushfl
    cli
    movw $0x1ce,%dx
    inw %dx,%ax
    pushl %eax
    xorw %ax,%ax
    outw %ax,%dx
    incw %dx
    inw %dx,%ax
    movzwl %ax,%ecx
    decw %dx
    popl %eax
    outw %ax,%dx
    popfl
    cmpl $0xb0c0,%ecx
    jb 1f
    cmpl $0xb0c5,%ecx
    ja 1f
    movl $16,(%esi)
    movl $1,4(%esi)
    movl %ebx,8(%esi)
    movl %ecx,12(%esi)
    xorl %eax,%eax
    jmp 2f
1:  movl $-1,%eax
2:  popl %esi
    popl %ebx
    ret
.globl _DriverEntry
_DriverEntry:
    movl $0xc00000bb,%eax
    ret $8
