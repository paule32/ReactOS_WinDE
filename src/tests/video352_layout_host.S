/* Viewport calculation and actual comp_init mapping path. PMM mock tracks
 * unique live pages and VA associations. Both allocation/mapping failure
 * are injected at the beginning, surface boundaries and last boot page. */
.equ FRAME_PAGES,235
.equ FIXED_PAGES,256+34+19+18
.equ TOTAL_PAGES,FIXED_PAGES+7*FRAME_PAGES+256+8+8+14
.equ MAX_PAGES,9000
.equ TABLE_PAGES,(0x5b000000-COMP_BASE)/4096
.macro check addr,value
 cmp DWORD PTR [\addr],\value
 jne fail
.endm
.text
.global _start
_start:
 mov DWORD PTR [case_no],1
 mov eax,800
 mov ecx,600
 call comp_layout352
 jc fail
 check comp_width259,800
 check comp_height259,600
 check comp_pitch259,1600
 check comp_dwords259,400
 check comp_visible_bytes352,960000
 check comp_surface_bytes260,962560
 check comp_boot_end352,COMP353_BOOT+962560
 check comp_work_h352,566
 check comp_max_x352,779
 check comp_max_y352,545

 mov DWORD PTR [case_no],2
 mov eax,832
 mov ecx,624
 call comp_layout352
 jc fail
 check comp_width259,832
 check comp_height259,624
 check comp_pitch259,1664
 check comp_dwords259,416
 check comp_visible_bytes352,1038336
 check comp_surface_bytes260,1040384
 check comp_boot_end352,COMP353_BOOT+1040384
 check comp_work_h352,590
 check comp_max_x352,811
 check comp_max_y352,569

 /* Larger layout and actual mapping path, without activating hardware. */
 mov DWORD PTR [case_no],3
 lea ebp,[profiles]
profile_loop:
 mov eax,[ebp]
 mov ecx,[ebp+4]
 call comp_layout352
 jc fail
 mov eax,[ebp+8]
 cmp [comp_surface_bytes260],eax
 jne fail
 cmp [comp_extra_bytes353],eax
 jne fail
 mov ecx,[ebp+12]
 cmp [comp_title_bytes353],ecx
 jne fail
 mov edx,[ebp+16]
 cmp [comp_bar_bytes353],edx
 jne fail
 mov ebx,eax
 add ebx,COMP353_BOOT
 cmp [comp_boot_end352],ebx
 jne fail
 call reset_mock
 call comp_map_graphics353
 jc fail
 lea eax,[edx+ecx*2]
 add eax,[ebp+8]
 mov ebx,[ebp+8]
 imul ebx,7
 add eax,ebx
 shr eax,12
 add eax,FIXED_PAGES
 cmp [map_pages],eax
 jne fail
 cmp [live_pages],eax
 jne fail
 call assert_region_tails
 call comp_release_graphics353
 mov ecx,[comp_surface_bytes260]
 mov eax,ecx
 shr eax,12
 cmp [live_pages],eax
 jne fail
 cmp [map_pages],eax
 jne fail
 mov ebx,COMP353_BOOT
 call comp_free_region353
 check live_pages,0
 check map_pages,0
 add ebp,20
 cmp ebp,OFFSET FLAT:profiles_end
 jb profile_loop

 /* Invalid layout leaves the last committed geometry intact. */
 mov DWORD PTR [case_no],4
 lea esi,[invalid]
 mov ebp,8
