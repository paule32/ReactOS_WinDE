/* Stage 30 relocation host harness (GNU x86-64, low host addresses).
 * Real BIOS/segment registers and A20 are not emulated. Execute the actual
 * translated loader E820 predicate, sector-address calculation and copies.
 */
.text
.global _start
_start:
 cld
 mov r12d,1
 /* No map, then one record covering the complete kernel. */
 call kernel_range_usable
 jnc fail
 mov WORD PTR [map_count],1
 mov DWORD PTR [map_entries],0x100000
 mov DWORD PTR [map_entries+8],0x30000
 mov DWORD PTR [map_entries+16],1
 mov DWORD PTR [map_entries+20],1
 call kernel_range_usable
 jc fail
 /* Too short by one byte. */
 dec DWORD PTR [map_entries+8]
 call kernel_range_usable
 jnc fail
 inc DWORD PTR [map_entries+8]
 /* Any enabled reserved overlap rejects the entire destination. */
 mov r12d,2
 mov WORD PTR [map_count],2
 mov DWORD PTR [map_entries+24],0x12ffff
 mov DWORD PTR [map_entries+32],1
 mov DWORD PTR [map_entries+40],2
 mov DWORD PTR [map_entries+44],1
 call kernel_range_usable
 jnc fail
 mov DWORD PTR [map_entries+44],0
 call kernel_range_usable
 jc fail
 mov DWORD PTR [map_entries+44],1
 mov DWORD PTR [map_entries+24],0x130000
 call kernel_range_usable
 jc fail
 mov DWORD PTR [map_entries+24],0xfffff
 call kernel_range_usable
 jc fail
 /* Disabled usable record cannot justify destination. */
 mov DWORD PTR [map_entries+20],0
 call kernel_range_usable
 jnc fail
 mov DWORD PTR [map_entries+20],1
 /* 64-bit length, including arithmetic carry. */
 mov WORD PTR [map_count],1
 mov DWORD PTR [map_entries+8],0xffffffff
 call kernel_range_usable
 jc fail
 mov DWORD PTR [map_entries+8],0
 mov DWORD PTR [map_entries+12],1
 call kernel_range_usable
 jc fail
 /* Bounds of map count. */
 mov WORD PTR [map_count],129
 call kernel_range_usable
 jnc fail
 /* Every BIOS sector including both segment-boundary crossings. */
 mov r12d,3
 mov WORD PTR [lba],KERNEL_LBA
 mov r13d,0x10000
.sectors:
 call host_sector_address
 movzx eax,WORD PTR [host_es]
 shl eax,4
 cmp eax,r13d
 jne fail
 test bx,bx
 jne fail
 and eax,0xffff
 add eax,512
 cmp eax,0x10000
 ja fail
 add r13d,512
 inc WORD PTR [lba]
 cmp WORD PTR [lba],KERNEL_LBA+384
 jb .sectors
 cmp r13d,0x40000
 jne fail
 /* Copy distinctive data across the entire kernel staging region. FAT12
  * restoration overlaps part of that staging region only AFTER relocation. */
 mov r12d,4
 lea rdi,[stage_mem]
 xor eax,eax
 mov ecx,196608/4
.fill_kernel:
 stosd
 inc eax
 loop .fill_kernel
 lea rdi,[fat_stage_mem]
 mov ecx,32768/4
 mov eax,0x5aa5bcde
 rep stosd
 /* The actual kernel copy must be done first. */
 call boot_relocate_payloads
 lea rsi,[dest_mem]
 xor eax,eax
 mov ecx,196608/4
.check_kernel:
 cmp DWORD PTR [rsi],eax
 jne fail
 add rsi,4
 inc eax
 loop .check_kernel
 lea rsi,[stage_mem+65536]
 mov ecx,32768/4
.check_fat:
 cmp DWORD PTR [rsi],0x5aa5bcde
 jne fail
 add rsi,4
 loop .check_fat
 /* All reclaimed staging RAM except the restored FAT12 must be zero. */
 lea rsi,[stage_mem]
 mov ecx,65536/4
.check_zero_before:
 cmp DWORD PTR [rsi],0
 jne fail
 add rsi,4
 loop .check_zero_before
 lea rsi,[stage_mem+65536+32768]
 mov ecx,(196608-65536-32768)/4
.check_zero_after:
 cmp DWORD PTR [rsi],0
 jne fail
 add rsi,4
 loop .check_zero_after
 lea rsi,[fat_stage_mem]
 mov ecx,32768/4
.check_temp:
 cmp DWORD PTR [rsi],0
 jne fail
 add rsi,4
 loop .check_temp
 cmp DWORD PTR [stage_guard],0xa55acafe
 jne fail
 cmp DWORD PTR [dest_guard],0xa55acafe
 jne fail
 cmp DWORD PTR [fat_guard],0xa55acafe
 jne fail
 xor edi,edi
 jmp finish

fail:
 mov edi,r12d

finish:
 mov eax,60
 syscall

.data
.balign 16
map_count: .word 0
lba: .word 0
host_es: .word 0
.balign 16
map_entries: .space 128*24
.balign 16
stage_mem: .space 196608
stage_guard: .long 0xa55acafe
dest_mem: .space 196608
dest_guard: .long 0xa55acafe
fat_stage_mem: .space 32768
fat_guard: .long 0xa55acafe
