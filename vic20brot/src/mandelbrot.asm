; VIC-20 Mandelbrot renderer for an unexpanded VIC-20.
;
; Uses signed Q3.5 fixed point. Runtime multiplication is replaced with a
; 256-entry square lookup table:
;   x' = x^2 - y^2 + cx
;   y' = 2xy + cy = (x+y)^2 - x^2 - y^2 + cy

.setcpu "6502"

SCREEN      = $1e00
BITMAP      = $2000
COLOR_RAM   = $9600
TEXT_COLOR  = $0286
RECT_X0     = $c000
RECT_Y0     = $c100
RECT_X1     = $c200
RECT_Y1     = $c300
GETIN       = $ffe4
BORDER      = $900f
BACKGROUND  = $900e
AUXILIARY   = $900e
VIC_COLOR   = $900f
VIC_CTRL1   = $d011
VIC_CTRL2   = $d016
VIC_MEM     = $9005
CUSTOM_MAP  = $1c00
CUSTOM_PATTERN_HI = CUSTOM_MAP + $80
CUSTOM_CHAR_RAM = $1800
CHROUT      = $ffd2
SETTIM      = $ffdb
RDTIM       = $ffde

WIDTH       = 22
HEIGHT      = 23
MAX_ITER    = 32
ESCAPE_Q35  = 128       ; 4.0 in Q3.5
PIXEL_CHAR  = $a0       ; reverse-space block in VIC-20 screen RAM

.segment "ZEROPAGE"
scrptr:     .res 2
colptr:     .res 2
zx:         .res 1
zy:         .res 1
cre:        .res 1
cim:        .res 1
col:        .res 1
row:        .res 1
iter:       .res 1
x2lo:       .res 1
x2hi:       .res 1
y2lo:       .res 1
y2hi:       .res 1
s2lo:       .res 1
s2hi:       .res 1
tlo:        .res 1
thi:        .res 1
newx:       .res 1
pixel_col:  .res 1
timer_hi:   .res 1
timer_mid:  .res 1
timer_lo:   .res 1
dec_index:  .res 1
dec_digit:  .res 1
dec_started:.res 1
.ifdef QUADRANT_MODE
quadmask:   .res 1
.ifdef CUSTOM_4X4_MONO
quadmask_hi:.res 1
tile4_xbase:.res 1
tile4_ybase:.res 1
.endif
quadbit:    .res 1
quad_color: .res 1
.ifdef CUSTOM_MODE
custom_dst: .res 2
custom_top: .res 1
custom_bottom: .res 1
custom_mask: .res 1
.ifdef CUSTOM_4X4_MONO
custom_mask_hi: .res 1
.endif
custom_code: .res 1
custom_count: .res 1
.endif
.endif
.ifdef BITMAP_MODE
bmpptr:     .res 2
xbase:      .res 1
byteval:    .res 1
.ifdef BITMAP_RECURSIVE
rx0:        .res 1
ry0:        .res 1
rx1:        .res 1
ry1:        .res 1
midx:       .res 1
midy:       .res 1
base_color: .res 1
stack_ptr:  .res 1
border_x:   .res 1
border_y:   .res 1
.endif
.endif

.segment "LOADADDR"
    .word $1001

.segment "EXEHDR"
    .word next_line
    .word 10
    .byte $9e
    .byte "4109"
    .byte 0
next_line:
    .word 0

.segment "CODE"
start:
    sei
.ifdef CUSTOM_MODE
.ifdef CUSTOM_4X4_MONO
    lda #$60        ; screen/background 6 (light blue), border 0 (black)
.else
    lda #$60        ; screen/background 6 (blue), border 0 (black)
.endif
    .else
    lda #$00
    .endif
    sta VIC_COLOR
    .ifdef CUSTOM_MODE
.ifndef CUSTOM_4X4_MONO
    lda #$40        ; auxiliary color 4 (purple), volume 0
    sta AUXILIARY
.endif
    .endif
    lda #$93
    jsr CHROUT
.ifdef CUSTOM_MODE
    jsr init_custom_charset
    lda #$fe        ; screen $1e00, custom characters $1800
.else
    lda #$f1
