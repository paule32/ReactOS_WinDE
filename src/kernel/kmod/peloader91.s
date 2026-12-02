.section .kmod,"dr"
.long 0x444f4d4b,52,4
.short 1,0,1,0,0,0
.long 0,1
.rva _KmodInitialize
.rva _KmodShutdown
.rva modname
.long 0,0
modname:
.asciz "peloader.kmod"
