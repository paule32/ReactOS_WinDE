; C64 screen code 1 = A, color RAM 1 = white.
* = $C000
    LDA #$01
    STA $0400
    STA $D800
    RTS
