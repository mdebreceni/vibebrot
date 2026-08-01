# AmigaBrot

This project contains three Mandelbrot Set renderers for classic AmigaOS. Each
opens a 320x200, 4-plane custom screen and progressively draws the image one
scanline at a time. Press **Esc** or close the screen to quit after or during
rendering.

- `AmigaBrot` uses the original live-math implementation.
- `AmigaBrot32` uses a 32-bit square lookup table.
- `AmigaBrot16` uses a 16-bit saturated square lookup table.

## Integer arithmetic

The fractal calculations use signed Q4.8 fixed-point values throughout:

- Coordinates have 8 fractional bits, so no floating-point instructions or
  floating-point library are needed.
- A 16,384-entry table stores the square of every representable signed value.
  Each entry is a 16-bit saturated integer, using 32 KB of memory.
- The table is generated without multiplication, using the recurrence
  $n^2=(n-1)^2+2n-1$.
- The iteration kernel performs only table reads, additions, and subtractions.
- The cross term is calculated with
  $2xy=(x+y)^2-x^2-y^2$.
- The escape test uses $|z|^2 > 4$.
- The default render uses 64 iterations; `ITER=1..255` can override it.

The Q4.8 format represents values from -32 to almost +32, with a resolution
of $1/256$. This is sufficient for the default view (`-2.5..1.0` horizontally
and `-1.2..1.2` vertically) and leaves the square table well within the memory
available on a 1 MB Amiga 500. Values outside the representable range are
clamped before lookup, as in the referenced Bogomandel implementation.

## Build

The supplied `Makefile` follows the same cross-compiler convention as the
other Amiga projects in this workspace. It expects `m68k-amigaos-gcc` or vbcc's
`vc` compiler:

```text
make
```

This builds all three executables. To build only one variant, use one of:

```text
make AmigaBrot
make AmigaBrot32
make AmigaBrot16
```

For vbcc with an Amiga NDK:

```text
make CC=vc CFLAGS="+aos68k -O2 -D__AMIGA_APP__" LDFLAGS="+aos68k"
```

The executables are written to `build/AmigaBrot`, `build/AmigaBrot32`, and
`build/AmigaBrot16`. Copy any of them to an Amiga and run it from Shell,
optionally passing `ITER=128`.

On macOS or Linux without an Amiga compiler, run the integer-only smoke test:

```text
make host-test
```

## Project layout

- `src/mandelbrot_original.c` — live-math implementation (`AmigaBrot`)
- `src/mandelbrot32.c` — 32-bit square-table implementation (`AmigaBrot32`)
- `src/mandelbrot.c` — 16-bit square-table implementation (`AmigaBrot16`)
- `src/amiga_display.c` — Amiga Intuition/graphics screen and palette
- `src/main.c` — application entry point and command-line parsing
- `tests/mandelbrot_test.c` — host-side calculation test