bad_layout:
 mov eax,[esi]
 mov ecx,[esi+4]
 call comp_layout352
 jnc fail
 check comp_width259,1920
 check comp_height259,1080
 check comp_pitch259,3840
 check comp_dwords259,960
 check comp_visible_bytes352,4147200
 check comp_surface_bytes260,4149248
 check comp_extra_bytes353,4149248
 check comp_title_bytes353,73728
 check comp_bar_bytes353,131072
 check comp_boot_end352,COMP353_BOOT+4149248
 check comp_work_h352,1046
 check comp_max_x352,1899
 check comp_max_y352,1025
 add esi,8
 dec ebp
 jnz bad_layout

 /* Planning an offscreen layout is not hardware activation. */
 mov DWORD PTR [case_no],5
 call reset_mock
 mov DWORD PTR [gfx_width],832
 mov DWORD PTR [gfx_height],624
 mov DWORD PTR [gfx_pitch],1664
 call comp_init
 jnc fail
 check live_pages,0
 check map_calls,0
 mov DWORD PTR [gfx_width],800
 mov DWORD PTR [gfx_height],600
 mov DWORD PTR [gfx_pitch],1598
 call comp_init
 jnc fail
 check live_pages,0
 check map_calls,0
 mov DWORD PTR [gfx_pitch],1632

 /* Allocation/map failures must not leak either surface or boot pages. */
 mov DWORD PTR [case_no],6
 lea ebp,[failure_points]
failure_loop:
 call reset_mock
 mov eax,[ebp]
 mov [fail_alloc],eax
 call comp_init
 jnc fail
 check live_pages,0
 check map_pages,0
 cmp BYTE PTR [comp_ready],0
 jne fail
 check boot_calls,0
 call reset_mock
 mov eax,[ebp]
 mov [fail_map],eax
 call comp_init
 jnc fail
 check live_pages,0
 check map_pages,0
 cmp BYTE PTR [comp_ready],0
 jne fail
 check boot_calls,0
 add ebp,4
 cmp ebp,OFFSET FLAT:failure_points_end
 jb failure_loop

 mov DWORD PTR [case_no],7
 call reset_mock
 call comp_init
 jc fail
 check live_pages,TOTAL_PAGES
 check map_pages,TOTAL_PAGES
 check boot_calls,1
 cmp BYTE PTR [comp_ready],1
 jne fail
 check comp_hw_pitch,1632
 check comp_boot_end352,COMP353_BOOT+FRAME_PAGES*4096
 call assert_region_tails
 call comp_release_graphics353
 check live_pages,FRAME_PAGES
 check map_pages,FRAME_PAGES
 mov ebx,COMP353_BOOT
 mov ecx,[comp_surface_bytes260]
 call comp_free_region353
 check map_pages,0
 check live_pages,0

 /* A conflicting VA belongs to its incumbent mapping. Unwind earlier
  * regions and the partial window slot without touching that page. */
 mov DWORD PTR [case_no],8
 call reset_mock
 mov DWORD PTR [va_table+(COMP_BIG_WIN2-COMP_BASE)/4096*4+8],0x80000000
 mov DWORD PTR [map_pages],1
 call comp_map_graphics353
 jnc fail
 check live_pages,0
 check map_pages,1
 check va_table+(COMP_BIG_WIN2-COMP_BASE)/4096*4+8,0x80000000
 xor ebx,ebx
 jmp exit

fail:
 mov ebx,[case_no]
exit:
 mov eax,1
 int 0x80

/* Each independent region has backing up to its planned length. Check
 * unused slot tails, the original boot/retro range and nearby MMIO. */
assert_region_tails:
 pushad
 lea edi,[comp_regions353]
check_region:
 mov eax,[edi]
 sub eax,COMP_BASE
 shr eax,12
 cmp DWORD PTR [va_table+eax*4],0
 je fail
 mov edx,[edi+4]
 mov edx,[edx]
 shr edx,12
 add eax,edx
 cmp DWORD PTR [va_table+eax*4-4],0
 je fail
 /* Reserved title/bar slots or fixed spans may abut their neighbors
  * exactly. Verify the holes at the tails of the full-frame slots below. */
 add edi,8
 cmp edi,OFFSET FLAT:comp_regions_end353
 jb check_region
 mov eax,[comp_surface_bytes260]
 shr eax,12
 check va_table+(COMP_WIN1-COMP_BASE)/4096*4+eax*4,0
 check va_table+(COMP353_BOOT-COMP_BASE)/4096*4+eax*4,0
 check va_table+(COMP_BOOT_FB-COMP_BASE)/4096*4,0
 check va_table+(COMP_BOOT_END-COMP_BASE)/4096*4,0
 check va_table+(0x56400000-COMP_BASE)/4096*4,0
 popad
 ret