.endif
    sta VIC_MEM
.ifdef CUSTOM_MODE
    jsr clear_custom_screen
.endif

.ifdef BITMAP_MODE
    jsr setup_multicolor_bitmap
.ifdef BITMAP_RECURSIVE
    jsr clear_multicolor_bitmap
    jsr start_timer
    jsr render_recursive_bitmap
.else
    jsr start_timer
    jsr render_multicolor_bitmap
.endif
.else
    lda #<SCREEN
    sta scrptr
    lda #>SCREEN
    sta scrptr+1
    lda #<COLOR_RAM
    sta colptr
    lda #>COLOR_RAM
    sta colptr+1
    lda #0
    sta row
    sta col
    jsr start_timer

.ifndef QUADRANT_MODE
pixel_loop:
    ldx col
    lda cre_table,x
    sta cre
    ldx row
    lda cim_table,x
    sta cim

    jsr mandel_pixel
    jsr plot_pixel

    inc scrptr
    bne :+
    inc scrptr+1
:
    inc colptr
    bne :+
    inc colptr+1
:
    inc col
    lda col
    cmp #WIDTH
    bne pixel_loop

    lda #0
    sta col
    inc row
    lda row
    cmp #HEIGHT
    bne pixel_loop
.else
pixel_loop:
.ifdef CUSTOM_4X4_MONO
    lda #0
    sta quadmask
    sta quadmask_hi

    lda col
    asl
    asl
    sta tile4_xbase
    lda row
    asl
    asl
    sta tile4_ybase
    lda #0
    sta quadbit
tile4_sample_loop:
    lda quadbit
    and #$03
    clc
    adc tile4_xbase
    tax
    lda cre4_table,x
    sta cre
    lda quadbit
    lsr
    lsr
    clc
    adc tile4_ybase
    tax
    lda cim4_table,x
    sta cim
    lda quadbit
    jsr sample_tile4_pixel
    inc quadbit
    lda quadbit
    cmp #16
    bne tile4_sample_loop
    jsr plot_tile4_pixel
.else
    lda #0
    sta quadmask

    lda col
    asl
    tax
    lda cre2_table,x
    sta cre
    lda row
    asl
    tax
    lda cim2_table,x
    sta cim
    .ifdef CUSTOM_MODE
    lda #0
    .else
    lda #$08
    .endif
    jsr sample_quadrant

    lda col
    asl
    tax
    inx
    lda cre2_table,x
    sta cre
    lda row
    asl
    tax
    lda cim2_table,x
    sta cim
    .ifdef CUSTOM_MODE
    lda #1
    .else
    lda #$04
    .endif
    jsr sample_quadrant

    lda col
    asl
    tax
    lda cre2_table,x
    sta cre
    lda row
    asl
    tax
    inx
    lda cim2_table,x
    sta cim
    .ifdef CUSTOM_MODE
    lda #2
    .else
    lda #$02
    .endif
    jsr sample_quadrant

    lda col
    asl
    tax
    inx
    lda cre2_table,x
    sta cre
    lda row
    asl
    tax
    inx
    lda cim2_table,x
    sta cim
    .ifdef CUSTOM_MODE
    lda #3
    .else
    lda #$01
    .endif
    jsr sample_quadrant

    jsr plot_quad_pixel
.endif

    inc scrptr
    bne :+
    inc scrptr+1
:
    inc colptr
    bne :+
    inc colptr+1
:
    inc col
    lda col
    cmp #WIDTH
    beq :+
    jmp pixel_loop
:

    lda #0
    sta col
    inc row
    lda row
    cmp #HEIGHT
    beq :+
    jmp pixel_loop
:
.endif
.endif

done:
    jsr stop_timer
    jsr wait_space_press
    jsr wait_space_release
.ifdef BITMAP_MODE
    jsr restore_text_mode
.endif
    jsr setup_time_screen
    jsr print_time
    jsr wait_space_press
    jsr wait_space_release
    rts

wait_space_press:
    jsr space_pressed
    bcc wait_space_press
    rts

wait_space_release:
    jsr space_pressed
    bcs wait_space_release
    rts

