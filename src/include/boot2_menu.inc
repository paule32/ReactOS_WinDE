; ---------------------------------------------------------------------------
; \file  boot2.asm
; \note  (c) 2025 by Jens Kallup - paule32
;        all rights reserved.
; ---------------------------------------------------------------------------
; Original menu from supplied boot2.asm; Stage 30 integration.
; Assembled inside loader.asm at ORG 0x8000 (CS=DS=0).
; Storage, VBE, E820, A20 and protected-mode transition remain in loader.asm.

%define SCREEN_COLS 80
%define SCREEN_ROWS 25
%define VIDSEG      0xB800

%macro PRINT_AT 2
    mov di, (%1*80 + 6)*2
    mov si, %2
    mov bl, 0x20
    call print_base_str
%endmacro

boot_menu:
    ; Textmode 03h
    mov ax, 0x0003
    int 0x10
    push cs
    pop ds
    mov ah, 1
    mov cx, 0x2607
    int 0x10
    call boot_menu_draw
    jmp main_bootmenu_loop

boot_menu_draw:
    push cs
    pop ds
    cld
    ; Hintergrund pattern füllen
    mov al, 0xb1                ; pattern char
    mov ah, 0x1F               ; attr: white on blue (Beispiel)
    call ui_fill_bg

    mov ax, 0xB800
    mov es, ax

    ; menu bar
    mov di, (0*80 + 0) * 2
    mov ax, 0x07DB
    mov cx, 80
.drawMenu:
    stosw
    loop .drawMenu
    ; status
    mov di, (24*80 + 0) * 2
    mov ax, 0x07DB
    mov cx, 80
.drawStatus:
    stosw
    loop .drawStatus


    ; top
    mov di, (5*80 + 10) * 2
    mov ax, 0x1ECD
    mov cx, 60
.draw1:
    stosw
    loop .draw1

    ; bottom
    mov di, (15*80 + 10) * 2
    mov ax, 0x1ECD
    mov cx, 60
.draw2:
    stosw
    loop .draw2

    ; left
    mov di, (6*80 + 10) * 2
    mov ax, 0x1EBA       ; AX = attr+char (AH=Attr, AL=Char)
    mov cx, 9            ; counter
.draw3:
    stosw                ; schreibt an ES:DI und DI += 2
    add di, 160-2        ; nächste Zeile gleiche Spalte: +160 Bytes (80*2)
    loop .draw3

    ; right
    mov di, (6*80 + 69) * 2
    mov ax, 0x1EBA       ; AX = attr+char (AH=Attr, AL=Char)
    mov cx, 9            ; counter
.draw4:
    stosw                ; schreibt an ES:DI und DI += 2
    add di, 160-2        ; nächste Zeile gleiche Spalte: +160 Bytes (80*2)
    loop .draw4

    ; links oben (Ecke)
    mov di, (5*80 + 10)*2   ; y=5, x=10
    mov ax, 0x1EC9
    mov [es:di], ax

    ; links unten (Ecke)
    mov di, (15*80 + 10)*2   ; y=15, x=10
    mov ax, 0x1EC8
    mov [es:di], ax

    ; rechts unten (Ecke)
    mov di, (15*80 + 69)*2   ; y=15, x=69
    mov ax, 0x1EBC
    mov [es:di], ax

    ; rechts oben (Ecke)
    mov di, (5*80 + 69)*2    ; y=5, x=10
    mov ax, 0x1EBB
    mov [es:di], ax

    ; hintergrund - innen
    mov ax, 0xB800
    mov es, ax
    cld
    mov di, (6*80 + 11)*2   ; Start: y=6, x=11
    mov ax, 0x1F20          ; ' ' (0x20) mit Attr 0x1F
    mov bx, 9               ; 9 Zeilen
.row:
        mov cx, 58          ; 58 Zeichen pro Zeile
        rep stosw           ; füllt eine Zeile
        add di, 160 - 58*2  ; nächste Zeile: +160 bytes minus bereits geschriebene 58 bytes
        dec bx
        jnz .row

    ; dbase (mitte)
    mov di, (5*80 + 29)*2   ; y=15, x=69
    mov ax, 0x1EBC
    mov [es:di], ax
    ; ----
    mov di, (5*80 + 50)*2   ; y=15, x=69
    mov ax, 0x1EBC
    mov [es:di], ax
    ;
    mov di, (4*80 + 29)*2   ; y=15, x=69
    mov ax, 0x1EBA
    mov [es:di], ax
    ; ----
    mov di, (4*80 + 50)*2   ; y=15, x=69
    mov ax, 0x1EBA
    mov [es:di], ax
    ;

    ; dbase logo
    push cs
    pop ds
    mov ax, 0xB800
    mov es, ax
    mov di, (4*80 + 30)*2   ; y=6, x=11
    mov ah, 0x1F
    mov si, msgDBASE
    cld
