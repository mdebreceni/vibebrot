# Atari 2600 Mandelbrot

This is a 4 KB NTSC Atari 2600 cartridge that calculates a Mandelbrot set on
the console itself. The black set appears progressively on a blue background.
It needs an ordinary 2600, with no RAM expansion or bank switching.

The 2600 has only 128 bytes of RAM and no framebuffer. This program stores a
32 × 20 image in 100 bytes (five TIA playfield bytes per row). The visible
image is 32 × 40: the 20 rows are drawn forward, then backward, using the
Mandelbrot set's symmetry across the real axis. Each image row is three TV
scanlines high, leaving a centered 128 × 120 color-clock picture. The other
19 RAM bytes hold the arithmetic and rendering state; nine bytes remain for
the stack.

The arithmetic uses signed Q3.5 bytes. A 256-entry square table, stored as
two page-aligned 256-byte tables, supplies 16-bit squares. Each iteration uses
three square lookups and the identity
`2xy = (x+y)² - x² - y²`. The coordinate tables are also in ROM. A sample
counts as part of the set if it has not escaped after 32 iterations.

The program performs at most four iterations per video frame during vertical
blanking. It waits for the RIOT timer's underflow flag before drawing, and
uses 3 sync, 37 blank, 192 visible, and 30 overscan scanlines for a 262-line
NTSC frame. The image stays on screen after calculation completes. Press Reset
to start it over.

## Build and run

Install `ca65` and `ld65` from cc65, then run:

```sh
cd atari2600brot
make
stella build/mandelbrot.bin
```

The cartridge is `build/mandelbrot.bin`. `make clean` removes build outputs.
`make tables` regenerates `src/tables.inc` from `tools/gen_tables.py`.

## Files

- `src/mandelbrot.asm`: TIA scanline kernel and incremental fixed-point renderer.
- `tools/gen_tables.py`: square and coordinate table generator.
- `src/tables.inc`: generated ROM data.
- `atari2600.cfg`: 4 KB cartridge and 128-byte RAM layout.