space_pressed:
    jsr GETIN
    cmp #' '
    bne :+
    sec
    rts
:
    clc
    rts

start_timer:
    lda #0
    tax
    tay
    jsr SETTIM
    cli
    rts

stop_timer:
    jsr RDTIM
    ; RDTIM returns A=low, X=middle, Y=high.
    sty timer_hi
    stx timer_mid
    sta timer_lo
    rts

setup_time_screen:
    lda #$f0        ; screen $1e00, character ROM at $8000
    sta VIC_MEM
    lda #$60        ; screen/background 6 (blue), border 0 (black)
    sta VIC_COLOR
    lda #1          ; KERNAL current text color: white
    sta TEXT_COLOR
    lda #$93
    jsr CHROUT
    lda #<COLOR_RAM
    sta colptr
    lda #>COLOR_RAM
    sta colptr+1
    ldx #HEIGHT
time_color_row_loop:
    lda #WIDTH
    sta col
time_color_cell_loop:
    ldy #0
    lda #1          ; white text
    sta (colptr),y
    inc colptr
    bne :+
    inc colptr+1
:
    dec col
    bne time_color_cell_loop
    dex
    bne time_color_row_loop
    rts

print_time:
    lda #$0e
    jsr CHROUT
    lda #<time_msg
    sta scrptr
    lda #>time_msg
    sta scrptr+1
    jsr print_string
    jsr print_decimal_timer
    lda #<jiffy_msg
    sta scrptr
    lda #>jiffy_msg
    sta scrptr+1
    jsr print_string
    lda #13
    jmp CHROUT

print_string:
    ldy #0
:
    lda (scrptr),y
    beq :+
    jsr CHROUT
    iny
    bne :-
:
    rts

print_decimal_timer:
    lda #0
    sta dec_index
    sta dec_started
decimal_power_loop:
    lda #0
    sta dec_digit
decimal_subtract_loop:
    ldx dec_index
    lda timer_hi
    cmp decimal_hi,x
    bcc decimal_emit
    bne decimal_can_subtract
    lda timer_mid
    cmp decimal_mid,x
    bcc decimal_emit
    bne decimal_can_subtract
    lda timer_lo
    cmp decimal_lo,x
    bcc decimal_emit
decimal_can_subtract:
    sec
    lda timer_lo
    sbc decimal_lo,x
    sta timer_lo
    lda timer_mid
    sbc decimal_mid,x
    sta timer_mid
    lda timer_hi
    sbc decimal_hi,x
    sta timer_hi
    inc dec_digit
    jmp decimal_subtract_loop

decimal_emit:
    lda dec_started
    bne decimal_output_digit
    lda dec_digit
    bne decimal_start_output
    lda dec_index
    cmp #7
    bne decimal_next_power
decimal_start_output:
    lda #1
    sta dec_started
decimal_output_digit:
    lda dec_digit
    clc
    adc #'0'
    jsr CHROUT
decimal_next_power:
    inc dec_index
    lda dec_index
    cmp #8
    bne decimal_power_loop
    rts

.ifdef BITMAP_MODE
setup_multicolor_bitmap:
    lda CIA2_PORTA
    and #$fc
    ora #$03
    sta CIA2_PORTA

    lda VIC_CTRL1
    ora #$20
    sta VIC_CTRL1
    lda VIC_CTRL2
    ora #$10
    sta VIC_CTRL2
    lda #$18        ; screen $0400, bitmap $2000 in VIC bank 0
    sta VIC_MEM

    lda #0
    sta BACKGROUND
    sta row
    lda #<SCREEN
    sta scrptr
    lda #>SCREEN
    sta scrptr+1
    lda #<COLOR_RAM
    sta colptr
    lda #>COLOR_RAM
    sta colptr+1
palette_row_loop:
    lda #WIDTH
    sta col
palette_cell_loop:
    ldy #0
    lda #$76        ; bit-pair 01 = yellow, 10 = blue
    sta (scrptr),y
    lda #$05        ; bit-pair 11 = green
    sta (colptr),y
    inc scrptr
    bne :+
    inc scrptr+1
:
    inc colptr
    bne :+
    inc colptr+1
