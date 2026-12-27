; Owned file dialog window. Only its owner is blocked while it is open.
; The helper app handles all file I/O and controls in Ring 3.
SAVE_WINDOW362 equ 24
SAVE_EVENT362 equ 0x53415646
SAVE_OPEN362 equ 6
FILE_OPEN363 equ 7
FOLDER_OPEN366 equ 8
APP_DIALOG379 equ 9
APP_INPUT379 equ 25
APP_OPTIONS380 equ 57

save_dialog_open362:
 push edx
 mov edx,[eax+PN_MODE]
 call file_dialog_open364
 pop edx
 ret

; EDX contains the file dialog mode, EBP is the owner slot.
file_dialog_open364:
 pushad
 cmp dword [save_child362],0
 jne .done
 mov esi,save_title362
 cmp edx,APP_DIALOG379
 je .app
 cmp edx,APP_INPUT379
 je .app
 cmp edx,APP_OPTIONS380
 je .app
 cmp edx,FILE_OPEN363
 je .open_file
 cmp edx,FOLDER_OPEN366
 jne .position
 mov esi,folder_title366
 jmp .position
.open_file:
 mov esi,open_title363
 jmp .position
.app:
 mov esi,app_title379
.position:
 push edx
 mov eax,ebp
 call wm_get
 pop ecx
 jc .failed
 mov eax,[edi+WM_X]
 mov ebx,[edi+WM_Y]
 add eax,20
 add ebx,30
 mov edx,424
 cmp ecx,APP_INPUT379
 je .input
 cmp ecx,APP_OPTIONS380
 je .options
 cmp ecx,APP_DIALOG379
 je .question
 mov ecx,440
 jmp .dimensions
.input:
 mov ecx,416
 mov edx,160
 jmp .dimensions
.options:
 mov ecx,416
 mov edx,232
 jmp .dimensions
.question:
 mov ecx,248
 mov edx,136
.dimensions:
 mov edi,[comp_width259]
 sub edi,ecx
 jc .failed
 cmp eax,edi
 jbe .clamp_y
 mov eax,edi
.clamp_y:
 mov edi,[comp_work_h352]
 sub edi,edx
 jc .failed
 cmp ebx,edi
 jbe .create
 mov ebx,edi
.create:
 call wm_create
 jc .failed
 mov [save_owner362],ebp
 mov [save_child362],eax
 mov byte [sm_window_kind155+eax-1],SAVE_WINDOW362
 mov ecx,ebp
 mov ebp,eax
 xor eax,eax
 xor edx,edx
 call panel_call159
 test eax,eax
 jnz .dirty
 mov eax,ebp
 call wm_destroy
.dirty:
 mov byte [comp_dirty],1
 jmp .done
.failed:
 mov [save_notify362],ebp
.done: popad
 ret

; WM_DESTROY calls this before releasing a window from the window table.
save_dialog_teardown362:
 pushad
 cmp eax,[save_owner362]
 jne .child
 mov dword [save_owner362],0
 mov dword [save_notify362],0
 mov eax,[save_child362]
 test eax,eax
 jz .done
 call wm_destroy
 jmp .done
.child:
 cmp eax,[save_child362]
 jne .other
 mov dword [save_child362],0
 xor edx,edx
 xchg edx,[save_owner362]
 mov [save_notify362],edx
 cmp [wm_focus],eax
 jne .done
 mov eax,edx
 call sh_visible
 jc .done
 call wm_raise
 jmp .done
.other:
 cmp eax,[save_notify362]
 jne .done
 mov dword [save_notify362],0
.done: popad
 ret

; Defer the result until the child and its presentation packet are released.
save_dialog_notify362:
 pushad
 xor ebp,ebp
 xchg ebp,[save_notify362]
 test ebp,ebp
 jz .done
 mov eax,ebp
 call wm_get
 jc .done
 call ed_is158
 jc .panel
 mov eax,12
 xor ecx,ecx
 xor edx,edx
 call ed_call158
 call ed_changed158
 jmp .done
.panel:
 mov eax,6
 xor ecx,ecx
 mov edx,SAVE_EVENT362
 call panel_call159
 call panel_changed159
.done: popad
 ret

save_owner362 dd 0
save_child362 dd 0
save_notify362 dd 0
save_title362 db 'Save File',0
open_title363 db 'Open File',0
folder_title366 db 'Select Folder',0
app_title379 db 'Dialog',0
