; NTSC Atari 2600 Mandelbrot: 32 x 40 playfield pixels, 4 KB ROM, 128 B RAM.
; Compute 32 x 20 Q3.5 samples and display them forward and backward.
; Only bounded work runs per frame; the picture appears progressively.
.setcpu "6502"

VSYNC   = $00
VBLANK  = $01
WSYNC   = $02
COLUPF  = $08
COLUBK  = $09
CTRLPF  = $0a
PF0     = $0d
PF1     = $0e
PF2     = $0f
TIMINT  = $0285
TIM64T  = $0296

WIDTH      = 32
ROWS       = 20
MAX_ITER   = 32
ESCAPE_Q35 = 128             ; 4.0 in Q3.5

.segment "ZEROPAGE"
col:         .res 1
row:         .res 1
complete:    .res 1
budget:      .res 1
zx:          .res 1
zy:          .res 1
cre:         .res 1
cim:         .res 1
iter:        .res 1
x2lo:        .res 1
x2hi:        .res 1
y2lo:        .res 1
y2hi:        .res 1
s2lo:        .res 1
s2hi:        .res 1
tlo:         .res 1
thi:         .res 1
newx:        .res 1
bitmask:     .res 1

; Five TIA bytes per row. Left PF0 and the final four right PF2 bits are blank,
; leaving a contiguous 32-pixel image centered in the 40-pixel playfield.
left_pf1:    .res ROWS
left_pf2:    .res ROWS
right_pf0:   .res ROWS
right_pf1:   .res ROWS
right_pf2:   .res ROWS

.segment "CODE"
reset:
    sei
    cld
    ldx #$ff
    txs
    lda #0
    ldx #118                ; 19 variables + 100 image bytes
clear_ram:
    sta $80,x
    dex
    bpl clear_ram
    sta PF0
    sta PF1
    sta PF2
    sta CTRLPF              ; Repeat playfield order on the right
    lda #$84                ; blue background, NTSC palette
    sta COLUBK
    lda #$00                ; black Mandelbrot silhouette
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
    lda #42                 ; underflow after 43 x 64 cycles; 37 lines
    sta TIM64T

    lda complete
    bne wait_vblank
    lda #4                  ; bounded work, safely within vertical blank
    sta budget
compute:
    jsr mandel_step
    dec budget
    bne compute
wait_vblank:
    lda TIMINT              ; bit 7 stays set after timer underflow
    bpl wait_vblank
    sta WSYNC
    lda #0
    sta VBLANK

    ldx #35                 ; initial blank line plus 35 = 36
top_margin:
    sta WSYNC
    dex
    bne top_margin

    ldx #0
top_row:
    ldy #3                  ; each sampled row is three scanlines high
top_line:
    sta WSYNC
    lda #0
    sta PF0
    lda left_pf1,x
    sta PF1
    lda left_pf2,x
    sta PF2
    .repeat 5
        nop
    .endrepeat
    lda right_pf0,x
    sta PF0
    lda right_pf1,x
    sta PF1
    lda right_pf2,x
    sta PF2
    dey
    bne top_line
    inx
    cpx #ROWS
    bne top_row

    ldx #ROWS-1
bottom_row:
    ldy #3
bottom_line:
    sta WSYNC
    lda #0
    sta PF0
    lda left_pf1,x
    sta PF1
    lda left_pf2,x
    sta PF2
    .repeat 5
        nop
    .endrepeat
    lda right_pf0,x
    sta PF0
    lda right_pf1,x
    sta PF1
    lda right_pf2,x
    sta PF2
    dey
    bne bottom_line
    dex
    bpl bottom_row

    sta WSYNC              ; let the final right half finish drawing
    lda #0
    sta PF0
    sta PF1
    sta PF2
    ldx #35                 ; first blank line above plus these = 36
bottom_margin:
    sta WSYNC
    dex
    bne bottom_margin

    lda #2
    sta VBLANK
    lda #34                 ; underflow after 35 x 64 cycles; 30 lines
    sta TIM64T
wait_overscan:
    lda TIMINT
    bpl wait_overscan
    sta WSYNC
    jmp frame

; One fixed-point iteration for the current sample. The caller may stop
; after any call, preserving zx, zy and iter for the following frame.
mandel_step:
    lda complete
    beq :+
    rts