:
    dec col
    bne palette_cell_loop
    inc row
    lda row
    cmp #HEIGHT
    bne palette_row_loop
    rts

restore_text_mode:
    lda VIC_CTRL1
    and #$df
    sta VIC_CTRL1
    lda VIC_CTRL2
    and #$ef
    sta VIC_CTRL2
    lda #$14        ; screen $0400, character ROM at $1000
    sta VIC_MEM
    rts

.ifdef BITMAP_RECURSIVE
clear_multicolor_bitmap:
    lda #<BITMAP
    sta bmpptr
    lda #>BITMAP
    sta bmpptr+1
    lda #31
    sta xbase
    lda #0
clear_bitmap_page:
    ldy #0
:
    sta (bmpptr),y
    iny
    bne :-
    inc bmpptr+1
    dec xbase
    bne clear_bitmap_page
    ldy #0
:
    sta (bmpptr),y
    iny
    cpy #$40
    bne :-
    rts

render_recursive_bitmap:
    lda #0
    sta stack_ptr
    sta rx0
    sta ry0
    lda #159
    sta rx1
    lda #199
    sta ry1
    jmp process_rect

next_rect:
    lda stack_ptr
    bne :+
    rts
:
    dec stack_ptr
    ldx stack_ptr
    lda RECT_X0,x
    sta rx0
    lda RECT_Y0,x
    sta ry0
    lda RECT_X1,x
    sta rx1
    lda RECT_Y1,x
    sta ry1

process_rect:
    lda rx1
    sec
    sbc rx0
    cmp #2
    bcc brute_rect_done
    lda ry1
    sec
    sbc ry0
    cmp #2
    bcc brute_rect_done

    jsr test_rect_border
    bcs split_rect
    jsr fill_rect
    jmp next_rect

brute_rect_done:
    jsr brute_rect
    jmp next_rect

split_rect:
    lda rx1
    sec
    sbc rx0
    lsr
    clc
    adc rx0
    sta midx
    lda ry1
    sec
    sbc ry0
    lsr
    clc
    adc ry0
    sta midy

    ldx stack_ptr
    lda midx
    clc
    adc #1
    sta RECT_X0,x
    lda midy
    clc
    adc #1
    sta RECT_Y0,x
    lda rx1
    sta RECT_X1,x
    lda ry1
    sta RECT_Y1,x
    inc stack_ptr

    ldx stack_ptr
    lda rx0
    sta RECT_X0,x
    lda midy
    clc
    adc #1
    sta RECT_Y0,x
    lda midx
    sta RECT_X1,x
    lda ry1
    sta RECT_Y1,x
    inc stack_ptr

    ldx stack_ptr
    lda midx
    clc
    adc #1
    sta RECT_X0,x
    lda ry0
    sta RECT_Y0,x
    lda rx1
    sta RECT_X1,x
    lda midy
    sta RECT_Y1,x
    inc stack_ptr

    lda midx
    sta rx1
    lda midy
    sta ry1
    jmp process_rect

test_rect_border:
    lda rx0
    sta col
    lda ry0
    sta row
    jsr sample_xy
    sta base_color
    lda rx0
    sta border_x
border_x_loop:
    lda border_x
    sta col
    lda ry0
    sta row
    jsr sample_xy
    cmp base_color
    bne border_mismatch

    lda ry1
    cmp ry0
    beq :+
    sta row
    jsr sample_xy
    cmp base_color
    bne border_mismatch
:
    lda border_x
    cmp rx1
    beq border_y_start
    inc border_x
    bne border_x_loop

border_y_start:
    lda ry1
    sec
    sbc ry0
    cmp #2
    bcc border_uniform
    lda ry0
    clc
    adc #1
    sta border_y
border_y_loop:
    lda border_y
    cmp ry1
    beq border_uniform
    sta row
    lda rx0
    sta col
    jsr sample_xy
    cmp base_color
    bne border_mismatch

    lda rx1
    cmp rx0
    beq :+
    sta col
    jsr sample_xy
    cmp base_color
    bne border_mismatch
:
    inc border_y
    bne border_y_loop

border_uniform:
    clc
    rts
border_mismatch:
    sec
    rts

