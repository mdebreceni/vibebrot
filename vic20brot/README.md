# VIC-20 Mandelbrot

This is an unexpanded VIC-20 Mandelbrot renderer written in 6502 assembly for
ca65/ld65. It uses the same core trick described in David Given's
Bogomandel article: keep values in fixed point and replace multiplication
with a square lookup table.

The renderer uses signed Q3.5 values for `x`, `y`, `cx`, and `cy`. A 256-entry
table maps every possible signed byte input to its square as a 16-bit Q3.5
value. The low and high bytes are stored as two page-aligned 256-byte tables,
so `lda square_lo,x` and `lda square_hi,x` never cross a page. That keeps the
table to 512 bytes, which is friendly to the VIC-20 memory map while still covering
the bounded Mandelbrot working range.

The iteration is rearranged as:

```text
x' = x^2 - y^2 + cx
y' = 2xy + cy = (x+y)^2 - x^2 - y^2 + cy
```

So each iteration performs three square table lookups and no 6502
multiplication routine.

The programs use the VIC-20's default 22x23 text screen at `$1e00` and color
RAM at `$9600`. Keyboard input uses the KERNAL `GETIN` routine, so the programs
do not depend on a particular keyboard matrix.

## Build

```sh
make
```

The outputs are:

- `build/mandelbrot.prg`: the original 22x23 full-cell renderer.
- `build/mandelbrot_quadrants.prg`: a 44x46 sampled version packed into
  22x23 VIC-20 quadrant block characters.
- `build/mandelbrot_custom_2x2.prg`: the same 44x46 sampling using 16 custom
  2x2 characters copied into RAM at `$1800`.
- `build/mandelbrot_custom_4x4-mono.prg`: an 88x92 two-color version using
  generated 4x4 custom character tiles.

Load and run any PRG on a VIC-20 or emulator:

```text
LOAD"MANDELBROT.PRG",8,1
RUN
```

All programs start at BASIC line `10 SYS4109` and leave the finished image on
screen until the space bar is pressed. After space is released, the screen is
cleared and the captured calculation time is printed as a positive decimal
KERNAL jiffy count in lowercase text. Press and release space again to return
to BASIC. The full-cell and quadrant builds render into screen RAM at `$1e00`;
the quadrant build samples each character cell four times and chooses a block
character from a 16-entry mask table. The custom 4x4 mono build samples each
character cell sixteen times and packs the result into high-resolution custom
character tiles. The renderer selects the VIC-I reversed uppercase/graphics
character set at `$8400` so `$a0` is a filled cell, then restores the default
character set before printing the timing result.

## Files

- `src/mandelbrot.asm`: VIC-20 6502 program.
- `tools/gen_tables.py`: reproducible generator for the square and coordinate
  tables.
- `src/tables.inc`: generated lookup data.
