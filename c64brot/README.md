# C64 Mandelbrot

This is a Commodore 64 Mandelbrot renderer written in 6502 assembly for
ca65/ld65. It uses the same core trick described in David Given's
Bogomandel article: keep values in fixed point and replace multiplication
with a square lookup table.

The renderer uses signed Q3.5 values for `x`, `y`, `cx`, and `cy`. A 256-entry
table maps every possible signed byte input to its square as a 16-bit Q3.5
value. The low and high bytes are stored as two page-aligned 256-byte tables,
so `lda square_lo,x` and `lda square_hi,x` never cross a page. That keeps the
table to 512 bytes, which is friendly to the C64 memory map while still covering
the bounded Mandelbrot working range.

The iteration is rearranged as:

```text
x' = x^2 - y^2 + cx
y' = 2xy + cy = (x+y)^2 - x^2 - y^2 + cy
```

So each iteration performs three square table lookups and no 6502
multiplication routine.

## Build

```sh
make
```

The outputs are:

- `build/mandelbrot.prg`: the original 40x25 full-cell renderer.
- `build/mandelbrot_quadrants.prg`: an 80x50 sampled version packed into
  40x25 C64 quadrant block characters.
- `build/mandelbrot_multicolor.prg`: a 160x200 multicolor bitmap renderer
  using four fixed colors per 8x8 cell.
- `build/mandelbrot_multicolor_recursive.prg`: the same multicolor bitmap
  renderer using border-uniform rectangle subdivision.

Load and run any PRG on a C64 or emulator:

```text
LOAD"MANDELBROT.PRG",8,1
RUN
```

All programs start at BASIC line `10 SYS2061` and leave the finished image on
screen until the space bar is pressed. After space is released, the screen is
cleared and the captured calculation time is printed as a positive decimal
KERNAL jiffy count in lowercase text. Press and release space again to return
to BASIC. The full-cell and quadrant builds render into screen RAM at `$0400`;
the quadrant build samples each character cell four times and chooses a block
character from a 16-entry mask table.

The multicolor bitmap build enables VIC-II bitmap mode with bitmap data at
`$2000`, screen color data at `$0400`, and color RAM at `$d800`. Each byte packs
four 2-bit pixels, giving a 160x200 image. The current palette is black
background plus yellow, blue, and green escape buckets. It restores normal text
mode before returning to BASIC.

The recursive multicolor build uses a software rectangle stack at `$c000`.
For each rectangle, it samples the border. If every border pixel has the same
2-bit color bucket, it fills the rectangle; otherwise it subdivides into four
rectangles and repeats. One-pixel-thick leaves fall back to brute-force
sampling. This is exact for all-inside regions and a color-bucket heuristic for
escaped regions.

## Files

- `src/mandelbrot.asm`: C64 6502 program.
- `tools/gen_tables.py`: reproducible generator for the square and coordinate
  tables.
- `src/tables.inc`: generated lookup data.