:
    ldx col
    lda cre_table,x
    sta cre
    ldx row
    lda cim_table,x
    sta cim

    lda zx
    jsr square_a
    sta x2lo
    stx x2hi
    lda zy
    jsr square_a
    sta y2lo
    stx y2hi

    clc
    lda x2lo
    adc y2lo
    sta tlo
    lda x2hi
    adc y2hi
    bne escaped
    lda tlo
    cmp #ESCAPE_Q35+1
    bcs escaped

    clc
    lda zx
    adc zy
    bvs escaped             ; x+y is outside signed byte range
    jsr square_a
    sta s2lo
    stx s2hi

    sec
    lda x2lo
    sbc y2lo
    sta tlo
    lda x2hi
    sbc y2hi
    sta thi
    lda cre
    jsr add_signed_to_t
    jsr byte_from_t
    bcs escaped
    sta newx

    sec
    lda s2lo
    sbc x2lo
    sta tlo
    lda s2hi
    sbc x2hi
    sta thi
    sec
    lda tlo
    sbc y2lo
    sta tlo
    lda thi
    sbc y2hi
    sta thi
    lda cim
    jsr add_signed_to_t
    jsr byte_from_t
    bcs escaped
    sta zy
    lda newx
    sta zx

    inc iter
    lda iter
    cmp #MAX_ITER
    bne step_done
    jsr plot_inside
escaped:
    jsr next_pixel
step_done:
    rts

square_a:
    tax
    lda square_hi,x
    sta thi
    lda square_lo,x
    ldx thi
    rts

; Add signed A to signed 16-bit t, leaving its low byte in tlo.
add_signed_to_t:
    tax
    clc
    adc tlo
    sta tlo
    txa
    bmi add_negative
    lda thi
    adc #0
    sta thi
    rts
add_negative:
    lda thi
    adc #$ff
    sta thi
    rts

; Carry clear iff t fits in a signed byte. Return that byte in A.
byte_from_t:
    lda thi
    beq positive_byte
    cmp #$ff
    bne out_of_range
    lda tlo
    bmi in_range
    bpl out_of_range
positive_byte:
    lda tlo
    bmi out_of_range
in_range:
    clc
    lda tlo
    rts
out_of_range:
    sec
    rts

plot_inside:
    lda col
    cmp #8
    bcc plot_left_pf1
    cmp #16
    bcc plot_left_pf2
    cmp #20
    bcc plot_right_pf0
    cmp #28
    bcc plot_right_pf1
    sec
    sbc #28
    tay
    lda forward_bits,y
    sta bitmask
    ldy row
    lda right_pf2,y
    ora bitmask
    sta right_pf2,y
    rts
plot_left_pf1:
    tay
    lda reverse_bits,y
    sta bitmask
    ldy row
    lda left_pf1,y
    ora bitmask
    sta left_pf1,y
    rts
plot_left_pf2:
    sec
    sbc #8
    tay
    lda forward_bits,y
    sta bitmask
    ldy row
    lda left_pf2,y
    ora bitmask
    sta left_pf2,y
    rts
plot_right_pf0:
    sec
    sbc #16
    tay
    lda pf0_bits,y
    sta bitmask
    ldy row
    lda right_pf0,y
    ora bitmask
    sta right_pf0,y
    rts
plot_right_pf1:
    sec
    sbc #20
    tay
    lda reverse_bits,y
    sta bitmask
    ldy row
    lda right_pf1,y
    ora bitmask
    sta right_pf1,y
    rts

next_pixel:
    lda #0
    sta zx
    sta zy
    sta iter
    inc col
    lda col
    cmp #WIDTH
    bne next_done
    lda #0
    sta col
    inc row
    lda row
    cmp #ROWS
    bne next_done
    lda #1
    sta complete
next_done:
    rts

.segment "RODATA"
reverse_bits:
    .byte $80,$40,$20,$10,$08,$04,$02,$01
forward_bits:
    .byte $01,$02,$04,$08,$10,$20,$40,$80
pf0_bits:
    .byte $10,$20,$40,$80
    .align 256
.include "tables.inc"
    .assert <square_lo = 0, error, "square_lo must be page aligned"
    .assert <square_hi = 0, error, "square_hi must be page aligned"

.segment "VECTORS"
    .word reset, reset, reset