.loop:
    lodsb
    test al, al
    jz .endeDBstr
    stosw
    jmp .loop
.endeDBstr:

    ; linke Ecke
    mov di, (3*80 + 29)*2   ; y=15, x=69
    mov ax, 0x1EC9
    mov [es:di], ax

    ; rechte Ecke
    mov di, (3*80 + 50)*2   ; y=15, x=69
    mov ax, 0x1EBB
    mov [es:di], ax

    ; balken-mitte (oben)
    ; top
    mov di, (3*80 + 30) * 2
    mov ax, 0x1ECD
    mov cx, 20
.draw5:
    stosw
    loop .draw5

    ; text unten
    push cs
    pop ds
    mov ax, 0xB800
    mov es, ax
    mov di, (15*80 + 22)*2   ; y=6, x=11
    mov ah, 0x1F
    mov si, msgDBASEenv
    cld
.loop2:
    lodsb
    test al, al
    jz .endeDBstr2
    stosw
    jmp .loop2
.endeDBstr2:

    ; balken-mitte unten (unten)
    mov di, (16*80 + 21) * 2
    mov ax, 0x1ECD
    mov cx, 36
.draw51:
    stosw
    loop .draw51
    ; balken-mitte unten (oben)
    mov di, (14*80 + 21) * 2
    mov ax, 0x1ECD
    mov cx, 36
.draw52:
    stosw
    loop .draw52

    ; SHARE WARE text
    PRINT_AT 18, share1
    PRINT_AT 19, share2
    PRINT_AT 20, share3
    PRINT_AT 21, share4
    PRINT_AT 22, share5

    call ui_draw_texte
    call ui_highlight_current
    ret

; ------------------------------------
; BIOS RTC Zeit lesen
; INT 1Ah / AH=02h
; ------------------------------------
get_rtc_time:
    mov ah, 0x02
    int 0x1A
    jc .error

    ; Rückgabewerte (BCD!)
    ; CH = Stunden
    ; CL = Minuten
    ; DH = Sekunden
    ret

.error:
    ret

; AL = BCD → zwei ASCII-Zeichen
bcd_to_ascii:
    push ax
    mov ah, al
    shr ah, 4          ; Zehner
    and al, 0x0F       ; Einer
    add ah, '0'
    add al, '0'
    pop ax
    ret
; Input : AL = BCD (z.B. 0x59)
; Output: AL = ASCII Zehner ('0'..'5')
;         AH = ASCII Einer  ('0'..'9')
bcd_to_2ascii:
    mov ah, al
    and ah, 0x0F      ; Einer
    shr al, 4         ; Zehner
    add al, '0'
    add ah, '0'
    ret

show_time:
    pushad
    push ds
    push es
    mov ah, 0x02
    clc
    int 0x1A
    jc .done
    cld

    mov ax, 0xB800
    mov es, ax
    mov di, (0*80 + 71)*2
    mov bl, 0x70

    ; Stunden (CH)
    mov al, ch
    call bcd_to_2ascii
    mov dl, ah          ; Einer sichern
    mov ah, bl
    stosw               ; Zehner
    mov al, dl
    stosw               ; Einer

    ; :
    mov al, ':'
    mov ah, bl
    stosw

    ; Minuten (CL)
    mov al, cl
    call bcd_to_2ascii
    mov dl, ah
    mov ah, bl
    stosw
    mov al, dl
    stosw

    ; :
    mov al, ':'
    mov ah, bl
    stosw

    ; Sekunden (DH)
    mov al, dh
    call bcd_to_2ascii
    mov dl, ah
    mov ah, bl
    stosw
    mov al, dl
    stosw

.done:
    pop es
    pop ds
    popad
    ret

