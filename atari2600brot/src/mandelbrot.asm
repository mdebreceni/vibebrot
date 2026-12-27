; NTSC Atari 2600 Mandelbrot: 32 x 38 playfield pixels, 4 KB ROM, 128 B RAM.
; Compute 32 x 19 Q3.5 samples and display them forward and backward.
; Only bounded work runs per frame; the picture appears progressively.
.setcpu "6502"

VSYNC   = $00
VBLANK  = $01
WSYNC   = $02
NUSIZ0  = $04
COLUP0  = $06
COLUPF  = $08
COLUBK  = $09
CTRLPF  = $0a
REFP0   = $0b
PF0     = $0d
PF1     = $0e
PF2     = $0f
RESP0   = $10
GRP0    = $1b
HMP0    = $20
VDELP0  = $25
HMOVE   = $2a
INPT4   = $3c
SWCHA   = $0280
SWACNT  = $0281
SWCHB   = $0282
TIMINT  = $0285
TIM64T  = $0296

WIDTH      = 32
ROWS       = 19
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
target:      .res 1
zoom_level:  .res 1
center_x:    .res 1
move_delay:  .res 1
fire_latch:  .res 1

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
    ldx #118                ; 24 variables + 95 image bytes
clear_ram:
    sta $80,x
    dex
    bpl clear_ram
    sta PF0
    sta PF1
    sta PF2
    sta CTRLPF              ; Repeat playfield order on the right
    sta NUSIZ0
    sta REFP0
    sta GRP0
    sta HMP0
    sta VDELP0
    sta SWACNT              ; joystick directions are inputs
    lda #16
    sta target
    lda #$f0                ; initial horizontal center = -0.5 in Q3.5
    sta center_x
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

    jsr handle_input
    ldx zoom_level
    lda cursor_colors,x
    sta COLUP0
    lda target
    asl
    asl
    clc
    adc #18                 ; center of playfield pixel: 16 + 4*x + 2
    jsr position_target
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

    ldx #38                 ; initial blank line plus 38 = 39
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
    cpx #ROWS-1
    bne top_row

    ; Row 18 is used on both sides of the real axis. Player 0 is visible
    ; only on these six scanlines, as a bright centerline target.
    ldy #6
center_line:
    sta WSYNC
    lda #$80               ; one player pixel, enabled on the centerline
    sta GRP0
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
    bne center_line

    ldx #ROWS-2
bottom_row:
    ldy #3
bottom_line:
    sta WSYNC
    lda #0                 ; hide player before the first lower row
    sta GRP0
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
    ldx #38                 ; first blank line above plus these = 39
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

; Position an unmagnified player at the requested color-clock X coordinate.
; RESP0 supplies coarse placement; HMP0 and one blanked HMOVE supply the
; remaining single-clock adjustment. This runs during vertical blanking.
; Timing is adapted from Bumbershoot Software's pixel-exact placement method:
; https://bumbershootsoft.wordpress.com/2018/08/30/an-arbitrary-sprite-positioning-routine-for-the-atari-2600/
position_target:
    clc
    adc #46
    sec
    ldx #0                  ; indexed TIA stores keep RESP0 timing fixed
    sta WSYNC
position_coarse:
    sbc #15
    bcs position_coarse
    sta RESP0,x
    eor #$ff
    adc #$f9
    asl
    asl
    asl
    asl
    sta HMP0,x
    sta WSYNC
    sta HMOVE
    rts

; Joystick 0: left/right choose a centerline column; a new fire press zooms.
; Held movement repeats every six frames. Holding fire only zooms once.
handle_input:
    lda SWCHB
    and #1                  ; console Reset switch, active low
    bne check_fire
    jsr reset_view
    rts
check_fire:
    lda INPT4
    bmi fire_released
    lda fire_latch
    bne check_direction
    lda #1
    sta fire_latch
    lda zoom_level
    cmp #2
    bcs check_direction
    jsr zoom_in
    rts
fire_released:
    lda #0
    sta fire_latch

check_direction:
    lda SWCHA
    and #$40               ; player 0 left, active low
    beq want_left
    lda SWCHA
    and #$80               ; player 0 right, active low
    beq want_right
    lda #0
    sta move_delay
    rts
want_left:
    lda move_delay
    bne movement_wait
    lda target
    beq movement_done
    dec target
    jmp start_move_delay
want_right:
    lda move_delay
    bne movement_wait
    lda target
    cmp #WIDTH-1
    beq movement_done
    inc target
start_move_delay:
    lda #5
    sta move_delay
movement_done:
    rts
movement_wait:
    dec move_delay
    rts

zoom_in:
    ldx zoom_level
    lda zoom_base,x
    clc
    adc target
    tax
    lda xoffset_table,x
    clc
    adc center_x
    sta center_x
    inc zoom_level
    lda #16                 ; target starts at the center of the new view
    sta target
    jmp restart_render

reset_view:
    lda #0
    sta zoom_level
    sta fire_latch
    sta move_delay
    lda #16
    sta target
    lda #$f0
    sta center_x

restart_render:
    lda #0
    sta complete
    sta col
    sta row
    sta zx
    sta zy
    sta iter
    ldx #ROWS*5-1
clear_image:
    sta left_pf1,x
    dex
    bpl clear_image
    rts

; One fixed-point iteration for the current sample. The caller may stop
; after any call, preserving zx, zy and iter for the following frame.
mandel_step:
    lda complete
    beq :+
    rts
:
    ldx zoom_level
    lda zoom_base,x
    clc
    adc col
    tax
    lda xoffset_table,x
    clc
    adc center_x
    sta cre
    ldx zoom_level
    lda zoom_base,x
    clc
    adc row
    tax
    lda yoffset_table,x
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
zoom_base:
    .byte 0, 32, 64
cursor_colors:
    .byte $1e, $1e, $4e    ; yellow; red at maximum useful Q3.5 zoom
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