reset_mock:
 pushad
 xor eax,eax
 mov [alloc_calls],eax
 mov [map_calls],eax
 mov [boot_calls],eax
 mov [comp_ready],al
 mov DWORD PTR [fail_alloc],-1
 mov DWORD PTR [fail_map],-1
 lea edi,[page_table]
 mov ecx,MAX_PAGES+1
 cld
 rep stosd
 lea edi,[va_table]
 mov ecx,TABLE_PAGES
 rep stosd
 popad
 ret

alloc_page:
 mov eax,[alloc_calls]
 cmp eax,[fail_alloc]
 je no_page
 inc DWORD PTR [alloc_calls]
 inc eax
 cmp eax,MAX_PAGES
 ja fail
 cmp DWORD PTR [page_table+eax*4],0
 jne fail
 mov DWORD PTR [page_table+eax*4],1
 inc DWORD PTR [live_pages]
 shl eax,12
 clc
 ret
no_page:
 stc
 ret
map_page:
 pushad
 mov ecx,[map_calls]
 cmp ecx,[fail_map]
 je map_failed
 inc DWORD PTR [map_calls]
 test eax,4095
 jnz fail
 sub eax,COMP_BASE
 shr eax,12
 cmp eax,TABLE_PAGES
 jae fail
 cmp DWORD PTR [va_table+eax*4],0
 jne map_failed
 mov [va_table+eax*4],edx
 inc DWORD PTR [map_pages]
 popad
 clc
 ret
map_failed:
 popad
 stc
 ret
unmap_page:
 push eax
 test eax,4095
 jnz fail
 sub eax,COMP_BASE
 shr eax,12
 cmp eax,TABLE_PAGES
 jae fail
 mov edx,[va_table+eax*4]
 test edx,edx
 jz fail
 mov DWORD PTR [va_table+eax*4],0
 dec DWORD PTR [map_pages]
 pop eax
 clc
 ret
free_page:
 push eax
 test eax,4095
 jnz fail
 shr eax,12
 cmp eax,MAX_PAGES
 ja fail
 cmp DWORD PTR [page_table+eax*4],1
 jne fail
 mov DWORD PTR [page_table+eax*4],0
 dec DWORD PTR [live_pages]
 pop eax
 clc
 ret
comp_boot_begin:
 inc DWORD PTR [boot_calls]
 ret
debug_string:
 ret

.data
.balign 4
invalid:
.long 0,600, 798,600, 801,600, 1922,1080, 800,599, 1920,1081, 800,0xffffffff, 0xffffffff,600
profiles:
.long 1024,768,1572864,40960,69632
.long 1280,720,1843200,49152,90112
.long 1920,1080,4149248,73728,131072
profiles_end:
failure_points:
.long 0,234,235,469,470,470+FIXED_PAGES, TOTAL_PAGES-FRAME_PAGES, TOTAL_PAGES-1
failure_points_end:
case_no: .long 0
gfx_base: .long 0xe0000000
gfx_width: .long 800
gfx_height: .long 600
gfx_pitch: .long 1632
comp_ok: .byte 0
comp_error: .byte 0
.balign 4
alloc_calls: .long 0
map_calls: .long 0
live_pages: .long 0
map_pages: .long 0
boot_calls: .long 0
fail_alloc: .long -1
fail_map: .long -1
.bss
.balign 4
page_table: .zero (MAX_PAGES+1)*4
va_table: .zero TABLE_PAGES*4