ui_draw_texte:
    call ui_text_init
    mov bl, 0x1F
    call ui_draw_options_A
    ;
    call ui_text_init
    mov bl, 0x1F
    call ui_draw_options_B
    ;
    call ui_text_init
    mov bl, 0x1F
    call ui_draw_options_C
    ;
    call ui_text_init
    mov bl, 0x1F
    call ui_draw_options_D

    ; spacer line
    mov di, (10*80 + 14) * 2
    mov ax, 0x1E00 | '-'
    mov cx, 52
.draw1:
    stosw
    loop .draw1

    ret

ui_text_init:
    push cs
    pop  ds
    mov  ax, 0xB800
    mov  es, ax
    cld
    ret

; ------------------------------------------------------------
;   DI = Zielposition im Textspeicher (Wortoffset)
;   SI = String (0-terminiert)
;   AH = Attribut
; ------------------------------------------------------------
ui_puts_at:
.next:
    lodsb
    or   al, al
    jz   .done
    stosw
    jmp  short .next
.done:
    ret

ui_draw_options_A:
    mov  di, (7*80 + 16)*2
    mov  ah, bl
    mov  si, msgDBASEtextmode80x25
    jmp  ui_puts_at
    ret

ui_draw_options_B:
    cmp byte [boot_graphics220],0
    jne .enabled
    mov bl,0x18
.enabled:
    mov  di, (9*80 + 16)*2
    mov  ah, bl
    mov  si, msgDBASEvesa800x600
    jmp  ui_puts_at
    ret

ui_draw_options_C:
    cmp byte [boot_graphics220],0
    jne .enabled
    mov bl,0x18
.enabled:
    mov  di, (11*80 + 16)*2
    mov  ah, bl
    mov  si, msgSTARTvesaC64
    jmp  ui_puts_at
    ret

ui_draw_options_D:
    cmp byte [boot_graphics220],0
    jne .enabled
    mov bl,0x18
.enabled:
    mov  di, (12*80 + 16)*2
    mov  ah, bl
    mov  si, msgSTARTvesaAmiga
    jmp  ui_puts_at
    ret

print_base_str:
    push cs
    pop ds
    mov ax, 0xB800
    mov es, ax
    mov ah, bl
    cld
.loop:
    lodsb
    test al, al
    jz .endeDBstr
    stosw
    jmp .loop
.endeDBstr:
    ret

; ------------------------------------------------------------
; UI: Fill screen with char in AL and attr in AH
; ------------------------------------------------------------
ui_fill_bg:
    push ax
    push bx
    push cx
    push di
    mov bx, VIDSEG
    mov es, bx
    xor di, di
    mov cx, SCREEN_COLS*SCREEN_ROWS
.fill:
    stosw
    loop .fill
    pop di
    pop cx
    pop bx
    pop ax
    ret

; ------------------------------------------------------------
; BIOS Keyboard Loop:
; - wartet auf Taste
; - reagiert auf UP / DOWN / ENTER
; ------------------------------------------------------------
main_bootmenu_loop:
    call show_time

    ; Check ob Taste verfügbar (ZF=1 => keine Taste)
    mov ah, 0x01
    int 0x16
    jnz .read_key
    sti
    hlt
    jmp main_bootmenu_loop

.read_key:
    ; Taste lesen: AH=bios scancode, AL=ascii (bei Pfeiltasten AL=0 oder 0xE0)
    mov ah, 0x00
    int 0x16

    ; Direct choice 1..4 retained from Stage 30 Fix 10.
    cmp al, '1'
    jb .scan
    cmp al, '4'
    ja .scan
    sub al, '0'
    cmp al,1
    je .direct_ok
    cmp byte [boot_graphics220],0
    je main_bootmenu_loop
.direct_ok:
    mov [menuFlag], al
    jmp on_enter
.scan:
    ; ENTER?
    cmp ah, 0x1C
    je  on_enter

    ; UP?
    cmp ah, 0x48
    je  on_up

    ; DOWN?
    cmp ah, 0x50
    je  on_down

    jmp main_bootmenu_loop

on_up:
    cmp byte [boot_graphics220],0
    je on_text_only220
    call ui_draw_texte
    mov ah, [menuFlag]

    cmp ah, 1
    je .print_optionB1

    cmp ah, 2
    je .print_optionB2

    cmp ah, 3
    je .print_optionB3

    cmp ah, 4
    je .print_optionB4

    cmp ah, 5
    je .print_optionB1

    jmp main_bootmenu_loop