fill_rect:
    lda ry0
    sta border_y
fill_y_loop:
    lda rx0
    sta border_x
fill_x_loop:
    lda border_x
    sta col
    lda border_y
    sta row
    lda base_color
    jsr plot_mcolor_pixel
    lda border_x
    cmp rx1
    beq fill_next_y
    inc border_x
    bne fill_x_loop
fill_next_y:
    lda border_y
    cmp ry1
    beq fill_done
    inc border_y
    bne fill_y_loop
fill_done:
    rts

brute_rect:
    lda ry0
    sta border_y
brute_y_loop:
    lda rx0
    sta border_x
brute_x_loop:
    lda border_x
    sta col
    lda border_y
    sta row
    jsr sample_xy
    jsr plot_mcolor_pixel
    lda border_x
    cmp rx1
    beq brute_next_y
    inc border_x
    bne brute_x_loop
brute_next_y:
    lda border_y
    cmp ry1
    beq brute_done
    inc border_y
    bne brute_y_loop
brute_done:
    rts

sample_xy:
    ldx col
    lda cre_mc_table,x
    sta cre
    ldx row
    lda cim_mc_table,x
    sta cim
    jsr mcolor_pixel
    rts

plot_mcolor_pixel:
    sta byteval
    ldx row
    lda bitmap_row_lo,x
    sta bmpptr
    lda bitmap_row_hi,x
    sta bmpptr+1
    lda col
    lsr
    lsr
    sta thi
    lda #0
    sta tlo
    lda thi
    asl
    rol tlo
    asl
    rol tlo
    asl
    rol tlo
    clc
    adc bmpptr
    sta bmpptr
    lda bmpptr+1
    adc tlo
    sta bmpptr+1
    lda col
    and #3
    sta thi
    asl
    asl
    ora byteval
    tax
    ldy #0
    lda (bmpptr),y
    ldy thi
    and mcolor_clear,y
    ora mcolor_plot_bits,x
    ldy #0
    sta (bmpptr),y
    rts
.endif

.ifndef BITMAP_RECURSIVE
render_multicolor_bitmap:
    lda #0
    sta row
bitmap_row_loop:
    ldx row
    lda bitmap_row_lo,x
    sta bmpptr
    lda bitmap_row_hi,x
    sta bmpptr+1
    lda #0
    sta col
bitmap_byte_loop:
    lda col
    asl
    asl
    sta xbase
    lda #0
    sta byteval

    ldx xbase
    lda cre_mc_table,x
    sta cre
    ldx row
    lda cim_mc_table,x
    sta cim
    jsr mcolor_pixel
    tax
    lda mcolor_bits0,x
    sta byteval

    inc xbase
    ldx xbase
    lda cre_mc_table,x
    sta cre
    ldx row
    lda cim_mc_table,x
    sta cim
    jsr mcolor_pixel
    tax
    lda mcolor_bits1,x
    ora byteval
    sta byteval

    inc xbase
    ldx xbase
    lda cre_mc_table,x
    sta cre
    ldx row
    lda cim_mc_table,x
    sta cim
    jsr mcolor_pixel
    tax
    lda mcolor_bits2,x
    ora byteval
    sta byteval

    inc xbase
    ldx xbase
    lda cre_mc_table,x
    sta cre
    ldx row
    lda cim_mc_table,x
    sta cim
    jsr mcolor_pixel
    tax
    lda mcolor_bits3,x
    ora byteval
    ldy #0
    sta (bmpptr),y

    clc
    lda bmpptr
    adc #8
    sta bmpptr
    lda bmpptr+1
    adc #0
    sta bmpptr+1

    inc col
    lda col
    cmp #WIDTH
    beq :+
    jmp bitmap_byte_loop
:
    inc row
    lda row
    cmp #200
    beq :+
    jmp bitmap_row_loop
:
    rts
.endif

mcolor_pixel:
    jsr mandel_pixel
    lda pixel_col
    beq :+
    lda iter
    cmp #8
    bcc mcolor_one
    cmp #16
    bcc mcolor_two
    lda #3
    rts
mcolor_one:
    lda #1
    rts
mcolor_two:
    lda #2
:
    rts
