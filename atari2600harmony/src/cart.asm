; CDFJ+ 32 KB Harmony cartridge. 6507 maintains a fixed 262-line NTSC frame;
; ARM computes pixels in bounded batches into five cart RAM data streams.
    processor 6502

VSYNC = $00
VBLANK = $01
WSYNC = $02
COLUPF = $08
COLUBK = $09
CTRLPF = $0a
PF0 = $0d
PF1 = $0e
PF2 = $0f
SWCHA = $0280
SWCHB = $0282
INTIM = $0284
TIM64T = $0296
INPT4 = $3c
DSWRITE = $1ff0
DSPTR = $1ff1
SETMODE = $1ff2
CALLFN = $1ff3
DS0DATA = 200
DS1DATA = 201
DS2DATA = 202
DS3DATA = 203
DS4DATA = 204
C_STACK = $40001fdc

    seg CODE
    org $0000
    incbin "driver/cdfjplus48_p1.bin"
    byte $a2
    incbin "driver/cdfjplus48_p2.bin"
    byte $a0
    incbin "driver/cdfjplus48_p3.bin"
    byte 200
    incbin "driver/cdfjplus48_p4.bin"

    org $0800
    rorg $f000
reset:
    sei
    cld
    ldx #$ff
    txs
    lda #0
    sta VSYNC
    sta VBLANK
    sta PF0
    sta PF1
    sta PF2
    sta CTRLPF
    sta DSPTR
    sta DSPTR
    sta SETMODE
    sta DSWRITE
    lda #$ff
    sta CALLFN              ; ARM initialization
    lda #$84
    sta COLUBK
    lda #$0e
    sta COLUPF

frame:
    lda #2
    sta VSYNC
    sta VBLANK
    sta WSYNC
    sta WSYNC
    sta WSYNC
    lda #0
    sta VSYNC
    lda #42                 ; 37 vertical blank lines
    sta TIM64T
    lda #0
    sta DSPTR
    sta DSPTR
    lda #1
    sta DSWRITE
    lda #$ff
    sta CALLFN              ; ARM prepares fetchers and eight pixels
wait_vblank:
    lda INTIM
    bpl wait_vblank
    sta WSYNC
    lda #0
    sta VBLANK

    ldx #192
visible:
    sta WSYNC
    lda #0
    sta PF0
    lda #DS0DATA
    sta PF1
    lda #DS1DATA
    sta PF2
    ; Fast fetch loads take two cycles versus the four-cycle indexed loads
    ; used by the original 4 KB kernel. Keep the right-half PF2 write past
    ; the end of the left PF2 region, or it overwrites columns 12-19.
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda #DS2DATA
    sta PF0
    lda #DS3DATA
    sta PF1
    lda #DS4DATA
    sta PF2
    dex
    bne visible
    sta WSYNC
    lda #0
    sta PF0
    sta PF1
    sta PF2

    lda #2
    sta VBLANK
    lda #33                 ; 29 overscan lines (192 image + one drain line)
    sta TIM64T
    lda #0
    sta DSPTR
    sta DSPTR
    lda #2
    sta DSWRITE
    lda SWCHA
    sta DSWRITE
    lda SWCHB
    sta DSWRITE
    lda INPT4
    sta DSWRITE
    lda #$ff
    sta CALLFN              ; ARM reads input and renders eight pixels
wait_overscan:
    lda INTIM
    bpl wait_overscan
    sta WSYNC
    jmp frame

    org $17f0
    rorg $fff0
    byte 0,0,0,0
    long C_STACK
    long C_CODE+1
    word reset
    word reset

    org $1800
    rorg $1800
C_CODE:
    incbin "build/arm.bin"
    if * > $8000
        err
    endif
    org $7fff
    byte $ff