.print_optionB1:
.print_optionB5:
    mov bl, 0x2F
    call ui_draw_options_D
    mov ah, 4
    mov [menuFlag], ah
    jmp main_bootmenu_loop

.print_optionB4:
    mov bl, 0x2F
    call ui_draw_options_C
    mov ah, 3
    mov [menuFlag], ah
    jmp main_bootmenu_loop

.print_optionB3:
    mov bl, 0x2F
    call ui_draw_options_B
    mov ah, 2
    mov [menuFlag], ah
    jmp main_bootmenu_loop

.print_optionB2:
    mov bl, 0x2F
    call ui_draw_options_A
    mov ah, 1
    mov [menuFlag], ah
    jmp main_bootmenu_loop

on_down:
    cmp byte [boot_graphics220],0
    je on_text_only220
    call ui_draw_texte
    mov ah, [menuFlag]

    cmp ah, 5
    je .print_optionAdown0

    cmp ah, 1
    je .print_optionAdown1

    cmp ah, 2
    je .print_optionAdown2

    cmp ah, 3
    je .print_optionAdown3

    cmp ah, 4
    je .print_optionAdown4
    jmp main_bootmenu_loop


.print_optionAdown0:
    mov bl, 0x2F
    call ui_draw_options_A
    mov ah, 1
    mov [menuFlag], ah
    jmp main_bootmenu_loop

.print_optionAdown1:
    mov bl, 0x2F
    call ui_draw_options_B
    mov ah, 2
    mov [menuFlag], ah
    jmp main_bootmenu_loop

.print_optionAdown2:
    mov bl, 0x2F
    call ui_draw_options_C
    mov ah, 3
    mov [menuFlag], ah
    jmp main_bootmenu_loop

.print_optionAdown3:
    mov bl, 0x2F
    call ui_draw_options_D
    mov ah, 4
    mov [menuFlag], ah
    jmp main_bootmenu_loop

.print_optionAdown4:
    mov bl, 0x2F
    call ui_draw_options_A
    mov ah, 1
    mov [menuFlag], ah
    jmp main_bootmenu_loop

on_text_only220:
    mov byte [menuFlag],1
    call ui_draw_texte
    call ui_highlight_current
    jmp main_bootmenu_loop

on_enter:
    cmp byte [boot_graphics220],0
    je text_mode
    mov ah, [menuFlag]
    cmp ah, 1
    je text_mode

    cmp ah, 2
    je desktop_mode

    cmp ah, 3
    je c64_mode

    cmp ah, 4
    je amiga_mode

    jmp main_bootmenu_loop

; Highlight current choice after a full screen redraw (initial entry / VESA error).
ui_highlight_current:
    cmp byte [boot_graphics220],0
    jne .available
    mov byte [menuFlag],1
.available:
    call ui_text_init
    mov bl, 0x2F
    mov al, [menuFlag]
    cmp al, 1
    je ui_draw_options_A
    cmp al, 2
    je ui_draw_options_B
    cmp al, 3
    je ui_draw_options_C
    cmp al, 4
    je ui_draw_options_D
    ret

msgDBASEtextmode80x25:  db " Start dBase 2026 Text-Mode 80x25        ... ", 0
msgDBASEvesa800x600:    db " Start dBase 2026 Graphics-Mode  800x600 ... ", 0

msgSTARTvesaC64:        db " Start Commodore C-64      Simulator     ... ", 0
msgSTARTvesaAmiga:      db " Start Commodore AMIGA 500 Simulator     ... ", 0
; ------------------------------------------------------------
msgDBASE:               db " -=< dBASE 2026 >=- ",0
msgDBASEenv:            db " Choose your Favorite Environment ", 0

share1: db "  ____  _   _    _    ____  _____      _    _    _    ____  _____  ", 0
share2: db " / ___|| | | |  / \  |  _ \| ____|    | |  | |  / \  |  _ \| ____| ", 0
share3: db " \___ \| |_| | / _ \ | |_) |  _|      | |/\| | / _ \ | |_) |  _|   ", 0
share4: db "  ___) |  _  |/ ___ \|  _ <| |___     |  /\  |/ ___ \|  _ <| |___  ", 0
share5: db " |____/|_| |_/_/   \_\_| \_\_____|    |_|  |_/_/   \_\_| \_\_____| ", 0

; First option highlighted, matching the reference screenshot and Fix 10.
menuFlag db 1