.endif

.ifdef QUADRANT_MODE
.ifdef CUSTOM_4X4_MONO
sample_tile4_pixel:
    sta quadbit
    jsr mandel_pixel
    lda pixel_col
    beq sample_tile4_done
    ldx quadbit
    lda quadmask
    ora tile4_set_lo,x
    sta quadmask
    lda quadmask_hi
    ora tile4_set_hi,x
    sta quadmask_hi
sample_tile4_done:
    rts
.else
sample_quadrant:
    sta quadbit
    jsr mandel_pixel
.ifdef CUSTOM_MODE
    lda pixel_col
    beq custom_sample_inside
    lda iter
    cmp #8
    bcc custom_sample_one
    cmp #16
    bcc custom_sample_two
    lda #3
    bne custom_sample_store
custom_sample_one:
    lda #0
    jmp custom_sample_store
custom_sample_two:
    lda #2
    bne custom_sample_store
custom_sample_inside:
    lda #1
custom_sample_store:
    sta quad_color
    lda quadbit
    asl
    asl
    clc
    adc quad_color
    tax
    lda quad_char_bits,x
    ora quadmask
    sta quadmask
.else
    lda pixel_col
    beq :+
    sta quad_color
    lda quadmask
    ora quadbit
    sta quadmask
:
.endif
    rts
.endif
.endif

.ifdef CUSTOM_MODE
clear_custom_screen:
    lda #<SCREEN
    sta scrptr
    lda #>SCREEN
    sta scrptr+1
    lda #<COLOR_RAM
    sta colptr
    lda #>COLOR_RAM
    sta colptr+1
    ldx #HEIGHT
clear_custom_row_loop:
    lda #WIDTH
    sta col
clear_custom_cell_loop:
    ldy #0
    lda #0
    sta (scrptr),y
.ifdef CUSTOM_4X4_MONO
    lda #0          ; black foreground pixels
.else
    lda #$8b        ; multicolor character, character color 3 (cyan)
.endif
    sta (colptr),y
    inc scrptr
    bne :+
    inc scrptr+1
:
    inc colptr
    bne :+
    inc colptr+1
:
    dec col
    bne clear_custom_cell_loop
    dex
    bne clear_custom_row_loop
    rts

init_custom_charset:
.ifdef CUSTOM_4X4_MONO
    lda #0
    sta custom_count
    sta custom_mask
    sta custom_mask_hi
    sta CUSTOM_MAP
    sta CUSTOM_PATTERN_HI
    ldx #0
    lda custom_mask
    jsr generate_custom_char
    lda #1
    sta custom_count
    lda #$ff
    sta custom_mask
    sta custom_mask_hi
    sta CUSTOM_MAP+1
    sta CUSTOM_PATTERN_HI+1
    ldx #1
    jsr generate_custom_char
    lda #2
    sta custom_count
    rts
.else
    lda #<CUSTOM_MAP
    sta custom_dst
    lda #>CUSTOM_MAP
    sta custom_dst+1
    lda #$ff
    ldy #0
clear_custom_map:
    sta (custom_dst),y
    iny
    bne clear_custom_map

    lda #0
    sta custom_count
    sta dec_index

init_custom_loop:
    ldx dec_index
    lda custom_patterns,x
    cmp #$ff
    beq init_custom_done
    sta custom_mask
    lda custom_count
    sta custom_code
    inc custom_count
    ldx custom_mask
    lda custom_code
    sta CUSTOM_MAP,x
    lda custom_mask
    ldx custom_code
    jsr generate_custom_char
    inc dec_index
    bne init_custom_loop
init_custom_done:
    rts
.endif

generate_custom_char:
    sta custom_mask
    lda #0
    sta custom_dst
    txa
    asl
    asl
    asl
    sta custom_dst
    txa
    and #$e0
    lsr
    lsr
    lsr
    lsr
    lsr
    clc
    adc #>CUSTOM_CHAR_RAM
    sta custom_dst+1

.ifdef CUSTOM_4X4_MONO
    lda custom_mask_hi
    lsr
    lsr
    lsr
    lsr
    tay
    lda mono_row_bits,y
    sta custom_top
    lda custom_mask_hi
    and #$0f
    tay
    lda mono_row_bits,y
    sta custom_bottom
    ldy #0
    lda custom_top
    sta (custom_dst),y
    iny
    sta (custom_dst),y
    iny
    lda custom_bottom
    sta (custom_dst),y
    iny
    sta (custom_dst),y
    iny
    lda custom_mask
    lsr
    lsr
    lsr
    lsr
    tay
    lda mono_row_bits,y
    sta custom_top
    lda custom_mask
    and #$0f
    tay
    lda mono_row_bits,y
    sta custom_bottom
    ldy #4
    lda custom_top
    sta (custom_dst),y
    ldy #5
    sta (custom_dst),y
    iny
    lda custom_bottom
    sta (custom_dst),y
    iny
    sta (custom_dst),y
    rts
.else
    lda custom_mask
    and #$0f
    tay
    lda quad_row_bits,y
    sta custom_top
    lda custom_mask
    lsr
    lsr
    lsr
    lsr
    tay
    lda quad_row_bits,y
    sta custom_bottom
    ldy #0
    lda custom_top
    sta (custom_dst),y
    iny
    sta (custom_dst),y
    iny
    sta (custom_dst),y
    iny
    sta (custom_dst),y
    iny
    lda custom_bottom
    sta (custom_dst),y
    iny
    sta (custom_dst),y
    iny
    sta (custom_dst),y
    iny
    sta (custom_dst),y
    rts
.endif
.endif

mandel_pixel:
    lda #0
    sta zx
    sta zy
    sta iter

iter_loop:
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
    cmp #ESCAPE_Q35 + 1
    bcs escaped

    clc
    lda zx
    adc zy
    bvs escaped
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
    jsr add_cre_to_t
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
    jsr add_cim_to_t
    jsr byte_from_t
    bcs escaped
    sta zy
    lda newx
    sta zx

    inc iter
    lda iter
    cmp #MAX_ITER
    bne iter_loop

    lda #0
    sta pixel_col
    rts

escaped:
    lda iter
    lsr
    lsr
    tax
    lda palette,x
    sta pixel_col
    rts

square_a:
    tax
    lda square_hi,x
    sta thi
    lda square_lo,x
    ldx thi
    rts

add_cre_to_t:
    clc
    lda tlo
    adc cre
    sta tlo
    lda thi
    ldx cre
    bpl :+
    adc #$ff
    sta thi
    rts
:
    adc #$00
    sta thi
    rts

add_cim_to_t:
    clc
    lda tlo
    adc cim
    sta tlo
    lda thi
    ldx cim
    bpl :+
    adc #$ff
    sta thi
    rts
:
    adc #$00
    sta thi
    rts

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

plot_pixel:
    ldy #0
    lda #PIXEL_CHAR
    sta (scrptr),y
    lda pixel_col
    sta (colptr),y
    rts

.ifdef QUADRANT_MODE
.ifdef CUSTOM_4X4_MONO
plot_tile4_pixel:
    lda quadmask
    sta custom_mask
    lda quadmask_hi
    sta custom_mask_hi
    ldx #0
tile4_find_loop:
    cpx custom_count
    beq tile4_new_char
    lda CUSTOM_MAP,x
    cmp custom_mask
    bne tile4_find_next
    lda CUSTOM_PATTERN_HI,x
    cmp custom_mask_hi
    beq tile4_found_char
tile4_find_next:
    inx
    bne tile4_find_loop
tile4_new_char:
    cpx #128
    bcc :+
    ldx #0
    beq tile4_found_char
:
    stx custom_code
    lda custom_mask
    sta CUSTOM_MAP,x
    lda custom_mask_hi
    sta CUSTOM_PATTERN_HI,x
    inc custom_count
    lda custom_mask
    jsr generate_custom_char
    ldx custom_code
tile4_found_char:
    txa
    ldy #0
    sta (scrptr),y
    lda #0          ; black high-resolution character pixels
    sta (colptr),y
    rts
.else
plot_quad_pixel:
    ldy #0
.ifdef CUSTOM_MODE
    lda quadmask
    sta custom_mask
    tax
    lda CUSTOM_MAP,x
    cmp #$ff
    bne custom_plot_code_ready
    lda custom_count
    sta custom_code
    inc custom_count
    ldx custom_mask
    lda custom_code
    sta CUSTOM_MAP,x
    lda custom_mask
    ldx custom_code
    jsr generate_custom_char
    lda custom_code
custom_plot_code_ready:
.else
    ldx quadmask
    lda quadrant_chars,x
.endif
    sta (scrptr),y
.ifdef CUSTOM_MODE
    lda #$8b        ; multicolor character, character color 3 (cyan)
.else
    lda quad_color
.endif
    sta (colptr),y
    rts
.endif
.endif

time_msg:
    .byte "time: ", 0
jiffy_msg:
    .byte " jiffies", 0
decimal_lo:
    .byte $80, $40, $a0, $10, $e8, $64, $0a, $01
decimal_mid:
    .byte $96, $42, $86, $27, $03, $00, $00, $00
decimal_hi:
    .byte $98, $0f, $01, $00, $00, $00, $00, $00

.ifdef CUSTOM_MODE
.ifdef CUSTOM_4X4_MONO
tile4_set_lo:
    .byte $00, $00, $00, $00, $00, $00, $00, $00
    .byte $80, $40, $20, $10, $08, $04, $02, $01
tile4_set_hi:
    .byte $80, $40, $20, $10, $08, $04, $02, $01
    .byte $00, $00, $00, $00, $00, $00, $00, $00
mono_row_bits:
    .byte $00, $03, $0c, $0f, $30, $33, $3c, $3f
    .byte $c0, $c3, $cc, $cf, $f0, $f3, $fc, $ff
.else
quad_row_bits:
    .byte $00, $50, $a0, $f0
    .byte $05, $55, $a5, $f5
    .byte $0a, $5a, $aa, $fa
    .byte $0f, $5f, $af, $ff
quad_char_bits:
    .byte $00, $01, $02, $03
    .byte $00, $04, $08, $0c
    .byte $00, $10, $20, $30
    .byte $00, $40, $80, $c0
custom_patterns:
    .byte $00, $02, $06, $08, $0a, $11, $13, $20
    .byte $21, $22, $23, $2a, $31, $48, $4c, $55
    .byte $56, $57, $59, $5b, $5d, $5e, $65, $66
    .byte $6a, $6e, $75, $80, $84, $88, $8a, $8c
    .byte $98, $99, $9a, $9b, $9d, $a0, $a2, $a5
    .byte $a6, $a8, $aa, $bb, $c4, $c8, $d5, $e6
    .byte $e7, $e8, $eb, $f5, $f9, $ff
.endif
.endif

; Keep the square pages aligned. With low byte zero, absolute indexed reads
; such as lda square_lo,x and lda square_hi,x never cross a page.
.segment "RODATA"
    .align 256
.include "tables.inc"
    .assert <square_lo = 0, error, "square_lo must start on a page boundary"
    .assert <square_hi = 0, error, "square_hi must start on a page boundary"

palette:
    .byte 1, 7, 3, 13, 5, 8, 10, 15

.ifdef QUADRANT_MODE
.ifndef CUSTOM_MODE
; Bit mask: $8 upper-left, $4 upper-right, $2 lower-left, $1 lower-right.
quadrant_chars:
    .byte $20, $6c, $7b, $62, $7c, $e1, $ff, $fe
    .byte $7e, $7f, $61, $fc, $e2, $fb, $ec, $a0
.endif
.endif

.ifdef BITMAP_MODE
mcolor_bits0:
    .byte $00, $40, $80, $c0
mcolor_bits1:
    .byte $00, $10, $20, $30
mcolor_bits2:
    .byte $00, $04, $08, $0c
mcolor_bits3:
    .byte $00, $01, $02, $03
.ifdef BITMAP_RECURSIVE
mcolor_clear:
    .byte $3f, $cf, $f3, $fc
mcolor_plot_bits:
    .byte $00, $40, $80, $c0
    .byte $00, $10, $20, $30
    .byte $00, $04, $08, $0c
    .byte $00, $01, $02, $03
.endif
.endif
